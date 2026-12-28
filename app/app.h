/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: the app's half of the contract with fm1-base. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "AMBIENT"
#define APP_SPLASH_RGB RGB(90, 200, 220)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
/* Bluetooth's sound encoder with its 64-bit multiplies in a function of their own (app.c): inlined among its 16-bit
 * loads, as it comes, they are the CPU fault of bsp/docs/CPU.md, all the time it streams */
#define SBC_DSP_OPT 1
/* the speaker's gain; 0 with the sound sent to USB, whose recording is taken before it (bt.h) */
extern volatile uint8_t out_usb;
#define APP_GAIN(m) (out_usb ? 0u : (m) * (m) >> 12)
/* the settings' save erases the flash in windows of 1 ms with the sound going on: as it comes, the sound is silenced for
 * the 8 to 17 ms an erase takes */
#define FM1B_ERASE_SLICED 1
#define APP_TOUCH                        /* velocity and pressure from the keys */
#define APP_CANVAS_PX (240u * 108u)      /* the tallest band drawn at once: the pool is needed for the echo */

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}   /* (OBJ_BLE: the Bluetooth devices and their keys) */
#define APP_BLE_AT_BOOT 0                /* the radio is silent until the player chooses a Bluetooth device (bt.h) */

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the tests' questions over USB (app.c app_sysex) */
#define APP_SYSEX
#define APP_RESTART
int app_sysex(const uint8_t *p, uint32_t n);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
