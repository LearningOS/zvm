# SPDX-License-Identifier: Apache-2.0
# Copyright 2023-2024 HNU

zephyr_sources_ifdef(
    CONFIG_ZVM_OVERALL_DTB_FILE_SUPPORT
    parse_dtb.c
)
