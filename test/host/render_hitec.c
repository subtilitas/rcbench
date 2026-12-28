/**
 * @file
 * @brief The Hitec programmer's views for render_screen.c (render_hitec.h).
 *
 * The bench is hitec_prog_rig.h's: the panel's link module, the IOmcu's
 * HITEC page and the servo model, the control task's pass every 5ms and
 * the render loop's frame every 16ms feeding the overlay's model.  The
 * taps go through the router, as a finger's do.
 *
 * Hitec is a name or trademark of its owner; it is used here only to say
 * which servos these views show.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_hitec.h"

/* The rig's checks come with the suites' harness (greatest.h), whose
 * runner this file does not call. */
#pragma GCC diagnostic ignored "-Wunused-function"
#include "hitec_prog_rig.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hitec_card.h"
#include "hitec_move.h"
#include "hitec_panel_run.h"
#include "servo_limrun.h"
#include "servo_orig_keep.h"
#include "servo_screen.h"
#include "settings.h"
#include "supply_screen.h"
#include "servo_spots.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_textkey.h"
#include "ui_widgets.h"
#include "../../shared/ui/servo/servo_screen_test.h"

/**
 * @brief A tap at (@p x, @p y), panel pixels.
 * @param x the x
 * @param y the y
 */
static void htap_at(int x, int y)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)x,
                                   .y = (int16_t)y, .strength = 40 } };

    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
    ui_router_tick(0.02f);
}

/**
 * @brief A tap on an overlay control, body pixels.
 * @param r the control; one of no size names none and ends the render
 */
static void htap(gfx_rect_t r);

/** @brief A tap on the home tag: the session's way back, LEAVE asked
 *         while the port is in programming. */
static void hhome(void)
{
    const gfx_rect_t r = ui_home_tag_rect(ui_router_title(SCREEN_SERVO_HITEC));
    htap_at(r.x + r.w / 2, r.y + r.h / 2);
}

static void htap(gfx_rect_t r)
{
    if (r.w <= 0 || r.h <= 0) {
        fprintf(stderr, "render_hitec: a tap names no control\n");
        exit(1);
    }
    htap_at(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
}

/**
 * @brief The 300ms flash of a hold that fired run out, in frames of 20ms
 *        with the bench still, so a view shows the page after it.
 */
static void hflash_out(void)
{
    for (int i = 0; i < 24; ++i) {
        ui_router_tick(0.02f);
    }
}

/**
 * @brief The hold page's button held 2.1s, the bench running meanwhile,
 *        and its flash.
 */
static void hhold(void)
{
    const gfx_rect_t r = hitec_panel_apply_rect();
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1,
                                   .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y
                                                  + r.h / 2),
                                   .strength = 40 } };

    ui_router_event(&e);
    for (int i = 0; i < 105; ++i) {
        ui_router_tick(0.02f);
        prun(20u);
    }
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
    hflash_out();
}

/**
 * @brief CONNECT: where it switches a supply on a 2s hold, held 2.1s with
 *        the bench still, and its flash; for a servo the operator powers a
 *        tap.
 */
static void hconnect_hold(void)
{
    const gfx_rect_t r = hitec_panel_value_rect(HITEC_PANEL_SERVO, 0, 0);
    prog_session_t ps;

    hitec_panel_session(&ps);
    if (ps.supply == (uint8_t)PROG_SES_AS_IS) {
        htap(r);
        return;
    }
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1,
                                   .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y
                                                  + r.h / 2),
                                   .strength = 40 } };

    ui_router_event(&e);
    for (int i = 0; i < 105; ++i) {
        ui_router_tick(0.02f);
    }
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
    hflash_out();
}

/**
 * @brief The control at @p r held down for @p ticks of 20ms with the bench
 *        still, the finger left on it: a press or a hold part-way.
 * @param r     the control, body pixels
 * @param ticks the ticks
 */
static void hpress(gfx_rect_t r, int ticks)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1,
                                   .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y
                                                  + r.h / 2),
                                   .strength = 40 } };

    ui_router_event(&e);
    for (int i = 0; i < ticks; ++i) {
        ui_router_tick(0.02f);
    }
}

/**
 * @brief Run the bench until the model is in @p s, or end the render.
 * @param s the state
 */
static void hwait(hitec_prog_state_t s)
{
    for (unsigned i = 0; i < 60000u && pstate() != s; ++i) {
        pms();
    }
    if (pstate() != s) {
        fprintf(stderr, "render_hitec: state %d not reached, at %d\n",
                (int)s, (int)pstate());
        exit(1);
    }
    ui_router_tick(0.02f);
}

/**
 * @brief The SERIES row's list, and its entry @p i taken; -1 leaves it
 *        open.
 * @param i the entry
 */
static void hseries(int i)
{
    htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 1, 1));
    if (i >= 0) {
        htap(hitec_panel_choice_rect(i));
    }
}

/**
 * @brief CONNECT, and the bench run until the port is held and idle.
 */
