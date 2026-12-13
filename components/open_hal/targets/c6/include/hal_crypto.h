/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include <stdint.h>

/**
 * @brief Computes standard 256-bit SHA-256 hash digest.
 * Implementation can be software-emulated or hardware-accelerated.
 *
 * @param input Pointer to source data buffer.
 * @param len Byte length of input data.
 * @param output Destination buffer for 32-byte hash digest.
 */
void hal_crypto_sha256(const uint8_t *input, uint32_t len, uint8_t *output);
