/*
 * Copyright 2021-2022 HNU-ESNL
 * Copyright 2023 openEuler SIG-Zephyr
 *
 * SPDX-License-Identifier: Apache-2.0
 */


#ifndef HOST_DEVICE_H
#define HOST_DEVICE_H

#include <kernel.h>
#include <zephyr.h>

#define HOST_DEVICE_NUM 20

#ifdef CONFIG_SOC_QEMU_CORTEX_MAX
char host_device_list[][HOST_DEVICE_NUM] = {
    "interrupt-controller@8000000",
    "uart@9000000",
    "memory@40000000",
    "its@8080000",
    "flash@0",
    "memory@f2000000",
    "memory@f3000000",
};
#endif

static inline bool is_in_host_device_list(const char* str) {
    const int ARRAY_SIZE = sizeof(host_device_list) / sizeof(host_device_list[0]);
    for (int i = 0; i < ARRAY_SIZE; i++) {
        if (strcmp(str, host_device_list[i]) == 0) {
            return true;
        }
    }
    return false;
}

#endif /* HOST_DEVICE_H */