static void hconnect(void)
{
    hconnect_hold();
    for (unsigned i = 0; i < 60000u
                         && (pstate() == HITEC_PROG_OPENING
                             || pstate() == HITEC_PROG_ENTERING
                             || pstate() == HITEC_PROG_READING);
         ++i) {
        pms();
    }
    hwait(HITEC_PROG_HELD);
    /* The set points the IOmcu's SUPPLY page took from the session, as
     * supply_link_adopted() hands them to the screen. */
    if (g_hw.v.online) {
        supply_screen_adopt((float)g_hw.v.set_mv / 1000.0f,
                            (float)g_hw.v.set_ma / 1000.0f);
    }
}

/**
 * @brief The tab @p page tapped, and the value of its row labelled
 *        @p label; ends the render where no row has it.
 * @param page  the tab
 * @param label the row's label
 * @return the row's value, body pixels
 */
static gfx_rect_t hrow_rect(int page, const char *label)
{
    htap(hitec_panel_tab_rect(page));
    for (int row = 0; row < 6; ++row) {
        const char *l = hitec_panel_label(page, row, 0);

        if (l != NULL && strcmp(l, label) == 0) {
            return hitec_panel_value_rect(page, row, 0);
        }
    }
    fprintf(stderr, "render_hitec: no row %s\n", label);
    exit(1);
}

/**
 * @brief The row of @p page whose label is @p label, tapped.
 * @param page  the tab
 * @param label the row's label
 */
static void hrow(int page, const char *label)
{
    htap(hrow_rect(page, label));
}

/**
 * @brief The list's entry @p label tapped.
 * @param label the entry
 */
static void hpick(const char *label)
{
    for (int i = 0; hitec_panel_choice_label(i) != NULL; ++i) {
        if (strcmp(hitec_panel_choice_label(i), label) == 0) {
            htap(hitec_panel_choice_rect(i));
            return;
        }
    }
    fprintf(stderr, "render_hitec: no entry %s\n", label);
    exit(1);
}

/**
 * @brief WRITE n VALUES pressed for @p ticks of 20ms, the bench running
 *        @p run steps a tick; let go and its flash run out when @p up.
 * @param ticks the ticks
 * @param run   the bench's steps a tick
 * @param up    whether the finger lifts
 */
static void hwrite_press(int ticks, unsigned run, bool up)
{
    const gfx_rect_t r = hitec_panel_value_rect(HITEC_PANEL_SERVO, 3, 1);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1,
                                   .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y
                                                  + r.h / 2),
                                   .strength = 40 } };

    ui_router_event(&e);
    for (int i = 0; i < ticks; ++i) {
        ui_router_tick(0.02f);
        prun(run);
    }
    if (up) {
        e.type = TOUCH_EVENT_UP;
        ui_router_event(&e);
        hflash_out();
    }
}

/** @brief Two records of a servo like the one read: its own run's, with a
 *         file, and one of another day without. */
static void hrecords(void)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    static const int8_t k_side[2] = { -1, -1 };
    hitec_run_servo_t h;
    servo_orig_list_t l;
    memset(&l, 0, sizeof(l));
    if (!hitec_panel_run_servo(&h)) {
        fprintf(stderr, "render_hitec: no servo read\n");
    }
    for (unsigned k = 0u; k < 2u; ++k) {
        servo_orig_read_t r;
        memset(&r, 0, sizeof(r));
        r.who.family = (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
        r.who.cw = h.cw;
        r.who.mid = h.mid;
        snprintf(r.who.model, sizeof(r.who.model), "%s", "D485HW");
        r.now[0] = (uint16_t)(h.value[0] + (k == 0u ? 300u : 700u));
        r.now[1] = (uint16_t)(h.value[1] + (k == 0u ? 260u : 610u));
        const uint16_t want[SERVO_ORIG_FIELDS] = {
            (uint16_t)(h.value[0] + (k == 0u ? 90u : 0u)), h.value[1], 0u, 0u,
        };
        servo_orig_write(&l, &r, want, k == 0u ? 1796990000u : 1797120000u);
        servo_orig_file(&l, k == 0u ? "" : "HITEC001");
        servo_orig_landed(&l, want);
        servo_orig_end(&l, false, true, k_side);
    }
    (void)servo_orig_put(&l, mem[0]);
    servo_orig_keep_start(mem, NULL, 0u);
    servo_screen_service();
}

/** @brief WRITE n VALUES held 2.1s, the bench running, and its flash. */
static void hwrite(void)
{
    hwrite_press(105, 20u, true);
}

/**
 * @brief The edit of each write view: D series SOFT START 60% and SPEED
 *        50%, classic SPEED 50%.
 */
static void hedits(void)
{
    hitec_prog_t *p = hitec_panel_model();

    if (hitec_prog_series(p) == (uint8_t)HITEC_CLASSIC) {
        (void)hitec_prog_edit(p, HITEC_P_C_SPEED, 50);
    } else {
        (void)hitec_prog_edit(p, HITEC_P_D_SOFT_START, 60);
        (void)hitec_prog_edit(p, HITEC_P_D_SPEED, 50);
    }
}

/**
 * @brief The views of the write side, from a servo read.
 * @param v the view's name past "servo-hitec"
 * @return false for a view of another kind
 */
