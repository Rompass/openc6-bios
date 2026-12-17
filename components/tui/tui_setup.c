/*
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

#include "tui.h"
#include "hal_board.h"
#include "hal_clock.h"
#include "hal_flash.h"
#include "hal_power.h"
#include "hal_timer.h"
#include "hw_usb.h"
#include "nvram.h"
#include "management_engine.h"
#include "me_shared.h"
#include "led_mgmt.h"

#if !HAL_CAP_WIFI || HAL_CAP_TUI

/* ANSI Terminal Sequences (Never embed '0;' inside FG colors so BG stays intact) */
#define ANSI_CLR          "\033[2J\033[H"
#define ANSI_RESET        "\033[0m"
#define ANSI_BG_BLUE      "\033[44m"
#define ANSI_BLUE_WHITE   "\033[44;1;37m"
#define ANSI_BLUE_YELLOW  "\033[44;1;33m"
#define ANSI_BLUE_GRAY    "\033[44;22;37m"
#define ANSI_BLUE_GREEN   "\033[44;1;32m"
#define ANSI_YLW_WHITE    "\033[43;1;37m"
#define ANSI_SEL_ON       "\033[47;30m"
#define ANSI_HIDE_CUR     "\033[?25l"
#define ANSI_SHOW_CUR     "\033[?25h"

typedef enum {
    ITEM_CPU_FREQ = 0,
    ITEM_CPU_GOV,
    ITEM_BOD_LVL,
    ITEM_TEMP_TH,
    ITEM_TEMP_EM,
    ITEM_ZC6_SWAP,
    ITEM_DC_LOSS,
    ITEM_POST_LED,
    ITEM_AURA_MODE,
    ITEM_AURA_BR,
    ITEM_ACT_SAVE_REBOOT,
    ITEM_ACT_DEFAULTS,
    ITEM_ACT_EXIT_SHELL,
    ITEM_COUNT
} tui_item_t;

typedef struct {
    cpu_freq_t       cpu_freq;
    cpu_governor_t   cpu_gov;
    bod_level_t      bod_lvl;
    uint8_t          temp_th;
    uint8_t          temp_em;
    zc6_swap_mode_t  zc6_swap;
    dc_loss_action_t dc_loss;
    post_led_mode_t  post_led;
    aura_mode_t      aura_mode;
    uint8_t          aura_br;
} tui_cfg_t;

typedef enum {
    KEY_NONE = 0,
    KEY_UP,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    KEY_ENTER,
    KEY_QUIT
} tui_key_t;

static void tui_load_cfg(tui_cfg_t *cfg)
{
    nvram_get_cpu_freq(&cfg->cpu_freq);
    nvram_get_cpu_governor(&cfg->cpu_gov);
    nvram_get_bod_level(&cfg->bod_lvl);
    nvram_get_thermal_limits(&cfg->temp_th, &cfg->temp_em);
    nvram_get_zc6_swap_mode(&cfg->zc6_swap);
    nvram_get_dc_loss_action(&cfg->dc_loss);
    nvram_get_post_led_mode(&cfg->post_led);
    nvram_get_aura_mode(&cfg->aura_mode);
    nvram_get_aura_brightness(&cfg->aura_br);

    if (cfg->temp_th < 30 || cfg->temp_th > 80) cfg->temp_th = VAL_TEMP_THROTTLE_DEFAULT;
    if (cfg->temp_em < 50 || cfg->temp_em > 95) cfg->temp_em = VAL_TEMP_EMERGENCY_DEFAULT;
}

static void tui_save_cfg(const tui_cfg_t *cfg)
{
    nvram_set_cpu_freq(cfg->cpu_freq);
    nvram_set_cpu_governor(cfg->cpu_gov);
    nvram_set_bod_level(cfg->bod_lvl);
    nvram_set_thermal_limits(cfg->temp_th, cfg->temp_em);
    nvram_set_zc6_swap_mode(cfg->zc6_swap);
    nvram_set_dc_loss_action(cfg->dc_loss);
    nvram_set_post_led_mode(cfg->post_led);
    nvram_set_aura_mode(cfg->aura_mode);
    nvram_set_aura_brightness(cfg->aura_br);
}

