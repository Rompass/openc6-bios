/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include "openc6_abi.h"
#include "hal_board.h"

void bios_core_start(void);
void bios_enter_s5_state(void);

const openc6_abi_t *bios_get_abi(void);