static bool write_view(const char *v)
{
    if (strcmp(v, "-list") == 0 || strcmp(v, "-edit") == 0) {
        hrow(HITEC_PANEL_MOTION, TR(HP_SOFTSTART));
        if (strcmp(v, "-edit") == 0) {
            hpick("60%");
        }
        return true;
    }
    if (strcmp(v, "-keypad") == 0 || strcmp(v, "-soft") == 0) {
        hrow(HITEC_PANEL_MOTION, TR(HP_SPEED));
        if (strcmp(v, "-soft") == 0) {
            /* 20% typed: CHECK THIS CHANGE. */
            htap(ui_keypad_key_rect(hitec_panel_keypad(), UI_KEY_2));
            htap(ui_keypad_key_rect(hitec_panel_keypad(), UI_KEY_0));
            htap(ui_keypad_key_rect(hitec_panel_keypad(), UI_KEY_OK));
        }
        return true;
    }
    if (strcmp(v, "-write") == 0 || strcmp(v, "-classic-write") == 0
        || strcmp(v, "-writing") == 0 || strcmp(v, "-written") == 0
        || strcmp(v, "-verify") == 0) {
        hedits();
        htap(hitec_panel_tab_rect(HITEC_PANEL_SERVO));
        if (strcmp(v, "-write") == 0 || strcmp(v, "-classic-write") == 0) {
            /* WRITE n VALUES under the finger for 1s: half its hold. */
            hwrite_press(50, 0u, false);
            return true;
        }
        if (strcmp(v, "-writing") == 0) {
            hwrite_press(105, 1u, true);
            hwait(HITEC_PROG_WRITING);
            prun(40u);
            ui_router_tick(0.02f);
            return true;
        }
        hwrite();
        hwait(HITEC_PROG_HELD);
        return true;
    }
    if (strcmp(v, "-leave-edits") == 0) {
        /* LEAVE with the two edits unwritten: the page lists them. */
        hedits();
        hhome();
        return true;
    }
    if (strcmp(v, "-restore") == 0) {
        hedits();
        htap(hitec_panel_tab_rect(HITEC_PANEL_SERVO));
        hwrite();
        hwait(HITEC_PROG_HELD);
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 1, 0));
        hwait(HITEC_PROG_HELD);
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 3, 0));
        return true;
    }
    if (strcmp(v, "-classic-reread") == 0) {
        /* The station's case: the second read of cell 0x17 answers 0x04
         * where the first read 0x05. */
        hedits();
        htap(hitec_panel_tab_rect(HITEC_PANEL_SERVO));
        g_drv.eeprom[0x17] = (uint8_t)(g_drv.eeprom[0x17] - 1u);
        hwrite();
        hwait(HITEC_PROG_HELD);
        return true;
    }
    if (strcmp(v, "-classic-repair") == 0) {
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 2, 1));
        hpick(TR(HP_MORE_REPAIR));
        return true;
    }
    return false;
}

/**
 * @brief The card's answer: 4 frames, then drawn.
 */
static void hsettle(void)
{
    prun(64u);
    ui_router_tick(0.02f);
}

/**
 * @brief A D485HW file under @p name, the extension included, with SOFT
 *        START 60% and SPEED 50%.
 * @param name the file's name
 */
static void hfile(const char *name)
{
    hitec_image_t img;

    d485(&img);
    (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_SOFT_START, 60);
    (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_SPEED, 50);
    files_put_image(name, &img);
}

/**
 * @brief FILES tapped, and the card's list.
 */
static void hfiles(void)
{
    htap(hitec_panel_tab_rect(HITEC_PANEL_SERVO));
    htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 2, 0));
    hsettle();
}

/**
 * @brief The file @p name of the open list tapped, and the card's answer.
 * @param name the file's base name
 */
static void hload(const char *name)
{
    hfiles();
    for (int i = 0; hitec_panel_choice_label(i) != NULL; ++i) {
        const char *l = hitec_panel_choice_label(i);

        if (strncmp(l, name, strlen(name)) == 0 && l[strlen(name)] == ' ') {
            htap(hitec_panel_choice_rect(i));
            hsettle();
            return;
        }
    }
    fprintf(stderr, "render_hitec: no file %s\n", name);
    exit(1);
}

/**
 * @brief The keyboard's keys for @p s, after CLR, then OK.
 * @param s the name: A to Z, 0 to 9, "-", "_" and "."
 */
static void htype(const char *s)
{
    static const char chars[] = "1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM_.";
    const ui_textkey_t *k = hitec_panel_textkey();

    htap(ui_textkey_key_rect(k, UI_TK_CLR));
    for (; *s != '\0'; ++s) {
        htap(ui_textkey_key_rect(k, (int)(strchr(chars, *s) - chars)));
    }
    htap(ui_textkey_key_rect(k, UI_TK_OK));
}

/**
 * @brief The edits of the write views and the SERVO tab.
 */
static void hwrite_ready(void)
{
    hedits();
    htap(hitec_panel_tab_rect(HITEC_PANEL_SERVO));
}

/**
 * @brief The views of the servo files, from a servo read, a card in.
 * @param v the view's name past "servo-hitec"
 * @return false for a view of another kind
 */