static void tui_goto(int row, int col)
{
    char seq[24];
    snprintf(seq, sizeof(seq), "\033[%d;%dH", row, col);
    hw_usb_print(seq);
}

static bool tui_wait_rx_byte(uint8_t *out_byte, uint32_t timeout_ms)
{
    uint32_t waited_us = 0;
    uint32_t limit_us = timeout_ms * 1000U;
    while (!hw_usb_has_data()) {
        if (waited_us >= limit_us) {
            return false;
        }
        hal_timer_delay_us(500);
        waited_us += 500;
    }
    *out_byte = (uint8_t)hw_usb_getc();
    return true;
}

static tui_key_t tui_poll_key(void)
{
    if (!hw_usb_has_data()) {
        return KEY_NONE;
    }

    uint8_t c = (uint8_t)hw_usb_getc();

    if (c == '\033') {
        uint8_t next = 0;
        if (!tui_wait_rx_byte(&next, 30)) {
            return KEY_QUIT;
        }

        if (next == '[' || next == 'O') {
            uint8_t code = 0;
            if (tui_wait_rx_byte(&code, 30)) {
                /* Handle optional numeric prefix like ESC [ 1 ; ... */
                while (code >= '0' && code <= '?') {
                    if (!tui_wait_rx_byte(&code, 20)) {
                        return KEY_NONE;
                    }
                }
                switch (code) {
                    case 'A': return KEY_UP;
                    case 'B': return KEY_DOWN;
                    case 'C': return KEY_RIGHT;
                    case 'D': return KEY_LEFT;
                    default:  return KEY_NONE;
                }
            }
        }
        return KEY_NONE;
    }

    if (c == '\r' || c == '\n' || c == ' ') return KEY_ENTER;
    if (c == 'w' || c == 'W' || c == 'k' || c == 'K') return KEY_UP;
    if (c == 's' || c == 'S' || c == 'j' || c == 'J') return KEY_DOWN;
    if (c == 'a' || c == 'A' || c == 'h' || c == 'H' || c == '-') return KEY_LEFT;
    if (c == 'd' || c == 'D' || c == 'l' || c == 'L' || c == '+' || c == '=') return KEY_RIGHT;
    if (c == 'q' || c == 'Q') return KEY_QUIT;

    return KEY_NONE;
}

