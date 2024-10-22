/*
 * Copyright 2023-2024 HNU-ESNL
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ZEPHYR_INCLUDE_VIRTUALIZATION_VDEV_VIRT_CLOCK_H_
#define ZEPHYR_INCLUDE_VIRTUALIZATION_VDEV_VIRT_CLOCK_H_

#include <zephyr.h>
#include <kernel.h>
#include <devicetree.h>
#include <spinlock.h>


/* The clock node */
struct virt_clk {
	const char *name;

	uint32_t reg_base;
	uint32_t reg_size;
	void *clk_reg;

	sys_dnode_t clk_node;
};

/* The clock list */
struct virt_clk_list {
	struct k_spinlock vclk_lock;

	uint16_t clk_num;
	sys_dlist_t clk_list;
};

#endif /* ZEPHYR_INCLUDE_VIRTUALIZATION_VDEV_VIRT_CLOCK_H_ */
