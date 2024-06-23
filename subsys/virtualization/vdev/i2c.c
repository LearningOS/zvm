/*
 * Copyright 2024 HNU-ESNL
 * Copyright 2024 openEuler SIG-Zephyr
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <kernel.h>
#include <arch/cpu.h>
#include <init.h>
#include <device.h>
#include <devicetree.h>
#include <virtualization/zvm.h>
#include <virtualization/vm_device.h>

LOG_MODULE_DECLARE(ZVM_MODULE_NAME);

#define DEV_CFG(dev) \
	((const struct virt_device_config * const)(dev)->config)
#define DEV_DATA(dev) \
	((struct virt_device_data *)(dev)->data)

/**
 * @brief The init function of i2c, what will not init
 * the hardware device.
*/
static int virt_i2c_init(const struct device *dev)
{
	dev->state->init_res = VM_DEVICE_INIT_RES;
	ZVM_LOG_INFO("** Ready to init vm dev, dev name is: %s. \n", dev->name);
#ifdef CONFIG_VM_I2C_INTERRUPT_DRIVEN
	((const struct uart_device_config * const)(DEV_CFG(dev)->device_config))->irq_config_func(dev);
#endif
	return 0;
}

static int vm_i2c_init(const struct device *dev, struct vm *vm, struct virt_dev *vdev_desc)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(vm);
	ARG_UNUSED(vdev_desc);
	return 0;
}

void virt_i2c_isr(const struct device *dev)
{
	struct virt_device_data *data = DEV_DATA(dev);
	/* Verify if the callback has been registered */
	if (data->irq_cb) {
//		uart_irq_update(dev);
		data->irq_cb(dev, data->irq_cb, data->irq_cb_data);
	}
}

/**
 * @brief set the callback function for serial which will be called
 * when virt device is bind to vm.
*/
static void virt_i2c_irq_callback_set(const struct device *dev,
						void *cb, void *user_data)
{
	/* Binding to the user's callback function and get the user data. */
	DEV_DATA(dev)->irq_cb = cb;
	DEV_DATA(dev)->irq_cb_data = user_data;
}

static void i2c2_irq_config_func(const struct device *dev)
{
	IRQ_CONNECT(DT_IRQN(DT_ALIAS(vmi2c2)),
		    DT_IRQ(DT_ALIAS(vmi2c2), priority),
		    virt_i2c_isr,
		    DEVICE_DT_GET(DT_ALIAS(vmi2c2)),
		    0);
	irq_enable(DT_IRQN(DT_ALIAS(vmi2c2)));
}

static struct virt_device_data virt_i2c_data = {
	.device_data = NULL,
};

static struct virt_device_config virt_i2c_cfg = {
	.reg_base = DT_REG_ADDR(DT_ALIAS(vmi2c2)),
	.reg_size = DT_REG_SIZE(DT_ALIAS(vmi2c2)),
	.hirq_num = DT_IRQN(DT_ALIAS(vmi2c2)),
	.device_config = NULL,
};

static const struct virt_device_api virt_i2c_api = {
	.init_fn = vm_i2c_init,
	.device_driver_api = NULL,
#ifdef CONFIG_VM_I2C_INTERRUPT_DRIVEN
    .virt_irq_callback_set = virt_i2c_irq_callback_set,
#endif
};


/**
 * @brief Define the i2c for vm.
*/
DEVICE_DT_DEFINE(DT_ALIAS(vmi2c2),
            &virt_i2c_init,
            NULL,
            &virt_i2c_data,
            &virt_i2c_cfg, POST_KERNEL,
            CONFIG_VM_I2CBUS_CONTROLLER_INIT_PRIORITY,
            &virt_i2c_api);



static struct virt_device_data virt_i2c5_data = {
	.device_data = NULL,
};

static struct virt_device_config virt_i2c5_cfg = {
	.reg_base = DT_REG_ADDR(DT_ALIAS(vmi2c5)),
	.reg_size = DT_REG_SIZE(DT_ALIAS(vmi2c5)),
	.hirq_num = DT_IRQN(DT_ALIAS(vmi2c5)),
	.device_config = NULL,
};

static const struct virt_device_api virt_i2c5_api = {
	.init_fn = vm_i2c_init,
	.device_driver_api = NULL,
#ifdef CONFIG_VM_I2C_INTERRUPT_DRIVEN
    .virt_irq_callback_set = virt_i2c_irq_callback_set,
#endif
};


/**
 * @brief Define the i2c for vm.
*/
DEVICE_DT_DEFINE(DT_ALIAS(vmi2c5),
            &virt_i2c_init,
            NULL,
            &virt_i2c5_data,
            &virt_i2c5_cfg, POST_KERNEL,
            CONFIG_VM_I2CBUS_CONTROLLER_INIT_PRIORITY,
            &virt_i2c5_api);