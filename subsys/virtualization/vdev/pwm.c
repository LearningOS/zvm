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
#include <virtualization/vdev/virt_device.h>

LOG_MODULE_DECLARE(ZVM_MODULE_NAME);

/**
 * @brief The init function of pwm, what will not init
 * the hardware device.
*/
static int virt_pwm_init(const struct device *dev)
{
	dev->state->init_res = VM_DEVICE_INIT_RES;
	ZVM_LOG_INFO("** Ready to init vm dev, dev name is: %s. \n", dev->name);

	return 0;
}

static int vm_pwm_init(const struct device *dev, struct vm *vm, struct virt_dev *vdev_desc)
{
	ARG_UNUSED(dev);
	ARG_UNUSED(vm);
	ARG_UNUSED(vdev_desc);

	return 0;
}


static struct virt_device_data virt_pwm_data = {
	.device_data = NULL,
};

static struct virt_device_config virt_pwm_cfg = {
	.reg_base = DT_REG_ADDR(DT_ALIAS(vmpwm8)),
	.reg_size = DT_REG_SIZE(DT_ALIAS(vmpwm8)),
	.device_config = NULL,
};

static const struct virt_device_api virt_pwm_api = {
	.init_fn = vm_pwm_init,
	.device_driver_api = NULL,
#ifdef CONFIG_PWM_INTERRUPT_DRIVEN
    .virt_irq_callback_set = NULL,
#endif
};


/**
 * @brief Define the pwm for vm.
*/
DEVICE_DT_DEFINE(DT_ALIAS(vmpwm8),
            &virt_pwm_init,
            NULL,
            &virt_pwm_data,
            &virt_pwm_cfg, POST_KERNEL,
            CONFIG_VM_PWM_CONTROLLER_INIT_PRIORITY,
            &virt_pwm_api);