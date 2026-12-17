/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

/**
 * @brief Launches the interactive ANSI BIOS Setup TUI over bare-metal USB/UART.
 * Returns only when the user selects [ Exit to Shell ].
 */
void tui_bios_setup_run(void);