static bool files_view(const char *v)
{
    hitec_image_t img;

    /* Seven states for the videos only, one run with a card in: -pad
     * SPEED's keypad after the first edit, -typed5 with 5 on it, -typed
     * with 50, -edited with both edits on MOTION,
     * -towrite with them on SERVO, -holding 1s into the hold of WRITE 2
     * VALUES, -writing-card the write under way after the backup file,
     * and -left after LEAVE's hold. */
    if (strcmp(v, "-typed") == 0 || strcmp(v, "-typed5") == 0
        || strcmp(v, "-pad") == 0) {
        (void)hitec_prog_edit(hitec_panel_model(), HITEC_P_D_SOFT_START, 60);
        hrow(HITEC_PANEL_MOTION, TR(HP_SPEED));
        if (strcmp(v, "-pad") != 0) {
            htap(ui_keypad_key_rect(hitec_panel_keypad(), UI_KEY_5));
        }
        if (strcmp(v, "-typed") == 0) {
            htap(ui_keypad_key_rect(hitec_panel_keypad(), UI_KEY_0));
        }
        return true;
    }
    if (strcmp(v, "-edited") == 0) {
        hedits();
        htap(hitec_panel_tab_rect(HITEC_PANEL_MOTION));
        return true;
    }
    if (strcmp(v, "-towrite") == 0 || strcmp(v, "-holding") == 0) {
        hwrite_ready();
        if (strcmp(v, "-holding") == 0) {
            hwrite_press(50, 0u, false);
        }
        return true;
    }
    if (strcmp(v, "-writing-card") == 0) {
        hwrite_ready();
        hwrite_press(105, 1u, true);
        hwait(HITEC_PROG_WRITING);
        prun(40u);
        ui_router_tick(0.02f);
        return true;
    }
    if (strcmp(v, "-left") == 0) {
        hwrite_ready();
        hwrite();
        hwait(HITEC_PROG_HELD);
        hhome();
        hhold();
        hwait(HITEC_PROG_PWM);
        ui_router_tick(0.02f);
        return true;
    }
    if (strcmp(v, "-files") == 0 || strcmp(v, "-files-next") == 0) {
        static const char *const k_names[] = {
            "ELEV.TXT", "HITEC001.TXT", "HITEC002.TXT", "RUDDER.TXT",
            "WING-L.TXT", "WING-R.TXT",
        };

        for (size_t i = 0; i < sizeof(k_names) / sizeof(k_names[0]); ++i) {
            hfile(k_names[i]);
        }
        hs5645(&img);
        files_put_image("THROTTLE.TXT", &img);
        hfiles();
        if (strcmp(v, "-files-next") == 0) {
            hpick(TR(KP_FILES_NEXT));
            hsettle();
        }
        return true;
    }
    if (strcmp(v, "-files-none") == 0) {
        hfiles();
        return true;
    }
    if (strcmp(v, "-name") == 0 || strcmp(v, "-name-exists") == 0) {
        hfile("WING.TXT");
        hfiles();
        hpick(TR(KP_FILE_SAVE));
        if (strcmp(v, "-name-exists") == 0) {
            htype("WING");
            hsettle();
        }
        return true;
    }
    if (strcmp(v, "-file-loaded") == 0) {
        d485(&img);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_SOFT_START, 60);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_SPEED, 50);
        (void)hitec_image_put_reg(&img, 0x64, 7u);
        files_put_image("WING-L.TXT", &img);
        hload("WING-L");
        return true;
    }
    if (strcmp(v, "-file-check") == 0 || strcmp(v, "-file-model") == 0) {
        d485(&img);
        if (strcmp(v, "-file-model") == 0) {
            (void)hitec_image_put_reg(&img, HITEC_D_REG_MODEL, 34999u);
            (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_SPEED, 50);
        } else {
            (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_LEFT_END,
                                  3300);
        }
        files_put_image("WING-L.TXT", &img);
        hload("WING-L");
        return true;
    }
    if (strcmp(v, "-file-warnings") == 0
        || strcmp(v, "-file-warnings-next") == 0) {
        /* Another model past all 7 rules, from a servo with a dead band
         * of 3 and overload protection at 30% (render_hitec_view()). */
        hitec_image_t sv;

        d485(&sv);
        (void)hitec_param_set(&sv, HITEC_LAYOUT_D, HITEC_P_D_DEAD_BAND, 3);
        (void)hitec_param_set(&sv, HITEC_LAYOUT_D, HITEC_P_D_OVERLOAD, 30);
        img = sv;
        (void)hitec_image_put_reg(&img, HITEC_D_REG_MODEL, 34999u);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_SPEED, 10);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_DEAD_BAND, 1);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_OVERLOAD, 0);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_LEFT_END, 3000);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_RIGHT_END,
                              13300);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_NEUTRAL, 7000);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_DIRECTION,
                              HITEC_CCW);
        (void)hitec_param_set(&img, HITEC_LAYOUT_D, HITEC_P_D_FAILSAFE,
                              2000);
        files_put_image("WING-L.TXT", &img);
        hload("WING-L");
        if (strcmp(v, "-file-warnings-next") == 0) {
            hhold();
        }
        return true;
    }
    if (strcmp(v, "-file-series") == 0) {
        hs5645(&img);
        files_put_image("THROTTLE.TXT", &img);
        hload("THROTTLE");
        return true;
    }
    if (strcmp(v, "-file-damaged") == 0) {
        char text[HITEC_CARD_FILE_MAX];
        size_t len;

        d485(&img);
        len = hitec_card_file_text(&img, false, text, sizeof(text));
        text[50] = text[50] == '0' ? '1' : '0';
        files_put("WING-L.TXT", text, len);
        hload("WING-L");
        return true;
    }
    if (strcmp(v, "-backup-saving") == 0) {
        hwrite_ready();
        g_files_slow = true;
        hwrite();
        hwait(HITEC_PROG_BACKUP);
        return true;
    }
    if (strcmp(v, "-backup-file") == 0 || strcmp(v, "-restore-backup") == 0
        || strcmp(v, "-restore-page") == 0
        || strcmp(v, "-restore-unit") == 0) {
        /* -restore-page on the classic HS-5645MG, its serial read; the
         * D485HW of -restore-unit has none, and its page asks for the unit. */
        hwrite_ready();
        hwrite();
        hwait(HITEC_PROG_HELD);
        if (strcmp(v, "-backup-file") != 0) {
            htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 3, 0));
        }
        if (strcmp(v, "-restore-page") == 0
            || strcmp(v, "-restore-unit") == 0) {
            hpick(TR(KP_FROM_SESSION));
        }
        return true;
    }
    if (strcmp(v, "-records") == 0 || strcmp(v, "-record") == 0) {
        /* A D485HW a run left narrower, without a label: RESTORE's list,
         * and the page of the record picked. */
        hrecords();
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 3, 0));
        char t[64];
        snprintf(t, sizeof(t), TR(SOR_LIST), servo_orig_keep_count(false));
        hpick(t);
        if (strcmp(v, "-record") == 0) {
            htap(hitec_panel_choice_rect(0));
        }
        return true;
    }
    if (strcmp(v, "-other-servo") == 0) {
        /* The backup file HITEC001 saved by a write, then another D485HW
         * on the port, dead band 4, and READ ALL. */
        hwrite_ready();
        hwrite();
        hwait(HITEC_PROG_HELD);
        servo_d485();
        g_drv.dreg[0x4Eu] = 4u;
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 1, 0));
        for (unsigned i = 0; i < 60000u && pstate() == HITEC_PROG_READING;
             ++i) {
            pms();
        }
        hwait(HITEC_PROG_HELD);
        return true;
    }
    if (strcmp(v, "-nofile") == 0) {
        g_card = false;
        prun(20u);
        hwrite_ready();
        hwrite();
        hwait(HITEC_PROG_HELD);
        return true;
    }
    if (strcmp(v, "-classic-file-backup") == 0) {
        /* FACTORY DEFAULT changes cell 0x1D; the backup file HITEC001 of
         * the servo as found brings it back. */
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 2, 1));
        hpick(TR(HP_MORE_FACTORY));
        hhold();
        hwait(HITEC_PROG_HELD);
        hload("HITEC001");
        return true;
    }
    if (strcmp(v, "-classic-more-factory") == 0
        || strcmp(v, "-classic-factory") == 0
        || strcmp(v, "-classic-factory-done") == 0
        || strcmp(v, "-classic-factory-cell") == 0) {
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 2, 1));
        if (strcmp(v, "-classic-more-factory") != 0) {
            hpick(TR(HP_MORE_FACTORY));
        }
        if (strcmp(v, "-classic-factory-done") == 0) {
            hhold();
            hwait(HITEC_PROG_HELD);
        }
        return true;
    }
    return false;
}

