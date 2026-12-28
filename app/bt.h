/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Donald Natale */
/* fm1-ambient: where the sound goes. SAVE opens a list: the speaker (and the headphone jack), USB, the Bluetooth
 * devices remembered, those found around. A knob moves along it, SAVE chooses. The streaming is fm1-base's (plat_bta_*).
 * While USB or a Bluetooth device is chosen the speaker is silent, also while it connects and after it has dropped: only
 * a first connection that fails goes back to the speaker. USB always carries the sound, at MASTER, as it did before. Bluetooth MIDI stays off: nobody nearby can play this FM-1. */
#pragma once
#define BT_ROWS 14u                      /* the speaker, USB, 4 remembered, 8 found */
enum { OUT_SPEAKER, OUT_BT, OUT_USB, NOUT };
volatile uint8_t out_usb;                /* APP_GAIN (app.h) reads it */
static struct {
    volatile uint8_t out, want;          /* OUT_*; a Bluetooth device is chosen */
    uint8_t page, sel, up, ever, boot;   /* the list is open, its row; it streams; it has, since it was chosen; chosen at power-on */
    uint32_t page_t, scan_t, try_t;      /* the last touch of the list, scan, attempt */
    char name[17];
} bt;

/* row i -> what it is: 0 none, 1 the speaker, 2 remembered (n), 3 found (n), 4 USB */
static uint32_t bt_row(uint32_t i, char *name, int *n)
{
    char k[17];
    int a, b;
    if (!i) {
        name[0] = 0;
        cat(name, "SPEAKER");
        return 1;
    }
    if (!--i) {
        name[0] = 0;
        cat(name, "USB");
        return 4;
    }
    for (a = 0; a < 4 && plat_bta_known(a, name); a++)
        if (!--i) {
            *n = a;
            return 2;
        }
    for (a = 0; a < 8 && plat_bta_found(a, name); a++) {
        for (b = 0; b < 4 && plat_bta_known(b, k) && !is(k, name); b++)
            ;
        if (b < 4 && plat_bta_known(b, k))
            continue;                    /* (remembered: listed above) */
        if (!--i) {
            *n = a;
            return 3;
        }
    }
    return 0;
}
static uint32_t bt_rows(void)
{
    char t[17];
    int n;
    uint32_t i = 1;
    while (i < BT_ROWS && bt_row(i, t, &n))
        i++;
    return i;
}
static int bt_busy(void)
{
    int s = plat_bta_state();
    return s == PLAT_BTA_PAGING || s == PLAT_BTA_LINKED || s == PLAT_BTA_SETUP || s == PLAT_BTA_STREAMING;
}
static void bt_radio(void)               /* on, for the audio alone */
{
    plat_ble_enable(0);
    plat_bta_on(1);
}
static void sound_to(uint32_t out)
{
    bt.out = (uint8_t)out;
    bt.want = out == OUT_BT;
    bt.up = bt.ever = 0;
    out_usb = out == OUT_USB;
    plat_usb_audio_full(out == OUT_USB); /* (the recording first, then the speaker's gain, 0) */
}
static void bt_speaker(uint32_t out)     /* the speaker, or USB: Bluetooth let go */
{
    sound_to(out);
    bt.boot = 0;
    if (bt_busy())
        plat_bta_hangup();
    changed();
}
static void bt_open(uint32_t now)
{
    bt.page = 1;
    bt.page_t = now;
    bt.scan_t = now - 60000u;
    bt.sel = bt.want ? 2u : bt.out == OUT_USB ? 1u : 0u;          /* (the last one is the first remembered) */
    bt_radio();
    ui.redraw = 1;
}
static void bt_close(void)
{
    if (!bt.page)
        return;
    bt.page = 0;
    if (plat_bta_state() == PLAT_BTA_SCANNING)
        plat_bta_scan(0);
    ui.redraw = 1;
}
static void bt_choose(uint32_t now, int forget)
{
    char name[17] = "";
    int n = 0;
    uint32_t what = bt_row(bt.sel, name, &n);
    bt.page_t = now;
    if (what == 1u || what == 4u) {
        bt_speaker(what == 1u ? OUT_SPEAKER : OUT_USB);
        app_say(what == 1u ? "SPEAKER" : "USB, NO SPEAKER", "");
        bt_close();
        return;
    }
    if (what < 2u)
        return;
    if (forget) {
        if (what == 2u) {
            if (bt.want && !n)
                bt_speaker(OUT_SPEAKER);
            plat_bta_forget(n);
            app_say("FORGOTTEN", "");
            bt.sel = 0;
        }
        return;
    }
    if (bt.up && what == 2u && !n) {     /* it plays there already */
        bt_close();
        return;
    }
    plat_bta_scan(0);
    if (what == 2u)
        (void)plat_bta_reconnect(n);
    else
        plat_bta_pick(n);
    bt.name[0] = 0;
    cat(bt.name, name);
    sound_to(OUT_BT);
    bt.boot = 0;
    bt.try_t = now;
    bt.sel = 2;
    changed();
    app_say("CONNECTING", "");
}
static void bt_tick(uint32_t now)        /* main loop */
{
    const int st = plat_bta_state();
    static uint32_t drawn;
    if (bt.out == OUT_USB && bt.boot) {  /* power-on with USB chosen: a computer, or the speaker */
        if (plat_usb_alive())
            bt.boot = 0;
        else if (now - bt.try_t > 8000u) {
            bt_speaker(OUT_SPEAKER);
            app_say("NO COMPUTER", "");
        }
    } else if (bt.boot == 1u) {                 /* power-on: the radio, then the last device once it is ready */
        bt_radio();
        bt.boot = 2;
        bt.try_t = now;
    } else if (bt.boot == 2u) {
        if (plat_bta_known(0, bt.name) && !plat_bta_reconnect(0)) {
            bt.boot = 0;
            bt.try_t = now;
        } else if (now - bt.try_t > 8000u) {
            bt_speaker(OUT_SPEAKER);
            app_say("NO BLUETOOTH", "");
        }
        return;
    }
    if (bt.want && st == PLAT_BTA_STREAMING && !bt.up) {
        bt.up = bt.ever = 1;
        (void)plat_bta_known(0, bt.name);
        app_say(bt.name, "");
        bt_close();
        changed();
    } else if (bt.want && st != PLAT_BTA_STREAMING) {
        if (bt.up) {
            bt.up = 0;
            bt.try_t = now;
            app_say("LOST", bt.name);
        }
        if (!bt_busy() && now - bt.try_t > 3000u) {   /* (a moment for a new try to begin) */
            if (!bt.ever) {              /* it never answered: the speaker again */
                bt_speaker(OUT_SPEAKER);
                app_say("NO ANSWER", "");
            } else if (now - bt.try_t > 10000u && !bt.page) {
                bt.try_t = now;
                (void)plat_bta_reconnect(0);
            }
        }
    } else if (!bt.want && st == PLAT_BTA_STREAMING)
        plat_bta_hangup();               /* (it connected after all) */
    if (!bt.want && !bt.page && st != PLAT_BTA_OFF && !bt_busy())
        plat_bta_on(0);                  /* the radio is quiet with the speaker */
    if (!bt.page)
        return;
    if (now - bt.page_t > 30000u) {
        bt_close();
        return;
    }
    if (!bt_busy() && st != PLAT_BTA_SCANNING && st != PLAT_BTA_OFF && now - bt.scan_t > 12000u
        && (!bt.want || now - bt.try_t > 3000u)) {
        plat_bta_scan(now - bt.scan_t > 30000u ? 1 : 2);
        bt.scan_t = now;
    }
    if (now - drawn > 300u) {
        drawn = now;
        ui.redraw = 1;
    }
}
static int bt_silent(void) { return bt.want && !bt.up; }   /* chosen, not there: the speaker says nothing meanwhile */
static int out_there(void) { return bt.out == OUT_BT ? bt.up : bt.out != OUT_USB || plat_usb_alive(); }
static uint32_t bt_lamp(uint32_t now)
{
    return !out_there() ? (now / 400u % 2u ? 1u : 3u) : bt.page || bt.out ? 3u : 1u;
}
static void bt_draw(void)
{
    char t[17];
    int n = 0;
    uint32_t i, rows = bt_rows(), top = bt.sel > 3u ? bt.sel - 3u : 0u, now = plat_ms();
    const int st = plat_bta_state();
    cv_begin(240, 96, C_BLACK);
    cv_text(8, 2, &FONT_XS, "OUTPUT", RGB(110, 170, 255));
    if (st == PLAT_BTA_SCANNING)
        cv_text(150, 2, &FONT_XS, "LOOKING", now / 400u % 2u ? C_GRAY : C_WHITE);
    for (i = top; i < rows && i < top + 4u; i++) {
        int32_t y = 20 + (int32_t)(i - top) * 19;
        uint32_t what = bt_row(i, t, &n);
        const char *say = what == 1u ? (bt.out ? "" : "ON") : what == 4u ? (bt.out == OUT_USB ? "ON" : "") : what == 2u && !n && bt.want ? (bt.up ? "ON" : "WAIT")
                        : what == 3u ? "NEW" : "";
        if (i == bt.sel)
            cv_rect(4, y - 2, 232, 18, C_LINE);
        cv_text(10, y, &FONT_XS, t, i == bt.sel ? C_WHITE : C_GRAY);
        cv_text(196, y, &FONT_XS, say, RGB(110, 170, 255));
    }
    cv_blit(0, 142);
}
