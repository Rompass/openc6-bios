/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "sandbox.h"

/* Pointer to dynamically allocated arena block in internal DRAM */
uint8_t *g_sandbox_arena = NULL;

/* Total capacity of the active dynamic arena in bytes */
size_t g_sandbox_arena_size = 0;

/* Dedicated U-mode stack aligned per RISC-V RV32 calling convention */
uint8_t g_sandbox_stack[SANDBOX_STACK_SIZE] __attribute__((aligned(16)));