/**
 * @brief The views of MOVE SERVO on TRAVEL, from a servo read whose horn
 *        follows its target: the page, the loop on with LEFT END stepped
 *        once, LEFT END beyond the reach, a horn held at 6000 after the
 *        end, the refusal with no PD mini, and FIND STOP on the left to a
 *        block at 4840 searching and found.
 * @param v the view's name past "servo-hitec"
 * @return false for a view of another kind
 */
static bool move_view(const char *v)
{
    hitec_prog_t *p = hitec_panel_model();

    if (strncmp(v, "-move", 5) != 0) {
        return false;
    }
    htap(hitec_panel_tab_rect(HITEC_PANEL_TRAVEL));
    htap(hitec_panel_value_rect(HITEC_PANEL_TRAVEL, 4, 0));
    if (strcmp(v, "-move") == 0 || strcmp(v, "-move-nopd") == 0) {
        return true;
    }
    hhold();
    for (unsigned i = 0; i < 20000u
                         && hitec_prog_move_phase(p) != HITEC_MOVE_RUN;
         ++i) {
        pms();
    }
    if (strcmp(v, "-move-blocked") == 0) {
        g_drv.d_block_lo = 6000u;
    }
    /* Three states for the videos only: -move-off, -move-found then a
     * tap on ON and the loop's end, and the write of the end point. */
    const bool m_write = strcmp(v, "-move-towrite") == 0
                         || strcmp(v, "-move-written") == 0;
    const bool m_off = strcmp(v, "-move-off") == 0 || m_write;
    if (strcmp(v, "-move-find") == 0 || strcmp(v, "-move-found") == 0
        || m_off) {
        g_drv.d_block_lo = 4840u;
        htap(hitec_panel_find_rect(false));
        for (unsigned i = 0; i < 60000u && strcmp(v, "-move-find") != 0
                             && hitec_prog_message(p)->id
                                    != HITEC_PROG_MSG_FIND_FOUND_L;
             ++i) {
            pms();
        }
        prun(strcmp(v, "-move-find") == 0 ? 6000u : 3000u);
        ui_router_tick(0.02f);
        if (m_off) {
            htap(hitec_panel_value_rect(HITEC_PANEL_TRAVEL, 4, 0));
            for (unsigned i = 0; i < 60000u
                                 && hitec_prog_move_phase(p)
                                        != HITEC_MOVE_OFF;
                 ++i) {
                pms();
            }
            hwait(HITEC_PROG_HELD);
            ui_router_tick(0.02f);
        }
        if (m_write) {
            /* -move-towrite the end point found on SERVO with a card in,
             * -move-written after the hold on WRITE 1 VALUE. */
            g_card = true;
            prun(20u);
            htap(hitec_panel_tab_rect(HITEC_PANEL_SERVO));
            if (strcmp(v, "-move-written") == 0) {
                hwrite();
                hwait(HITEC_PROG_HELD);
            }
        }
        return true;
    }
    htap(hitec_panel_step_rect(HITEC_PANEL_TRAVEL, 1, false));
    if (strcmp(v, "-move-reach") == 0) {
        (void)hitec_prog_move_edit(p, HITEC_P_D_LEFT_END, 2000);
    }
    if (strcmp(v, "-move-blocked") == 0) {
        for (unsigned i = 0; i < 60000u
                             && hitec_prog_move_phase(p) != HITEC_MOVE_OFF;
             ++i) {
            pms();
        }
        hwait(HITEC_PROG_HELD);
        return true;
    }
    prun(8000u);
    ui_router_tick(0.02f);
    return true;
}