static void tui_adjust_item(tui_cfg_t *cfg, tui_item_t item, int dir)
{
    switch (item) {
        case ITEM_CPU_FREQ: {
            const cpu_freq_t opts[] = { CPU_FREQ_80MHZ, CPU_FREQ_120MHZ, CPU_FREQ_160MHZ };
            int idx = (cfg->cpu_freq == CPU_FREQ_80MHZ) ? 0 : (cfg->cpu_freq == CPU_FREQ_120MHZ ? 1 : 2);
            idx = (idx + dir + 3) % 3;
            cfg->cpu_freq = opts[idx];
            break;
        }
        case ITEM_CPU_GOV:
            cfg->cpu_gov = (cfg->cpu_gov == GOV_PERFORMANCE) ? GOV_DYNAMIC : GOV_PERFORMANCE;
            break;
        case ITEM_BOD_LVL:
            cfg->bod_lvl = (bod_level_t)(((int)cfg->bod_lvl + dir + 3) % 3);
            break;
        case ITEM_TEMP_TH: {
            int val = (int)cfg->temp_th + (dir * 5);
            if (val < 30) val = 30;
            if (val > 80) val = 80;
            if (val > (int)cfg->temp_em - 5) val = (int)cfg->temp_em - 5;
            cfg->temp_th = (uint8_t)val;
            break;
        }
        case ITEM_TEMP_EM: {
            int val = (int)cfg->temp_em + (dir * 5);
            if (val < 50) val = 50;
            if (val > 95) val = 95;
            if (val < (int)cfg->temp_th + 5) val = (int)cfg->temp_th + 5;
            cfg->temp_em = (uint8_t)val;
            break;
        }
        case ITEM_ZC6_SWAP:
            cfg->zc6_swap = (zc6_swap_mode_t)(((int)cfg->zc6_swap + dir + 4) % 4);
            break;
        case ITEM_DC_LOSS:
            cfg->dc_loss = (cfg->dc_loss == DC_LOSS_POWER_OFF) ? DC_LOSS_POWER_ON : DC_LOSS_POWER_OFF;
            break;
        case ITEM_POST_LED:
            cfg->post_led = (cfg->post_led == POST_LED_DISABLED) ? POST_LED_ENABLED : POST_LED_DISABLED;
            break;
        case ITEM_AURA_MODE:
            cfg->aura_mode = (aura_mode_t)(((int)cfg->aura_mode + dir + 3) % 3);
            break;
        case ITEM_AURA_BR: {
            int val = (int)cfg->aura_br + (dir * 16);
            if (val < 0) val = 0;
            if (val > 255) val = 255;
            cfg->aura_br = (uint8_t)val;
            break;
        }
        default:
            break;
    }
}

static void tui_format_item(const tui_cfg_t *cfg, tui_item_t item, const char **out_label, char *out_val, size_t max_len)
{
    switch (item) {
        case ITEM_CPU_FREQ:
            *out_label = "CPU Clock Ratio";
            snprintf(out_val, max_len, "< %d MHz >", (int)cfg->cpu_freq);
            break;
        case ITEM_CPU_GOV:
            *out_label = "Power Governor";
            snprintf(out_val, max_len, "< %s >",
                     cfg->cpu_gov == GOV_DYNAMIC ? "SchedUtil (Dynamic)" : "Performance (Fixed)");
            break;
        case ITEM_BOD_LVL:
            *out_label = "Brownout Protection";
            snprintf(out_val, max_len, "< %s >",
                     cfg->bod_lvl == BOD_STRICT ? "Strict (2.8V)" :
                     (cfg->bod_lvl == BOD_RELAXED ? "Relaxed (2.5V)" : "Disabled"));
            break;
        case ITEM_TEMP_TH:
            *out_label = "Thermal Throttle";
            snprintf(out_val, max_len, "< %u deg C >", cfg->temp_th);
            break;
        case ITEM_TEMP_EM:
            *out_label = "Thermal Emergency";
            snprintf(out_val, max_len, "< %u deg C >", cfg->temp_em);
            break;
        case ITEM_ZC6_SWAP:
            *out_label = "ZC6 Swap Engine";
            snprintf(out_val, max_len, "< %s >",
                     cfg->zc6_swap == ZC6_SWAP_BOTH ? "Both (Flash + ZSWAP)" :
                     (cfg->zc6_swap == ZC6_SWAP_FLASH ? "Flash Only (.zc6)" :
                     (cfg->zc6_swap == ZC6_SWAP_RAM ? "RAM Only (ZSWAP)" : "Disabled")));
            break;
        case ITEM_DC_LOSS:
            *out_label = "DC Loss Action";
            snprintf(out_val, max_len, "< %s >",
                     cfg->dc_loss == DC_LOSS_POWER_ON ? "Power On (S0)" : "Stay Off (S5)");
            break;
        case ITEM_POST_LED:
            *out_label = "POST LED Mode";
            snprintf(out_val, max_len, "< %s >",
                     cfg->post_led == POST_LED_ENABLED ? "Enabled" : "Disabled");
            break;
        case ITEM_AURA_MODE:
            *out_label = "Aura Sync Mode";
            snprintf(out_val, max_len, "< %s >",
                     cfg->aura_mode == AURA_STATIC ? "Static Blue" :
                     (cfg->aura_mode == AURA_RAINBOW ? "Rainbow Flow" : "Disabled"));
            break;
        case ITEM_AURA_BR:
            *out_label = "Aura Brightness";
            snprintf(out_val, max_len, "< %u / 255 >", cfg->aura_br);
            break;
        default:
            *out_label = "";
            out_val[0] = '\0';
            break;
    }
}

