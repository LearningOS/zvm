/*
 * Copyright 2024 HNU-ESNL
 * Copyright 2024 openEuler SIG-Zephyr
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Provide a common system io configuration.
 */
#include <kernel.h>
#include <zephyr.h>
#include <device.h>
#include <string.h>
#include <devicetree.h>
#include <kernel_structs.h>
#include <init.h>
#include <virtualization/zvm.h>
#include <virtualization/vm_device.h>
#include <virtualization/vdev/virt_syscon.h>
#include <drivers/pinctrl/rk3568_reg_map.h>

LOG_MODULE_DECLARE(ZVM_MODULE_NAME);

#define VIRT_SYSCON_NAME			vm_syscon
#define SYSCON_REG(offset) (SYSGRF_BASE + (offset))

/* Zephyr syscon space */
uint32_t zephyr_syscon_space[20] = {
	SYSCON_REG(GRF_GPIO3B_IOMUX_L_OFFSET),
    SYSCON_REG(GRF_GPIO3B_IOMUX_L_OFFSET),
    SYSCON_REG(GRF_GPIO3B_P_OFFSET),
    SYSCON_REG(GRF_GPIO3B_IE_OFFSET),
    SYSCON_REG(GRF_GPIO3B_DS_0_OFFSET),
    SYSCON_REG(GRF_GPIO3B_DS_1_OFFSET),
    SYSCON_REG(GRF_GPIO3B_DS_2_OFFSET)
};

/**
 * @brief Defines an enum type to represent different virtual machine types.
 */
enum vm_type {
    VM_TYPE_UNKNOWN = 0,
    VM_TYPE_ZEPHYR,
    VM_TYPE_LINUX,
    /* More virtual machine types can be added in the future */
};

struct virt_syscon_list overall_syscons;

static bool first_entry_flag = false;
static const struct virtual_device_instance *syscon_virtual_device_instance;

#define DEV_DATA(dev) \
	((struct virt_device_data *)(dev)->data)

static uint32_t fake_write_addr = 0;
static uint32_t fake_write_value = 0;

/**
 * @brief Returns the corresponding enum value based on the virtual machine name.
 *
 * @param vm_name A string representing the name of the virtual machine.
 *
 * @return The enum value of the virtual machine type. Returns VM_TYPE_UNKNOWN if
 *         the name does not match any known virtual machine type.
 */
static enum vm_type get_vm_type(const char *vm_name)
{
    if (strcmp(vm_name, "zephyr_os-0") == 0) {
        return VM_TYPE_ZEPHYR;
    } else if (strcmp(vm_name, "linux_os-1") == 0) {
        return VM_TYPE_LINUX;
    } else {
        return VM_TYPE_UNKNOWN;
    }
}

int z_info_syscon(const char *name, uint32_t addr_base,
                              uint32_t addr_size, void *priv)
{
    ARG_UNUSED(priv);
	k_spinlock_key_t key;
	struct virt_syscon *syscon;

	syscon = (struct virt_syscon *)k_malloc(sizeof(struct virt_syscon));
    if (!syscon) {
        ZVM_LOG_ERR("Allocate memory for virt syscon Error.\n");
        return -ENOMEM;
    }
	syscon->reg_base = addr_base;
	syscon->reg_size = addr_size;
	syscon->name = name;

	/* Add clock syscon info to overall lists. */
	key = k_spin_lock(&overall_syscons.vsyscon_lock);
	/*dlist must be init to address to itself.*/
	if(!first_entry_flag){
		sys_dlist_init(&overall_syscons.syscon_list);
		first_entry_flag = true;
	}
	sys_dlist_append(&overall_syscons.syscon_list, &syscon->syscon_node);
	overall_syscons.syscon_num++;
	k_spin_unlock(&overall_syscons.vsyscon_lock, key);

	return 0;
}