/**
 * @brief Whether @p v is one of the views of the classic HS-5645MG.
 * @param v the view's name past "servo-hitec"
 * @return true for one
 */
static bool classic_view(const char *v)
{
    return strncmp(v, "-classic", 8) == 0 || strcmp(v, "-nopd") == 0
           || strcmp(v, "-restore-page") == 0;
}

/**
 * @brief @p n readings of the PD mini as the rig's supply has it, handed to
 *        SERVO's meter the way panel_frame.c hands it each reading: the
 *        set point at the output and the servo's current while it is on,
 *        0V while it is off.
 * @param n the readings
 */
static void hpd_readings(int n)
{
    if (!g_hw.has_supply || g_fixed) {
        return;
    }
    const bool on = g_hw.v.online && g_hw.v.on;
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online = g_hw.v.online;
    st.ok = (uint8_t)(SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT);
    st.output = on;
    st.mode = on ? SUPPLY_MODE_CV : SUPPLY_MODE_OFF;
    st.set_v = (float)g_hw.v.set_mv / 1000.0f;
    st.set_i = (float)g_hw.v.set_ma / 1000.0f;
    st.v = on ? st.set_v : 0.0f;
    st.i = on ? (float)g_out_ma / 1000.0f : 0.0f;
    st.p = st.v * st.i;
    for (int i = 0; i < n; ++i) {
        servo_screen_supply(&st);
    }
    supply_screen_push(&st);        /* the band's chip reads SUPPLY's */
}

/**
 * @brief The steps of HITEC's view @p view, as render_hitec_view() names it.
 * @param view the view's name
 */
