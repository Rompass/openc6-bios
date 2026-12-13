/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

/**
 * @brief Reads AI Tweaker configurations from NVRAM and applies them to the SoC.
 * Configures the active core frequency limits, PMU profiles, and BOD state.
 */
void power_tweaker_apply_bios_settings(void);
