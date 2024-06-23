/*
 * Copyright 2021-2022 HNU
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr.h>
#include <kernel.h>
#include <sys/printk.h>

/* For test time slice vm change */
int main(int argc, char **argv)
{
	printk("--Init zvm successful! --\n");
	printk("--Ready to input shell cmd to create and build vm!--\n");

	return 0;
}