static void hitec_view_steps(const char *view)
{
    /* A view with -hand is its view on a build without a PD mini, the
     * servo powered by hand: no output is live once CONNECT has run, so
     * the guide offers the session's pages. */
    static const char k_hand[] = "-hand";
    static char vb[64];
    const size_t n = strlen(view);
    const bool hand = n >= sizeof(k_hand) - 1u
        && strcmp(view + n - (sizeof(k_hand) - 1u), k_hand) == 0;
    snprintf(vb, sizeof(vb), "%.*s",
             (int)(hand ? n - (sizeof(k_hand) - 1u) : n), view);
    /* A view with -rbmod is its view on the rbmod carrier: the ports' own
     * fixed 5V in the PD mini's place, on or off, with no reading at the
     * HITEC page.  The videos draw from these. */
    static const char k_rbmod[] = "-rbmod";
    const size_t m = strlen(vb);
    const bool carrier = m >= sizeof(k_rbmod) - 1u
        && strcmp(vb + m - (sizeof(k_rbmod) - 1u), k_rbmod) == 0;
    if (carrier) {
        vb[m - (sizeof(k_rbmod) - 1u)] = '\0';
    }
    const char *v = vb + strlen("servo-hitec");
    const bool c_view = classic_view(v);

    /* The PD mini answers with its output off; CONNECT switches it on. */
    rig_at(hand || strcmp(v, "-nopd") == 0 || strcmp(v, "-move-nopd") == 0
               ? SUPPLY_NONE : SUPPLY_READY, true);
    g_fixed = carrier;
    /* J1-1 is GPIO 0 on the carrier. */
    g_pin_gp0 = carrier;
    settings_set(SET_SERVO_TARGET, 1.0f);       /* port 1, as the drive */
    g_hw.pin[CH] = carrier ? 0u : PIN;
    /* MOVE SERVO on the carrier, which hitec_prog_move_gate() refuses: the
     * fixed 5V drawn with the reading the gate asks for, as INA3221 0x40
     * CH3 would give it.  No firmware does this; STATUS.md's open items
     * list it. */
    g_fixed_reads = carrier && strncmp(v, "-move", 5) == 0;
    if (c_view) {
        servo_hs5645();
    } else {
        servo_d485();
    }
    if (strncmp(v, "-move", 5) == 0) {
        /* The horn where its target puts it: at the neutral. */
        g_drv.d_follow = true;
        g_drv.dreg[HITEC_D_REG_TARGET] = HITEC_LIVE_D_T_MID;
        sim_d_follow();
    }
    if (strncmp(v, "-file-warnings", 14) == 0) {
        hitec_image_t sv;

        d485(&sv);
        (void)hitec_param_set(&sv, HITEC_LAYOUT_D, HITEC_P_D_DEAD_BAND, 3);
        (void)hitec_param_set(&sv, HITEC_LAYOUT_D, HITEC_P_D_OVERLOAD, 30);
        for (unsigned i = 0; i < 128u; ++i) {
            g_drv.dreg[2u * i] = hitec_image_reg(&sv, (uint8_t)(2u * i));
        }
    }
    /* HITEC's screen, which opens the session. */
    ui_router_goto(SCREEN_SERVO_HITEC);
    /* The PD mini's readings before CONNECT: 10s of them, 50ms apart. */
    hpd_readings(200);
    /* The tester on PROG PORT 1 at GP13 (GPIO 0 on the carrier), as the
     * control task reports it. */
    servo_screen_set_drive(1u, carrier ? 0u : PIN, true);
    prun(50u);
    ui_router_tick(0.02f);
    if (!hitec_panel_is_open()) {
        fprintf(stderr, "render_hitec: the overlay did not open\n");
        exit(1);
    }
    if (v[0] == '\0') {
        return;
    }
    if (strcmp(v, "-series") == 0) {
        hseries(-1);
        return;
    }
    if (strcmp(v, "-portlist") == 0) {
        /* The READY card's PORT (its first row) before CONNECT: the list
         * of the programming ports, for the videos only. */
        htap_at(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y(0));
        return;
    }
    if (strcmp(v, "-card-series") == 0) {
        /* The READY card's SERIES (its second row): D SERIES and CLASSIC
         * over the left column. */
        htap_at(SV_RDY_X, UI_BAND_H + SV_RDY_ROW_Y(1));
        return;
    }
    if (strcmp(v, "-more") == 0) {
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 2, 1));
        return;
    }
    if (strcmp(v, "-rx") == 0) {
        /* MORE's third entry in PWM: Hitec D receive's list. */
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 2, 1));
        htap(hitec_panel_choice_rect(2));
        return;
    }
    if (strcmp(v, "-other") == 0 || strcmp(v, "-release") == 0
        || strcmp(v, "-released") == 0) {
        /* The bench console's session on port 1, as the panel sees it. */
        (void)open_as(CH, HITEC_D, HITEC_DRIVE_OPEN_DRAIN);
        hwait(HITEC_PROG_OTHER);
        if (strcmp(v, "-other") == 0) {
            return;
        }
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 0, 0));
        if (strcmp(v, "-release") == 0) {
            return;
        }
        hhold();
        hwait(HITEC_PROG_PWM);
        return;
    }
    if (c_view) {
        hseries(1);
    }
    if (strcmp(v, "-classic-factory-cell") == 0
        || strcmp(v, "-classic-file-backup") == 0) {
        /* The factory block equal to the settings but for cell 0x1D. */
        for (unsigned c = 0; c < 0x24u; ++c) {
            g_drv.eeprom[0x30u + c] = g_drv.eeprom[c];
        }
        g_drv.eeprom[0x30u + 0x1Du] ^= 0x01u;
    }
    if (strcmp(v, "-classic-sum") == 0 || strcmp(v, "-classic-repair") == 0) {
        /* A balance one off: the sum is wrong. */
        g_drv.eeprom[HITEC_C_SUM_LAST] ^= 0x01u;
    }
    if (strcmp(v, "-verify") == 0 || strcmp(v, "-restore") == 0) {
        /* A servo that takes no write. */
        g_drv.d_drop = true;
    }
    if (strcmp(v, "-nopd") == 0) {
        hconnect_hold();
        prun(50u);
        return;
    }
    if (strcmp(v, "-reading") == 0) {
        hconnect_hold();
        hwait(HITEC_PROG_READING);
        prun(160u);
        ui_router_tick(0.02f);
        return;
    }
    if (strcmp(v, "-connect-hold") == 0) {
        /* CONNECT under the finger for 1s: half its hold. */
        hpress(hitec_panel_value_rect(HITEC_PANEL_SERVO, 0, 0), 50);
        return;
    }
    if (strncmp(v, "-restore-", 9) == 0) {
        /* The operator's set points before the session. */
        settings_set(SET_SUPPLY_V_MAX, 8.4f);
        supply_screen_limits_changed();
        supply_screen_put(strcmp(v, "-restore-hv") == 0 ? 7.4f : 5.5f, 2.0f);
    }
    hconnect();
    if (strcmp(v, "-read") == 0 || strcmp(v, "-classic") == 0
        || strcmp(v, "-classic-sum") == 0) {
        return;
    }
    if (write_view(v) || move_view(v)) {
        return;
    }
    /* The files' views: a card in. */
    g_card = true;
    prun(20u);
    if (files_view(v)) {
        return;
    }
    if (strcmp(v, "-stopped") == 0) {
        press_stop();
        prun(200u);
        hwait(HITEC_PROG_HELD);
        g_hw.v.on = false;          /* a STOP switches the PD mini off */
        return;
    }
    if (strcmp(v, "-leave") == 0 || strcmp(v, "-classic-leave") == 0
        || strcmp(v, "-leave-hold") == 0) {
        hhome();
        if (strcmp(v, "-leave-hold") == 0) {
            /* The page's hold button under the finger for 1s. */
            hpress(hitec_panel_apply_rect(), 50);
        }
        return;
    }
    if (strcmp(v, "-row-down") == 0) {
        /* MOTION's SPEED under the finger: the pressed value. */
        hpress(hrow_rect(HITEC_PANEL_MOTION, TR(HP_SPEED)), 5);
        return;
    }
    if (strcmp(v, "-overload") == 0) {
        /* OVERLOAD's list: 0% to 50% in steps of 10%, 6 entries. */
        hrow(HITEC_PANEL_PROTECT, TR(HP_OVERLOAD));
        return;
    }
    if (strcmp(v, "-leaving") == 0) {
        /* LEAVE held with the bench still, and 20ms of it: the port on its
         * way back to PWM, the button WAIT. */
        htap(hitec_panel_value_rect(HITEC_PANEL_SERVO, 0, 0));
        const gfx_rect_t r = hitec_panel_apply_rect();
        touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                            .point = { .id = 1,
                                       .x = (int16_t)(r.x + r.w / 2),
                                       .y = (int16_t)(UI_BAND_H + r.y
                                                      + r.h / 2),
                                       .strength = 40 } };
        ui_router_event(&e);
        for (int i = 0; i < 105; ++i) {
            ui_router_tick(0.02f);
        }
        e.type = TOUCH_EVENT_UP;
        ui_router_event(&e);
        hflash_out();
        prun(20u);
        ui_router_tick(0.02f);
        if (pstate() != HITEC_PROG_LEAVING) {
            fprintf(stderr, "render_hitec: not leaving\n");
            exit(1);
        }
        return;
    }
    if (strcmp(v, "-restore-ask") == 0 || strcmp(v, "-restore-hv") == 0) {
        /* The output on at the session's 5.0V 1.0A, the operator's set
         * points 5.5V 2.0A (7.4V for the HV warning) from before CONNECT;
         * LEAVE, and SERVO asks. */
        supply_screen_set_output(true);
        hhome();
        hhold();
        hwait(HITEC_PROG_PWM);
        ui_router_tick(0.02f);
        if (!servo_screen_asks_restore()) {
            fprintf(stderr, "render_hitec: no restore question\n");
            exit(1);
        }
        if (strcmp(v, "-restore-hv") == 0) {
            htap_at(UI_MARGIN + 140,
                    UI_ALERT_Y - 4 - 56 + 28);
        }
        return;
    }
    if (strcmp(v, "-motion") == 0) {
        htap(hitec_panel_tab_rect(HITEC_PANEL_MOTION));
    } else if (strcmp(v, "-travel") == 0
               || strcmp(v, "-classic-travel") == 0) {
        htap(hitec_panel_tab_rect(HITEC_PANEL_TRAVEL));
    } else if (strcmp(v, "-protect") == 0
               || strcmp(v, "-classic-protect") == 0) {
        htap(hitec_panel_tab_rect(HITEC_PANEL_PROTECT));
    } else if (strcmp(v, "-info") == 0 || strcmp(v, "-classic-info") == 0) {
        htap(hitec_panel_tab_rect(HITEC_PANEL_INFO));
    } else {
        fprintf(stderr, "render_hitec: no view %s\n", view);
        exit(1);
    }
}

void render_hitec_view(const char *view)
{
    hitec_view_steps(view);
    /* The PD mini's output and readings as the rig's supply has them,
     * handed over the way panel_frame.c hands each reading. */
    supply_screen_set_output(!g_fixed && g_hw.has_supply && g_hw.v.online
                             && g_hw.v.on);
    hpd_readings(100);
}

void render_hitec_feed(bool held)
{
    rig_at(SUPPLY_ON, true);
    if (held) {
        (void)open_as(CH, HITEC_D, HITEC_DRIVE_OPEN_DRAIN);
        hwait(HITEC_PROG_OTHER);
    }
}
