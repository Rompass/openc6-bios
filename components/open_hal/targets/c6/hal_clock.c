/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "hal_clock.h"
#include "rom/ets_sys.h"

void hal_clock_set_cpu_mhz(uint32_t freq_mhz)
{
    hal_clock_set_cpu_mhz_raw(freq_mhz);
    ets_update_cpu_frequency(freq_mhz);
}