static void tui_draw_sysinfo(void)
{
    uint32_t mhz       = hal_clock_get_cpu_mhz();
    uint32_t temp      = management_engine_is_active() ? ulp_me_temperature : 0;
    uint32_t ram_tot   = heap_caps_get_total_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024;
    uint32_t ram_free  = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024;
    uint32_t flash_mb  = hal_flash_get_chip_size() / (1024 * 1024);

    char line[160];
    tui_goto(3, 1);
    snprintf(line, sizeof(line),
             ANSI_YLW_WHITE " CPU: %3lu MHz | Temp: %2lu C | ME: %-8s | RAM: %3lu/%3lu KB | Flash: %lu MB   " ANSI_BG_BLUE,
             (unsigned long)mhz,
             (unsigned long)temp,
             management_engine_is_active() ? "ACTIVE" : "DISABLED",
             (unsigned long)(ram_tot - ram_free),
             (unsigned long)ram_tot,
             (unsigned long)flash_mb);
    hw_usb_print(line);
}

static void tui_render_screen(const tui_cfg_t *cfg, tui_item_t sel, const char *status_msg)
{
    hw_usb_print(ANSI_BG_BLUE ANSI_CLR ANSI_HIDE_CUR);

    tui_goto(1, 1);
    hw_usb_print(ANSI_BLUE_WHITE "================== OPENC6 BIOS SETUP UTILITY (UART/USB TUI) ==================");

    tui_draw_sysinfo();

    tui_goto(4, 1);
    hw_usb_print(ANSI_BLUE_GRAY "------------------------------------------------------------------------------");

    for (int i = 0; i <= ITEM_AURA_BR; i++) {
        const char *label = "";
        char val[48];
        tui_format_item(cfg, (tui_item_t)i, &label, val, sizeof(val));

        tui_goto(5 + i, 3);
        char row[160];
        if (i == (int)sel) {
            snprintf(row, sizeof(row), ANSI_SEL_ON " > %-26s : %-32s " ANSI_BG_BLUE, label, val);
        } else {
            snprintf(row, sizeof(row), ANSI_BLUE_WHITE "   %-26s : " ANSI_BLUE_YELLOW "%-32s " ANSI_BG_BLUE, label, val);
        }
        hw_usb_print(row);
    }

    tui_goto(16, 1);
    hw_usb_print(ANSI_BLUE_GRAY "------------------------------------------------------------------------------");

    const char *act_labels[3] = {
        "[ Save & Reboot ]",
        "[ Load Defaults ]",
        "[ Exit to Shell ]"
    };

    tui_goto(17, 4);
    for (int a = 0; a < 3; a++) {
        tui_item_t item = (tui_item_t)(ITEM_ACT_SAVE_REBOOT + a);
        char btn[64];
        if (sel == item) {
            snprintf(btn, sizeof(btn), ANSI_SEL_ON " %s " ANSI_BG_BLUE "   ", act_labels[a]);
        } else {
            snprintf(btn, sizeof(btn), ANSI_BLUE_WHITE " %s " ANSI_BG_BLUE "   ", act_labels[a]);
        }
        hw_usb_print(btn);
    }

    tui_goto(19, 1);
    if (status_msg && status_msg[0] != '\0') {
        char st_line[160];
        snprintf(st_line, sizeof(st_line), ANSI_BLUE_YELLOW " Status: %-68s " ANSI_BG_BLUE, status_msg);
        hw_usb_print(st_line);
    } else {
        hw_usb_print(ANSI_BLUE_GRAY " Arrows/WASD: Navigate & Change | Enter: Select | Q/Esc: Exit to Shell        " ANSI_BG_BLUE);
    }
}

