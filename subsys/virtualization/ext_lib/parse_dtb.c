#include <kernel.h>
#include <sys/printk.h>
#include "parse_dtb.h"
#include "host_device.h"
#include "../ext_lib/libfdt.h"
#include "../ext_lib/libfdt_env.h"
#include "../ext_lib/libfdt_internal.h"

/* Over all device node lists. */
struct device_node *device_list_head = NULL;

#define MAX_DTS_DEPTH   50
static int cur_depth;
static unsigned long long overall_size;
static unsigned int total_addr_width[MAX_DTS_DEPTH], total_size_width[MAX_DTS_DEPTH];

static struct device_node *add_device_node(const char *name) {
    struct device_node *new_node = k_malloc(sizeof(struct device_node));
    if (!new_node) {
        return NULL;
    }
    new_node->name = name;
    new_node->dev_addr_size_pairs = NULL;
    new_node->addr_count = 0;
    new_node->interrupts.irqs = NULL;
    new_node->interrupts.trigger = 0;
    new_node->interrupts.irq_count = 0;
    new_node->next = device_list_head;
    device_list_head = new_node;
    return new_node;
}

static int  fdt_scan_node(unsigned int pub_addr_width, unsigned int pub_size_width, void *dtb,
            int *offset, int *depth, int old_depth)
{
    const char *name;
    const unsigned int *prop;
    int i, j, len, proplen, ret=0;
    unsigned long long addr_64=0, size_64=0;
	unsigned int prv_addr_width, prv_size_width;
    struct device_node *dev_node;
    struct device_addr_size_pair *dev_pairs;

    if (*offset < 0) {
        return -1;
    }
    name = fdt_get_name(dtb, *offset, &len);
    if (name == NULL) {
        if(*depth < 0)
            return -1;
        else
            return 0;
    }

	prv_addr_width = pub_addr_width;
    prv_size_width = pub_size_width;

    if(strncmp(name, "pcie", 4) == 0) {
        prop = fdt_getprop(dtb, *offset, "ranges", &proplen);
        if(prop == NULL){
            printk(" Empty ranges found. \n");
        }else{
            int len = proplen / sizeof(uint32_t);
            /* Add new device node. */
            dev_node = add_device_node(name);
            if(dev_node == NULL) {
                printk("Failed to add new device node!\n");
                return -1;
            }
            dev_pairs = k_malloc(len * sizeof(struct device_addr_size_pair));
            if (!dev_pairs) {
                return -1;              // 内存分配失败
            }
            const uint32_t *values = (const uint32_t *)prop;
            for (int i = 0; i < len; i += 7) {
                uint32_t cpu_addr_high = fdt32_to_cpu(values[i+3]);
                uint32_t cpu_addr_low = fdt32_to_cpu(values[i+4]);
                uint32_t cpu_size_high = fdt32_to_cpu(values[i+5]);
                uint32_t cpu_size_low = fdt32_to_cpu(values[i+6]);
                printk("PCIE CPU address base: 0x%x%08x\n", cpu_addr_high, cpu_addr_low);
                printk("PCIE CPU address size: 0x%x%08x\n", cpu_size_high, cpu_size_low);
                addr_64 = ((unsigned long long)cpu_addr_high)<<32 | cpu_addr_low;
                size_64 = ((unsigned long long)cpu_size_high)<<32 | cpu_size_low;
                dev_pairs[i].addr_base = addr_64;
                dev_pairs[i].size = size_64;
                overall_size += size_64;
                addr_64 = 0;
                size_64 = 0;
            }
            dev_node->dev_addr_size_pairs = dev_pairs;
            dev_node->addr_count = len;
        }
    }

    prop = fdt_getprop(dtb, *offset, "reg", &proplen);
    if (prop == NULL) {
        ;//printk(" No register found! \n");
    }else if(prv_size_width == 0){
        ;//printk("Width equal to 0! \n");
    }else{
        /* Add new device node. */
        dev_node = add_device_node(name);
        if(dev_node == NULL) {
            printk("Failed to add new device node!\n");
            return -1;
        }
		// printk("proplen: %d \n", proplen);

        dev_pairs = malloc(proplen / sizeof(unsigned int) * sizeof(struct device_addr_size_pair));
        if (!dev_pairs) {
            return -1;              // 内存分配失败
        }
        for(i = 0; i < (int)(proplen / sizeof(unsigned int)); i+=prv_addr_width+prv_size_width) {
            for(j=i; j < (int)(i+prv_addr_width); j++){
                addr_64 += ((unsigned long long)fdt32_to_cpu(prop[j]))<<(32*((i+prv_addr_width-1)-j));
            }
            dev_pairs[i].addr_base = addr_64;
            addr_64 = 0;
            for(j=i+prv_addr_width; j< (int)(i+prv_addr_width+prv_size_width); j++){
                size_64 += ((unsigned long long)fdt32_to_cpu(prop[j]))<<(32*((i+prv_addr_width+prv_size_width-1)-j));
            }
            dev_pairs[i].size = size_64;
            overall_size += size_64;
            size_64 = 0;
            dev_node->addr_count++;
        }
        dev_node->dev_addr_size_pairs = dev_pairs;

        /* 添加device的中断号 */
        prop = fdt_getprop(dtb, *offset, "interrupts", &proplen);
        if (prop) {
            int type, irq, trigger = 0;
            len = proplen / sizeof(uint32_t);
            dev_node->interrupts.irq_count = len / 3;
            dev_node->interrupts.irqs = k_malloc(len * sizeof(int));
            if (!dev_node->interrupts.irqs) {
                return -1;
            }

            for (int i = 0; i < len; i += 3) {
                type = fdt32_to_cpu(prop[i]);
                irq = fdt32_to_cpu(prop[i+1]);
                trigger = fdt32_to_cpu(prop[i+2]);
                // printk("device name: %s, Interrupt type: %d, irq: %d, trigger: %d\n", name, type, irq, trigger);
                if (type == 0) {
                    irq += 31;
                }
                dev_node->interrupts.irqs[i/3] = irq;
            }
            dev_node->interrupts.trigger = trigger;
        }
    }

next_node:

	/* Get the new address-cells and size-cells */
    prop = fdt_getprop(dtb, *offset, "#address-cells", &proplen);
    if(prop == NULL){
        prv_addr_width = pub_addr_width;
    }else{
        prv_addr_width = fdt32_to_cpu(prop[0]);
    }

    prop = fdt_getprop(dtb, *offset, "#size-cells", &proplen);
    if(prop==NULL){
        prv_size_width = pub_size_width;
    }else{
        prv_size_width = fdt32_to_cpu(prop[0]);
    }

    *offset = fdt_next_node(dtb, *offset, depth);
    if(*depth == old_depth){
        ret = fdt_scan_node(pub_addr_width, pub_size_width, dtb, offset, depth, *depth);
    }else if(*depth > old_depth){
        cur_depth++;
        total_addr_width[cur_depth] = prv_addr_width;
        total_size_width[cur_depth] = prv_size_width;
        ret = fdt_scan_node(total_addr_width[cur_depth], total_size_width[cur_depth], dtb, offset, depth, *depth);
    }else{
        cur_depth -= (old_depth - *depth);
        ret = fdt_scan_node(total_addr_width[cur_depth], total_size_width[cur_depth], dtb, offset, depth, *depth);
    }
    return ret;

}

