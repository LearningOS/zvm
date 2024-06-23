#ifndef PARSE_DTB_H_
#define PARSE_DTB_H_

#include <kernel.h>
#include "../ext_lib/libfdt.h"
#include "../ext_lib/libfdt_env.h"
#include "../ext_lib/libfdt_internal.h"

/* Device address and size pair. */
struct device_addr_size_pair {
    uint64_t addr_base;
    uint64_t size;
};

/* Device interrupt. */
struct device_interrupt {
    int trigger;
    int irq_count;
    int *irqs;
};

/* Device node name. */
struct device_node {
    const char *name;
    uint64_t addr_count;
    struct device_addr_size_pair *dev_addr_size_pairs;

    struct device_interrupt interrupts;
    struct device_node *next;
};

struct device_node *zparse_fdt(void *fdt);

#endif /* PARSE_DTB_H_ */