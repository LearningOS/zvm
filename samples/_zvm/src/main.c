/*
 * Copyright 2021-2022 HNU
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr.h>
#include <kernel.h>
#include <sys/printk.h>
#include <sys/mem_manage.h>
#include <shell/shell.h>
#include <shell/shell_uart.h>
#include <drivers/uart.h>
#include <kernel/thread.h>
#include <timing/timing.h>
#include <sys/time_units.h>
#include <virtualization/vdev/shmem.h>
#include <device.h>
#include <virtualization/vdev/virt_device.h>

#define DEV_CFG(dev) ((const struct virt_device_config *const)(dev)->config)
#define DEV_DATA(dev) ((struct virt_device_data *)(dev)->data)

/* For test time slice vm change */
int main(int argc, char **argv)
{
	printk("--Init zvm successful! --\n");
	printk("--Ready to input shell cmd to create and build vm!--\n");

	return 0;
}
