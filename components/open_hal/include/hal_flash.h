/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef HAL_FLASH_H
#define HAL_FLASH_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define FLASH_SECTOR_SIZE 4096
#define FLASH_SIZE   (1024 * 1024)

void flash_read(uint32_t addr, uint8_t *buf, size_t size);
void flash_write(uint32_t addr, const uint8_t *buf, size_t size);
void flash_erase_sector(uint32_t sector_num);
void hal_flash_init(void);
bool hal_flash_is_ready(void);
uint32_t hal_flash_get_size(void);
uint32_t hal_flash_get_chip_size(void);

#endif
