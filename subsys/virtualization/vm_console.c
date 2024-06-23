/*
 * Copyright 2021-2022 HNU-ESNL
 * Copyright 2023 openEuler SIG-Zephyr
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr.h>
#include <kernel.h>
#include <drivers/uart.h>
#include <kernel_arch_interface.h>
#include <virtualization/vm_console.h>
#include <virtualization/zvm.h>
#include <virtualization/arm/mm.h>
#include <virtualization/vdev/vgic_common.h>
#include <virtualization/vdev/vgic_v3.h>
#include <virtualization/vm_mm.h>
#include <virtualization/vm_device.h>

LOG_MODULE_DECLARE(ZVM_MODULE_NAME);

int vm_console_create(struct vm *vm)
{
    struct  _dnode *d_node, *ds_node;
    struct virt_dev *vm_dev, *chosen_dev = NULL;
    struct zvm_dev_lists* vdev_list;
    const struct device *dev;

    vdev_list = get_zvm_dev_lists();
    SYS_DLIST_FOR_EACH_NODE_SAFE(&vdev_list->dev_idle_list, d_node, ds_node){
        vm_dev = CONTAINER_OF(d_node, struct virt_dev, vdev_node);
        /* host uart device ? */
        if(!strncmp(VM_DEFAULT_CONSOLE_NAME, vm_dev->name, VM_DEFAULT_CONSOLE_NAME_LEN)) {
            chosen_dev = vm_virt_dev_add(vm, "vm-console", true, false,
                                vm_dev->vm_vdev_paddr, VM_DEBUG_CONSOLE_BASE,
                                vm_dev->vm_vdev_size, vm_dev->hirq, VM_DEBUG_CONSOLE_IRQ);
            if(!chosen_dev){
                ZVM_LOG_WARN("there are no idle console uart for vm!");
                return -ENODEV;
            }
            /* move device to used node! */
            sys_dlist_remove(&vm_dev->vdev_node);
            sys_dlist_append(&vdev_list->dev_used_list, &vm_dev->vdev_node);

            vm_device_irq_init(vm, chosen_dev);
            dev = (struct device *)vm_dev->priv_data;
            virt_device_irq_callback_data_set(chosen_dev->hirq, 0, chosen_dev);
            //vdev_irq_callback_user_data_set(dev, vm_device_callback_func, chosen_dev);
            ZVM_LOG_INFO("** Add %s device to vm successful. \n", chosen_dev->name);
            return 0;
        }
    }
    return -ENODEV;
}
