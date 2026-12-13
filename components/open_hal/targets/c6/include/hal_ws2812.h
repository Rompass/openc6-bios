/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include <stdint.h>

void hal_ws2812_init(void);
void hal_ws2812_unlock(void);
void hal_ws2812_write_rgb(uint8_t r, uint8_t g, uint8_t b);
void hal_ws2812_latch_low(void);
