# SPDX-License-Identifier: Apache-2.0
# Copyright 2021-2022 HNU

add_subdirectory(os)
add_subdirectory(tools)
add_subdirectory(vdev)
add_subdirectory(ext_lib)

zephyr_sources_ifdef(
    CONFIG_ZVM
    vm_console.c
    vm_cpu.c
    vm_device.c
    vm_irq.c
    vm_manager.c
    vm_mm.c
    vm.c
    zvm_shell.c
    zvm.c
)

if(CONFIG_ZVM_OVERALL_DTB_FILE_SUPPORT)
    list(APPEND app_extra_libs libfdt.a)
endif()

target_link_libraries(app PRIVATE ${app_extra_libs})