/**
 * @brief: Get the virtual io configuration controller.
*/
static int virt_syscon_init(const struct device *dev)
{
	ARG_UNUSED(dev);
	int i;

	for (i = 0; i < zvm_virtual_devices_count_get(); i++) {
		const struct virtual_device_instance *virtual_device = zvm_virtual_device_get(i);
		if(strcmp(virtual_device->name, TOSTRING(VIRT_SYSCON_NAME))){
			continue;
		}
		DEV_DATA(virtual_device)->vdevice_type |= VM_DEVICE_PRE_KERNEL_1;
		syscon_virtual_device_instance = virtual_device;
		break;
	}
	return 0;
}

int syscon_vdev_mem_read(struct virt_dev *vdev, uint64_t addr, uint64_t *value)
{
	if(addr == fake_write_addr){
		*(uint32_t *)value = fake_write_value;
		return 0;
	}
	uint32_t read_value;
	read_value = sys_read32(addr);
	*(uint32_t *)value = read_value;

	return 0;
}

static void fake_write(uint64_t addr,uint64_t value)
{
	fake_write_addr = addr;
	fake_write_value = value;
	ZVM_LOG_INFO("###Invalid addr=%x,value=%x\n",addr,value);

	return;
}

int syscon_vdev_mem_write(struct virt_dev *vdev, uint64_t addr, uint64_t *value)
{
	uint32_t be_write_value, write_value, af_write_value;
	enum vm_type vm_type_id;

	/* Get the virtual machine type */
	vm_type_id = get_vm_type(vdev->vm->vm_name);

	/* Switch to handle different types of virtual machines */
    switch (vm_type_id) {
        case VM_TYPE_ZEPHYR:
            write_value = *(uint32_t *)value;
            be_write_value = sys_read32(addr);
            sys_write32(write_value, addr);
            af_write_value = sys_read32(addr);
            break;

        case VM_TYPE_LINUX:
            for (int i = 0; i < ARRAY_SIZE(zephyr_syscon_space); i++) {
                if (addr == zephyr_syscon_space[i]) {
                    fake_write(addr, value);
                    return 0;
                }
            }
            write_value = *(uint32_t *)value;
            be_write_value = sys_read32(addr);
            sys_write32(write_value, addr);
            af_write_value = sys_read32(addr);
            break;

        default:
            /* Handle unknown virtual machine type */
            return -1;
    }

	return 0;
}

/**
 * @brief init vm syscon for each vm.
*/
static int vm_syscons_init(const struct device *dev, struct vm *vm, struct virt_dev *vdev_desc)
{
	ARG_UNUSED(dev);
	struct virt_dev *vm_dev;
	struct virt_syscon *virt_syscon_dev;
	struct  _dnode *d_node, *ds_node;

	/* scan the system clock list and get the clock device */
	SYS_DLIST_FOR_EACH_NODE_SAFE(&overall_syscons.syscon_list, d_node, ds_node){
		virt_syscon_dev = CONTAINER_OF(d_node, struct virt_syscon, syscon_node);
		vm_dev = vm_virt_dev_add(vm, virt_syscon_dev->name, false, false,
								virt_syscon_dev->reg_base, virt_syscon_dev->reg_base,
								virt_syscon_dev->reg_size, VM_DEVICE_INVALID_VIRQ,
								VM_DEVICE_INVALID_VIRQ);
		if(!vm_dev){
        	return -ENODEV;
		}
		vm_dev->priv_data = syscon_virtual_device_instance;
	}

	return 0;
}

static struct virt_device_config virt_syscon_cfg = {
	.hirq_num = VM_DEVICE_INVALID_VIRQ,
};

static struct virt_device_data virt_syscon_data_port = {
	.device_data = NULL,
};

static const struct virt_device_api virt_syscon_api = {
	.init_fn = vm_syscons_init,
	.virt_device_read = syscon_vdev_mem_read,
	.virt_device_write = syscon_vdev_mem_write,
};


/* Init after soc's configuration syscon.*/
ZVM_VIRTUAL_DEVICE_DEFINE(virt_syscon_init,
			POST_KERNEL, CONFIG_VM_SYSCON_CONTROLLER_INIT_PRIORITY,
			VIRT_SYSCON_NAME,
			virt_syscon_data_port,
			virt_syscon_cfg,
			virt_syscon_api);