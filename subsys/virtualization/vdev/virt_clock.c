/*
 * Copyright 2023-2024 HNU-ESNL
 * Copyright 2023-2024 openEuler SIG-Zephyr
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Provide a common clock controller for each vm to
 * operate system clock.
 */
#include <kernel.h>
#include <zephyr.h>
#include <device.h>
#include <string.h>
#include <devicetree.h>
#include <kernel_structs.h>
#include <init.h>
#include <virtualization/zvm.h>
#include <virtualization/vdev/virt_clock.h>
#include <virtualization/vm_device.h>
#include <drivers/pinctrl/rk3568_reg_map.h>

LOG_MODULE_DECLARE(ZVM_MODULE_NAME);
#define CRU_REG(offset) (CRU_BASE + (offset))

#define VM_CLKCON_NAME			vm_clock

#define DEV_DATA(dev) \
	((struct virt_device_data *)(dev)->data)

struct virt_clk_list overall_clocks;

static const struct virtual_device_instance *clk_virtual_device_instance;

static bool first_entry_flag = false;

uint32_t zephyr_cru_space[20] = {
	CRU_REG(CRU_CLKSEL_CON72_OFFSET),
    CRU_REG(CRU_CLKSEL_CON71_OFFSET),
    CRU_REG(CRU_GATE_CON30_OFFSET),
    CRU_REG(CRU_GATE_CON31_OFFSET),
    CRU_REG(CRU_GATE_CON32_OFFSET),
};

static uint32_t fake_write_addr = 0;
static uint32_t fake_write_value = 0;

/**
 * @brief Defines an enum type to represent different virtual machine types.
 */
static enum vm_type {
    VM_TYPE_UNKNOWN = 0,
    VM_TYPE_ZEPHYR,
    VM_TYPE_LINUX,
    /* More virtual machine types can be added in the future */
};

/**
 * @brief Returns the corresponding enum value based on the virtual machine name.
 *
 * @param vm_name A string representing the name of the virtual machine.
 *
 * @return The enum value of the virtual machine type. Returns VM_TYPE_UNKNOWN if
 *         the name does not match any known virtual machine type.
 */
enum vm_type get_vm_type(const char *vm_name) {
    if (strcmp(vm_name, "zephyr_os-0") == 0) {
        return VM_TYPE_ZEPHYR;
    } else if (strcmp(vm_name, "linux_os-1") == 0) {
        return VM_TYPE_LINUX;
    } else {
        return VM_TYPE_UNKNOWN;
    }
}

int z_info_sys_clkcon(const char *name, uint32_t addr_base,
                              uint32_t addr_size, void *priv)
{
    ARG_UNUSED(priv);
	k_spinlock_key_t key;
	struct virt_clk *clk;

	clk = (struct virt_clk *)k_malloc(sizeof(struct virt_clk));
    if (!clk) {
        ZVM_LOG_ERR("Allocate memory for clk Error.\n");
        return -ENOMEM;
    }
	clk->reg_base = addr_base;
	clk->reg_size = addr_size;
	clk->name = name;

	/* Add clock info to overall lists. */
	key = k_spin_lock(&overall_clocks.vclk_lock);
	/* dlist must be init to address to itself.*/
	if(!first_entry_flag){
		sys_dlist_init(&overall_clocks.clk_list);
		first_entry_flag = true;
	}
	sys_dlist_append(&overall_clocks.clk_list, &clk->clk_node);
	overall_clocks.clk_num++;
	k_spin_unlock(&overall_clocks.vclk_lock, key);

	return 0;
}

/**
 * @brief: Get the virtual clock controller, and set a
 * pre_kernel configuration for the virtual clock.
*/
static int virt_clock_init(const struct device *dev)
{
	ARG_UNUSED(dev);
	int i;

	for (i = 0; i < zvm_virtual_devices_count_get(); i++) {
		const struct virtual_device_instance *virtual_device = zvm_virtual_device_get(i);
		if(strcmp(virtual_device->name, TOSTRING(VM_CLKCON_NAME))){
			continue;
		}
		DEV_DATA(virtual_device)->vdevice_type |= VM_DEVICE_PRE_KERNEL_1;
		clk_virtual_device_instance = virtual_device;
		break;
	}
	return 0;
}

static struct virt_device_config virt_clock_cfg = {
	.hirq_num = VM_DEVICE_INVALID_VIRQ,
};

static struct virt_device_data virt_clock_data_port = {
	.device_data = NULL,
};

/**
 * @brief init vm clock device for each vm.
*/
static int vm_clock_init(const struct device *dev, struct vm *vm, struct virt_dev *vdev_desc)
{
	ARG_UNUSED(dev);
	struct virt_dev *vm_dev;
	struct virt_clk *virt_clk_dev;
	struct  _dnode *d_node, *ds_node;

	/* scan the system clock list and get the clock device */
	SYS_DLIST_FOR_EACH_NODE_SAFE(&overall_clocks.clk_list, d_node, ds_node){
		virt_clk_dev = CONTAINER_OF(d_node, struct virt_clk, clk_node);
		vm_dev = vm_virt_dev_add(vm, virt_clk_dev->name, false, false,
								virt_clk_dev->reg_base, virt_clk_dev->reg_base,
								virt_clk_dev->reg_size, VM_DEVICE_INVALID_VIRQ,
								VM_DEVICE_INVALID_VIRQ);
		if(!vm_dev){
        	return -ENODEV;
		}
		vm_dev->priv_data = clk_virtual_device_instance;
	}

	return 0;
}

int clk_vdev_mem_read(struct virt_dev *vdev, uint64_t addr, uint64_t *value)
{
	uint32_t read_value;

	if(addr == fake_write_addr){
		*(uint32_t *)value = fake_write_value;
		return 0;
	}

	read_value = sys_read32(addr);
	*(uint32_t *)value = read_value;

	return 0;
}

static void fake_write(uint64_t addr,uint64_t value){
	fake_write_addr = addr;
	fake_write_value = value;
	ZVM_LOG_INFO("^^Invalid cru_addr =%x,value=%x\n",addr,value);
	return;
}

int clk_vdev_mem_write(struct virt_dev *vdev, uint64_t addr, uint64_t *value)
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
            for (int i = 0; i < ARRAY_SIZE(zephyr_cru_space); i++) {
                if (addr == zephyr_cru_space[i]) {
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

static const struct virt_device_api virt_clock_api = {
	.init_fn = vm_clock_init,
	.virt_device_read = clk_vdev_mem_read,
	.virt_device_write = clk_vdev_mem_write,
};

/* Init after soc's clock. */
ZVM_VIRTUAL_DEVICE_DEFINE(virt_clock_init,
			POST_KERNEL, CONFIG_VM_CLOCK_SYSTEM_CONTROLLER_INIT_PRIORITY,
			VM_CLKCON_NAME,
			virt_clock_data_port,
			virt_clock_cfg,
			virt_clock_api);