void tui_bios_setup_run(void)
{
    /* Drain stale RX characters */
    while (hw_usb_has_data()) {
        hw_usb_getc();
    }

    /* Suppress noisy INFO logs while TUI owns the terminal */
    esp_log_level_set("*", ESP_LOG_WARN);

    tui_cfg_t cfg;
    tui_load_cfg(&cfg);

    tui_item_t sel = ITEM_CPU_FREQ;
    char status_msg[72] = {0};
    bool dirty = true;
    uint32_t last_stat_ms = hal_timer_get_ms();

    while (1) {
        management_engine_pet_watchdog();

        if (dirty) {
            tui_render_screen(&cfg, sel, status_msg);
            dirty = false;
            last_stat_ms = hal_timer_get_ms();
        } else if ((hal_timer_get_ms() - last_stat_ms) >= 2000U) {
            tui_draw_sysinfo();
            last_stat_ms = hal_timer_get_ms();
        }

        tui_key_t key = tui_poll_key();
        if (key != KEY_NONE) {
            status_msg[0] = '\0';

            switch (key) {
                case KEY_UP:
                    sel = (tui_item_t)(((int)sel - 1 + ITEM_COUNT) % ITEM_COUNT);
                    dirty = true;
                    break;

                case KEY_DOWN:
                    sel = (tui_item_t)(((int)sel + 1) % ITEM_COUNT);
                    dirty = true;
                    break;

                case KEY_LEFT:
                    if (sel <= ITEM_AURA_BR) {
                        tui_adjust_item(&cfg, sel, -1);
                        dirty = true;
                    } else if (sel > ITEM_ACT_SAVE_REBOOT) {
                        sel = (tui_item_t)((int)sel - 1);
                        dirty = true;
                    }
                    break;

                case KEY_RIGHT:
                    if (sel <= ITEM_AURA_BR) {
                        tui_adjust_item(&cfg, sel, +1);
                        dirty = true;
                    } else if (sel < ITEM_ACT_EXIT_SHELL) {
                        sel = (tui_item_t)((int)sel + 1);
                        dirty = true;
                    }
                    break;

                case KEY_ENTER:
                    if (sel <= ITEM_AURA_BR) {
                        tui_adjust_item(&cfg, sel, +1);
                        dirty = true;
                    } else if (sel == ITEM_ACT_SAVE_REBOOT) {
                        tui_save_cfg(&cfg);
                        hw_usb_print(ANSI_RESET ANSI_CLR ANSI_SHOW_CUR);
                        hw_usb_print("[BIOS_SETUP] Settings saved to NVRAM. Rebooting...\r\n");
                        vTaskDelay(pdMS_TO_TICKS(300));
                        hal_power_reboot();
                    } else if (sel == ITEM_ACT_DEFAULTS) {
                        nvram_load_defaults();
                        tui_load_cfg(&cfg);
                        snprintf(status_msg, sizeof(status_msg), "Factory defaults restored into NVRAM!");
                        dirty = true;
                    } else if (sel == ITEM_ACT_EXIT_SHELL) {
                        hw_usb_print(ANSI_RESET ANSI_CLR ANSI_SHOW_CUR);
                        esp_log_level_set("*", ESP_LOG_INFO);
                        return;
                    }
                    break;

                case KEY_QUIT:
                    hw_usb_print(ANSI_RESET ANSI_CLR ANSI_SHOW_CUR);
                    esp_log_level_set("*", ESP_LOG_INFO);
                    return;

                default:
                    break;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

#else /* HAL_CAP_WIFI == 1 && HAL_CAP_TUI == 0 */

void tui_bios_setup_run(void)
{
}

#endif /* !HAL_CAP_WIFI || HAL_CAP_TUI */
