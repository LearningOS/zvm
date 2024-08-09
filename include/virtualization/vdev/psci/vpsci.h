/*
 * Copyright 2021-2022 HNU
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef __ZVM_VPSCI_H
#define __ZVM_VPSCI_H

#include <virtualization/arm/cpu.h>

int do_psci_call(struct vcpu *vcpu, arch_commom_regs_t *arch_ctxt);

#endif