int parse_system_dts(void* dt_phys)
{
	void *dtb = dt_phys;
    int offset, depth, proplen, ret=0;
    const unsigned int *prop;
    unsigned int pub_addr_width, pub_size_width;

	offset = fdt_path_offset(dtb, "/");

    prop = fdt_getprop(dtb, offset, "#address-cells", &proplen);
    if(prop == NULL){
        printk("Failed to get overall address-cells!, Set to default 2.\n");
        pub_addr_width = 2;
    }else{
        pub_addr_width = fdt32_to_cpu(prop[0]);
    }

    prop = fdt_getprop(dtb, offset, "#size-cells", &proplen);
    if(prop == NULL){
        printk("Failed to get overall size-cells!, Set to default 2.\n");
        pub_size_width = 2;
    }else{
        pub_size_width = fdt32_to_cpu(prop[0]);
    }
	depth = 0;
    offset = fdt_next_node(dtb, offset, &depth);
    cur_depth = depth;
    total_addr_width[depth] = pub_addr_width;
    total_size_width[depth] = pub_size_width;
    while (!ret) {
		printk("Enter loop, ready to scan fdt node!\n");
        ret = fdt_scan_node(pub_addr_width, pub_size_width, dtb, &offset, &depth, depth);
    }
	// printk("\n Overall size of this system is: %016llx \n", overall_size);

	return 0;
}

static void print_device_info(void) {
    struct device_node *node = device_list_head;
    while (node) {
        printk("Device name: %s\n", node->name);
        printk("\t Address \t size \n");
        for (uint64_t i = 0; i < node->addr_count; i++) {
            printk("\t 0x%lx \t 0x%lx \n", node->dev_addr_size_pairs[i].addr_base, node->dev_addr_size_pairs[i].size);
        }
        if(node->interrupts.irq_count > 0) {
            printk("Node Interrupts exist: ");
            for (int i = 0; i < node->interrupts.irq_count; i++) {
                printk("%d ", node->interrupts.irqs[i]);
            }
            printk("\n");
        }
        printk("-----------------------------------------------\n");
        node = node->next;
    }
}

static void remove_device_if_exists_inhost(void)
{
    struct device_node *prev_node = NULL;
    struct device_node *node = device_list_head;
    while (node != NULL) {
        if (is_in_host_device_list(node->name)) {
            if (prev_node == NULL) {
                device_list_head = node->next;
            } else {
                prev_node->next = node->next;
            }
            node = node->next;
            /*@TODO: Maybe need to free node.*/
        } else {
            prev_node = node;
            node = node->next;
        }
    }
}

struct device_node *zparse_fdt(void *fdt)
{

    if (fdt_check_header(fdt) != 0) {
        printk("Failed to get fdt header, return.\n");
        return NULL;
    }

    parse_system_dts(fdt);

    // printk("All the device info:\n");
    // printk("***************************************************\n");
    // print_device_info();
    // printk("***************************************************\n");
    remove_device_if_exists_inhost();

    return device_list_head;
}
