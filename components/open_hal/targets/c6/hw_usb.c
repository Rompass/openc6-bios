/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "hw_usb.h"

/* Shared atomic spinlock guarding bare-metal USB-Serial-JTAG endpoint FIFOs */
volatile uint32_t g_hw_usb_lock = 0;

/* Active console telemetry tap hook for c6wsh web socket/chunked stream */
volatile hw_usb_tap_fn_t g_hw_usb_tap = NULL;
