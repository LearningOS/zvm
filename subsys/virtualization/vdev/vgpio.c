/*
 * Copyright 2023 HNU-ESNL
 * Copyright 2023 openEuler SIG-Zephyr
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <kernel.h>
#include <arch/cpu.h>
#include <init.h>
#include <device.h>
#include <devicetree.h>
#include <drivers/gpio.h>
#include <virtualization/zvm.h>
#include <virtualization/vdev/virt_device.h>
#include <virtualization/vdev/vgic_v3.h>
#include <virtualization/vdev/vgic_common.h>
#include <virtualization/vm_irq.h>


LOG_MODULE_DECLARE(ZVM_MODULE_NAME);

#define DEV_CFG(dev) \
	((const struct virt_device_config * const)(dev)->config)
#define DEV_DATA(dev) \
	((struct virt_device_data *)(dev)->data)

typedef void (*vgpio_irq_config_func_t)(const struct device *dev);

struct vgpio_device_config {
#if defined(CONFIG_GPIO_INTERRUPT_DRIVEN)
    vgpio_irq_config_func_t irq_config_func;
#endif
};

/**
 * @brief init network interface card for the vm. Including:
 * 1. Allocating virt device to vm, and build map.
 * 2. Setting the device's irq for binding virt interrupt with hardware interrupt.
*/
static int vm_gpio_init(const struct device *dev, struct vm *vm, struct virt_dev *vdev_desc)
{
	struct virt_dev *vdev;

    vdev = allocate_device_to_vm(dev, vm, vdev_desc, true, false);
	if(!vdev){
		ZVM_LOG_WARN("Init virt gpio device error\n");
        return -ENODEV;
	}

	vdev_irq_callback_user_data_set(dev, vm_device_callback_func, vdev);
	return 0;
}

static int vm_gpio_mem_read(struct virt_dev *vdev, uint64_t addr, uint64_t *value) {
	uint32_t read_value;
	read_value = sys_read32(addr);
	*(uint32_t *)value = read_value;

	if((addr - 0xfe760000 >= 0x0) && (addr - 0xfe760000 <= 0x10000)){
		printk("GPIO3 Read:addr is %llx, value is %x\n", addr, read_value);
	}

	return 0;
}

static int vm_gpio_mem_write(struct virt_dev *vdev, uint64_t addr, uint64_t *value) {
	uint32_t be_write_value, write_value, af_write_value;

	write_value = *(uint32_t *)value;
	be_write_value = sys_read32(addr);
	sys_write32(write_value, addr);
	af_write_value = sys_read32(addr);

	if((addr - 0xfe760000 >= 0x0) && (addr - 0xfe760000 <= 0x10000)){
		printk("GPIO3 Write:addr is %llx, be_value is %x, ne_value is %x, af_value is %x\n", addr, be_write_value, write_value, af_write_value);
	}

	return 0;
}

/**
 * @brief set the callback function for gpio which will be called
 * when virt device is bind to vm.
*/
static void virt_gpio_irq_callback_set(const struct device *dev,
						void *cb, void *user_data)
{
	/* Binding to the user's callback function and get the user data. */
	DEV_DATA(dev)->irq_cb = cb;
	DEV_DATA(dev)->irq_cb_data = user_data;
}

static const struct gpio_driver_api gpio_api;

static const struct virt_device_api virt_gpio_api = {
	.init_fn = vm_gpio_init,
	.virt_device_read = vm_gpio_mem_read,
	.virt_device_write = vm_gpio_mem_write,
	.device_driver_api = &gpio_api,
#ifdef CONFIG_GPIO_INTERRUPT_DRIVEN
    .virt_irq_callback_set = virt_gpio_irq_callback_set,
#endif	
};

/**
 * @brief The init function of gpio, what will not init
 * the hardware device, but get the device config for
 * zvm system.
*/
static int gpio_init(const struct device *dev)
{
	dev->state->init_res = VM_DEVICE_INIT_RES;
	ZVM_LOG_INFO("** Ready to init vm gpio, dev name is: %s. \n", dev->name);
#ifdef CONFIG_GPIO_INTERRUPT_DRIVEN
	((const struct vgpio_device_config * const)(DEV_CFG(dev)->device_config))->irq_config_func(dev);
#endif
	return 0;
}

#ifdef CONFIG_GPIO_INTERRUPT_DRIVEN

void virt_gpio_isr(const struct device *dev)
{
	struct virt_device_data *data = DEV_DATA(dev);
	/* Verify if the callback has been registered */
	if (data->irq_cb) {
		data->irq_cb(dev, data->irq_cb, data->irq_cb_data);
	}
}
#endif

#ifdef CONFIG_VM_GPIO3

#ifdef CONFIG_GPIO_INTERRUPT_DRIVEN
static void vmgpio3_irq_config_func(const struct device *dev)
{
	IRQ_CONNECT(DT_IRQN(DT_ALIAS(vmgpio3)),
		    DT_IRQ(DT_ALIAS(vmgpio3), priority),
		    virt_gpio_isr,
		    DEVICE_DT_GET(DT_ALIAS(vmgpio3)),
		    0);
	irq_enable(DT_IRQN(DT_ALIAS(vmgpio3)));
}
#endif

static struct virt_device_data virt_gpio3_data_port;

static struct vgpio_device_config vmgpio3_cfg_port = {
#ifdef CONFIG_GPIO_INTERRUPT_DRIVEN
	.irq_config_func = vmgpio3_irq_config_func,
#endif
};


static struct virt_device_config virt_gpio3_cfg = {
	.reg_base = DT_REG_ADDR(DT_ALIAS(vmgpio3)),
	.reg_size = DT_REG_SIZE(DT_ALIAS(vmgpio3)),
	.hirq_num = DT_IRQN(DT_ALIAS(vmgpio3)),
	.device_config = &vmgpio3_cfg_port,
};

/**
 * @brief Define the gpio3 description for zvm.
*/
DEVICE_DT_DEFINE(DT_ALIAS(vmgpio3),
            &gpio_init,
            NULL,
            &virt_gpio3_data_port,
            &virt_gpio3_cfg, POST_KERNEL,
            CONFIG_GPIO_INIT_PRIORITY,
            &virt_gpio_api);

#endif /* CONFIG_VM_GPIO3 */
