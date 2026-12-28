/**
 * @file
 * @brief The READY card's first line (servo_ready_line.c) on every SERVO
 *        function with a START: it says READY only where a press on START
 *        begins the hold, and else how many reasons there are and which
 *        one a tap mends.
 *
 * Cases:
 * - start_takes_a_press_if_and_only_if_no_row_is_red
 * - the_line_names_the_first_row_a_tap_mends
 * - targets_inside_the_tolerance_are_named_by_their_control
 * - a_run_and_an_armed_bench_say_so
 * - one_reason_is_one_red_row_on_live
 * - a_meter_being_set_is_red_and_no_tap_mends_it
 * - a_silent_meter_leaves_no_green_rail
 * - every_line_fits_the_card_in_each_language
 * - the_line_is_drawn_with_its_cross
 * - the_first_row_a_tap_mends_is_named_past_one_that_none_does
 * - a_line_that_says_running_repaints_over_the_same_rows
 * - what_is_on_reads_on_in_every_state
 * - an_armed_bench_and_its_pulse_say_so_beside_a_reason
 * - every_reason_fits_behind_the_word_that_it_is_on
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_kst_rig.h"

#include "link_pages_rx.h"
#include "ready_sign_at.h"
#include "rx_pass_map.h"
#include "servo_run_int.h"

/** @brief What stands against a START, or nothing. */
typedef enum {
    AGAINST_NONE = 0,
    AGAINST_NO_METER,   /**< no INA3221 fitted                       */
    AGAINST_SILENT,     /**< the INA3221 answers no more             */
    AGAINST_NO_PINS,    /**< OUTPUTS with no SERVO PWM output        */
    AGAINST_FED,        /**< the receiver feeds the output           */
    AGAINST_NO_SUPPLY,  /**< no PD mini answers                      */
    AGAINST_HV,         /**< the PD mini off with 7.4V set           */
    AGAINST_GOALS,      /**< targets inside the tolerance            */
    AGAINST_LINK,       /**< no link                                 */
    AGAINST_COUNT,
} against_t;

/** @brief The functions with a START of their own. */
static const servo_fn_t k_fn[] = {
    SERVO_FN_LIVE, SERVO_FN_SWEEP,  SERVO_FN_RUDDER,
    SERVO_FN_TEST, SERVO_FN_LIMRUN, SERVO_FN_RAUTO,
};
#define N_FN ((int)(sizeof(k_fn) / sizeof(k_fn[0])))

/** @brief The receiver's report: output 3 fed, or none.  @param fed which */
static void feed(bool fed)
{
    rx_pass_feed_t f;
    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.enabled = fed;
    f.state = fed ? (uint8_t)LINK_RXP_LIVE : (uint8_t)LINK_RXP_OFF;
    f.fed = fed ? 0x0004u : 0u;
    rxp_ui_feed(&f);
}

/** @brief The INA3221 gone silent, as the panel says it. */
static void silent(void)
{
    servo_screen_source_why(SERVO_SOURCE_WHY_SILENT);
    servo_screen_source(SERVO_SOURCE_PDMINI, 3u);
}

/**
 * @brief The bench on @p fn, SAFE or ARMED, on programming port 1 with
 *        everything a start needs, then @p w against it.
 * @param fn the function
 * @param w the reason
 * @param armed the bench
 */
static void bench(servo_fn_t fn, against_t w, bool armed)
{
    feed(false);
    servo_screen_source_why(SERVO_SOURCE_WHY_NONE);
    ra_setup(true, true);
    ra.armed = armed;
    servo_screen_set_armed(armed);
    go(fn);
    ra_ms(100u);
    switch (w) {
    case AGAINST_NO_METER:
        settings_set(SET_INA_FIT(0), 0.0f);
        break;
    case AGAINST_SILENT:
        silent();
        break;
    case AGAINST_NO_PINS:
        settings_set(SET_SERVO_TARGET, 0.0f);
        servo_screen_set_drive(0u, 0u, false);
        servo_screen_set_pins(0u, true);
        break;
    case AGAINST_FED:
        feed(true);
        break;
    case AGAINST_NO_SUPPLY:
    case AGAINST_HV: {
        supply_state_t st;
        memset(&st, 0, sizeof(st));
        st.online = w == AGAINST_HV;
        st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
        st.set_v = w == AGAINST_HV ? 7.4f : 5.0f;
        st.taken_ms = g_rig.ms;
        st.stamped = true;
        if (w == AGAINST_HV) {
            settings_set(SET_SUPPLY_V_START, 7.4f);
        }
        supply_screen_push(&st);
        servo_screen_supply(&st);
        break;
    }
    case AGAINST_GOALS:
        settings_set(SET_RUDDER_DEFL_LO, 0.5f);
        settings_set(SET_RUDDER_DEFL_HI, 0.5f);
        settings_set(SET_RUDDER_TOL, 1.0f);
        break;
    case AGAINST_LINK:
        servo_screen_set_link(false);
        break;
    default:
        break;
    }
    ui_router_set_alert(NULL);
}

/** @brief The first line's text now.  @return it, until the next call */
static const char *line_now(void)
{
    static char b[64];
    ready_head_t h;
    ready_head_now(&h);
    return ready_head_text(&h, b, sizeof(b));
}

/** @brief Whether START held for 2.2s begins its steps, the run or, on a
 *         function with ARM, arms; what began is ended.  @return true then */
static bool press_begins(void)
{
    ready_head_t h;
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_DOWN, 1);
    ra_ms(2200u);
    ready_head_now(&h);
    const bool began = h.say == (uint8_t)READY_SAY_RUNNING
                       || (drive_shown() && h.say == (uint8_t)READY_SAY_ARMED);
    ev(SV_HOLD_X, SV_HOLD_Y, TOUCH_EVENT_UP, 1);
    if (began) {
        screen_tap(SV_HOLD_X, SV_HOLD_Y);       /* STOP, or DISARM */
        ra_ms(200u);
    }
    return began;
}

/* Every function with every reason, SAFE and ARMED, in each language: the
 * press is the judge.  Each function has a bench it starts on and one it
 * does not, so neither side is empty. */
TEST_CASE(start_takes_a_press_if_and_only_if_no_row_is_red)
{
    for (int f = 0; f < N_FN; ++f) {
        unsigned began = 0u, refused = 0u;
        for (int w = 0; w < (int)AGAINST_COUNT; ++w) {
            for (int armed = 0; armed < 2; ++armed) {
                bench(k_fn[f], (against_t)w, armed != 0);
                ready_judge();
                if (drive_shown() && armed != 0) {
                    CHECK_STR_EQ(line_now(), "ARMED");
                    continue;           /* DISARM */
                }
                ready_head_t h;
                ready_head_now(&h);
                const unsigned reds = ready_reds();
                const bool begins = press_begins();
                if (begins != (h.say != (uint8_t)READY_SAY_MISSING)
                    || (begins && reds != 0u)) {
                    T_FAIL("fn %d, reason %d, armed %d: %s, %u red, \"%s\"",
                           (int)k_fn[f], w, armed,
                           begins ? "begins" : "refused", reds, line_now());
                }
                began += begins ? 1u : 0u;
                refused += begins ? 0u : 1u;
            }
        }
        CHECK(began > 0u);
        CHECK(refused > 0u);
    }
    feed(false);
}

TEST_CASE(the_line_names_the_first_row_a_tap_mends)
{
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, false);
    CHECK_STR_EQ(line_now(), "READY");
    bench(SERVO_FN_LIMRUN, AGAINST_NO_METER, false);
    CHECK_STR_EQ(line_now(), "1 MISSING: TAP METER");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(line_now(), "1 FEHLT: MESSGERÄT ANTIPPEN");
    ui_text_set_language(UI_LANG_EN);

    /* A second one no tap mends is counted, not named. */
    settings_set(SET_ENC_EN, 0.0f);
    bench(SERVO_FN_RAUTO, AGAINST_NO_METER, false);
    settings_set(SET_RUDDER_LEN_MM, 0.0f);
    const servo_test_enc_t none = { .valid = false, .taken_ms = g_rig.ms };
    servo_screen_encoder(&none);
    CHECK(ready_reds() == 2u);
    CHECK_STR_EQ(line_now(), "2 MISSING: TAP METER");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(line_now(), "2 FEHLEN: MESSGERÄT ANTIPPEN");
    ui_text_set_language(UI_LANG_EN);

    ready_head_t h = { .say = (uint8_t)READY_SAY_MISSING, .missing = 1u,
                       .tap = false, .name = "ARM" };
    char b[64];
    CHECK_STR_EQ(ready_head_text(&h, b, sizeof(b)), "1 MISSING: ARM");
    h.missing = 3u;
    CHECK_STR_EQ(ready_head_text(&h, b, sizeof(b)), "3 MISSING: ARM");
}

/* RUDDER AUTO's targets belong to no row: the line has the cross and names
 * TOLERANCE, whose box on the left card mends it. */
TEST_CASE(targets_inside_the_tolerance_are_named_by_their_control)
{
    bench(SERVO_FN_RAUTO, AGAINST_GOALS, false);
    CHECK_EQ(ready_reds(), 0u);
    CHECK(ready_start_why() == TR(RA_GOALS_TOL));
    CHECK(svs_gate_loose(SERVO_RUN_RAUTO) == TR(RA_GOALS_TOL));
    CHECK_STR_EQ(line_now(), "1 MISSING: TAP TOLERANCE");
    CHECK(!press_begins());
    settings_set(SET_INA_FIT(0), 0.0f);
    CHECK_STR_EQ(line_now(), "2 MISSING: TAP METER");
}

TEST_CASE(a_run_and_an_armed_bench_say_so)
{
    bench(SERVO_FN_RAUTO, AGAINST_NONE, true);
    CHECK_STR_EQ(line_now(), "ARMED");
    ra_hold_start();
    CHECK(servo_screen_rauto_running());
    CHECK_STR_EQ(line_now(), "RUNNING");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(line_now(), "LÄUFT");
    ui_text_set_language(UI_LANG_EN);
    screen_tap(SV_HOLD_X, SV_HOLD_Y);
    ra_ms(200u);
    bench(SERVO_FN_LIVE, AGAINST_NONE, true);
    CHECK_STR_EQ(line_now(), "ARMED");
}

/* The receiver feeds the output: ARM's row alone is red.  A port that
 * gives no pulse: PORT's, and ARM waits on it with its text for a tap. */
TEST_CASE(one_reason_is_one_red_row_on_live)
{
    bench(SERVO_FN_LIVE, AGAINST_FED, false);
    CHECK_EQ(ready_reds(), 1u);
    CHECK_STR_EQ(line_now(), "1 MISSING: ARM");
    feed(false);
}

/* The meter's channel being set ends by itself: it refuses the start, so
 * the row is red, and the line asks for no tap. */
TEST_CASE(a_meter_being_set_is_red_and_no_tap_mends_it)
{
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, false);
    settings_set(SET_INA_FIT(0), 0.0f);
    lim_meter_note();
    settings_set(SET_INA_FIT(0), 1.0f);
    servo_screen_source(SERVO_SOURCE_PDMINI, 3u);
    rdy_row_t r;
    CHECK(lim_ready_row(LRR_METER, &r));
    CHECK(r.why == TR(SV_LIM_INA_SETTLES));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK(!r.fix);
    CHECK_STR_EQ(line_now(), "1 MISSING: METER");
    CHECK(!press_begins());
}

/* A window left behind is no reading: RAIL loses its check with METER's,
 * and the START refuses for METER as before. */
TEST_CASE(a_silent_meter_leaves_no_green_rail)
{
    rdy_row_t r;
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, false);
    CHECK(lim_ready_row(LRR_RAIL, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_OK);
    CHECK(svs_rail_read());
    silent();
    CHECK(!svs_rail_read());
    CHECK(lim_ready_row(LRR_RAIL, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_WARN);      /* what feeds it may be live */
    CHECK_STR_EQ(r.value, "NO READING");
    svs_gate_row_t g;
    svs_gate_row(SERVO_RUN_LIMIT, LRR_RAIL, &g);
    CHECK(g.why == NULL);                   /* the gate looks at it as before */
    CHECK(lim_hold_blocked(NULL) == TR(SV_LIM_INA_OFFLINE));
}

/* A line at its widest, two digits' count apart: each label a card gives a
 * row and TOLERANCE, in the 338px right of the cross. */
TEST_CASE(every_line_fits_the_card_in_each_language)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int f = 0; f < N_FN; ++f) {
            bench(k_fn[f], AGAINST_NONE, false);
            for (int i = 0; i <= ready_count(); ++i) {
                rdy_row_t r;
                ready_head_t h = { .say = (uint8_t)READY_SAY_MISSING,
                                   .tap = true };
                snprintf(h.name, sizeof(h.name), "%s",
                         ready_row(i, &r) ? r.label : TR(RDY_TOLERANCE));
                for (h.missing = 1u; h.missing <= 9u; h.missing += 8u) {
                    char b[64];
                    CHECK(gfx_text_width(&gfx_font_10x20,
                                         ready_head_text(&h, b, sizeof(b)), 1)
                          <= SV_RC_W - 18);
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/** @brief The pixels of @p col in the rail line of the card. */
static int rail_ink(gfx_color_t col)
{
    const gfx_rect_t r = ready_rail_rect();
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += gfx_pixel_get(&cv, x, y) == col ? 1 : 0;
        }
    }
    return n;
}

/* The meter's volts and amperes in their colours, as in every reading. */
TEST_CASE(the_rail_line_has_the_quantities_colours)
{
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, false);
    scr->render(&cv, 0);
    CHECK(rail_ink(ui_theme_color(UI_C_VOLT)) > 60);
    CHECK(rail_ink(ui_theme_color(UI_C_CURR)) > 60);
}

/* ARMED stands red behind a bolt in the first line, and on its row. */
TEST_CASE(an_armed_bench_has_a_bolt_in_the_first_line)
{
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, true);
    scr->render(&cv, 0);
    CHECK(ready_sign_at(&cv, SV_RC_X + 5, READY_TITLE_Y + 10, RDY_LIVE));
    CHECK(ready_sign_at(&cv, SV_RC_X + 5, SV_RDY_ROW_Y(LRR_ARM), RDY_LIVE));
}

/* The line's cross at the signs' column, gone with the last reason; a
 * reason that comes or goes repaints the card. */
TEST_CASE(the_line_is_drawn_with_its_cross)
{
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, false);
    const uint32_t was = ready_sig();
    scr->render(&cv, 0);
    CHECK(!ready_sign_at(&cv, SV_RC_X + 5, READY_TITLE_Y + 10, RDY_BAD));
    CHECK(ready_sign_at(&cv, SV_RC_X + 5, SV_RDY_ROW_Y(LRR_METER), RDY_OK));
    CHECK(ready_sign_at(&cv, SV_RC_X + 5, SV_RDY_ROW_Y(LRR_ARM), RDY_SEQ));
    settings_set(SET_INA_FIT(0), 0.0f);
    CHECK(ready_sig() != was);
    scr->render(&cv, 0);
    CHECK(ready_sign_at(&cv, SV_RC_X + 5, READY_TITLE_Y + 10, RDY_BAD));
    CHECK(ready_sign_at(&cv, SV_RC_X + 5, SV_RDY_ROW_Y(LRR_METER), RDY_BAD));
}

/** @brief A row in state @p st.  @param label its label  @param st the state
 *  @param fix a tap mends it  @return it */
static rdy_row_t a_row(const char *label, rdy_state_t st, bool fix)
{
    rdy_row_t r;
    memset(&r, 0, sizeof(r));
    r.label = label;
    r.st = (uint8_t)st;
    r.fix = fix;
    return r;
}

/* The rows as they were read: two that no tap mends stand over one that a
 * tap does, and a row that is not red but takes a tap over all of them. */
TEST_CASE(the_first_row_a_tap_mends_is_named_past_one_that_none_does)
{
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, false);
    const rdy_row_t row[] = {
        a_row("PORT", RDY_OK, true),    a_row("METER", RDY_BAD, false),
        a_row("RAIL", RDY_BAD, false),  a_row("RANGE", RDY_BAD, true),
        a_row("SERVO", RDY_BAD, true),
    };
    ready_head_t h;
    char b[64];
    ready_head(row, 5, &h);
    CHECK_STR_EQ(ready_head_text(&h, b, sizeof(b)), "4 MISSING: TAP RANGE");
    ready_head(row, 3, &h);
    CHECK_STR_EQ(ready_head_text(&h, b, sizeof(b)), "2 MISSING: METER");
    ready_head(row, 1, &h);
    CHECK_STR_EQ(ready_head_text(&h, b, sizeof(b)), "READY");
}

/* The hold's steps begin and no row has changed yet: the line alone goes
 * from READY to RUNNING, and the card is drawn again for it. */
TEST_CASE(a_line_that_says_running_repaints_over_the_same_rows)
{
    rdy_row_t was[READY_ROWS_MAX], now[READY_ROWS_MAX];
    bench(SERVO_FN_LIMRUN, AGAINST_NONE, false);
    const int n = ready_rows(was);
    const uint32_t sig = ready_sig();
    CHECK_STR_EQ(line_now(), "READY");
    CHECK(svs_seq_begin());
    CHECK_STR_EQ(line_now(), "RUNNING");
    CHECK_EQ(ready_rows(now), n);
    for (int i = 0; i < n; ++i) {
        CHECK_EQ(now[i].st, was[i].st);
        CHECK_STR_EQ(now[i].value, was[i].value);
    }
    CHECK(ready_sig() != sig);
    svs_seq_end(SERVO_TEST_AB_OPERATOR);
}

/** @brief The supply row of the card shown.  @return it */
static rdy_row_t supply_now(void)
{
    rdy_row_t r;
    memset(&r, 0, sizeof(r));
    const int i = servo_screen_fn() == SERVO_FN_RAUTO  ? (int)RAR_SUPPLY
                  : servo_screen_fn() == SERVO_FN_TEST ? (int)TRR_PD
                  : servo_screen_fn() == SERVO_FN_LIMRUN
                      ? (int)LRR_SUPPLY : ready_count() - 2;
    CHECK(ready_row(i, &r));
    return r;
}

/* The PD mini on, at another voltage than a run's, on every function: met,
 * with PORT red, and with its caps short of the run's 5.0V.  ready_judge()
 * looks at each of the other benches too. */
TEST_CASE(what_is_on_reads_on_in_every_state)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        const char *on = lang == (int)UI_LANG_DE ? "EIN" : "ON";
        for (int f = 0; f < N_FN; ++f) {
            for (int w = 0; w < (int)AGAINST_COUNT; ++w) {
                bench(k_fn[f], (against_t)w, false);
                ui_text_set_language((ui_lang_t)lang);
                if (svs_pd_output_on()) {
                    const rdy_row_t r = supply_now();
                    CHECK_STR_EQ(r.label, "PD MINI");
                    CHECK(strncmp(r.value, on, strlen(on)) == 0);
                    CHECK_EQ(r.st, (uint8_t)RDY_LIVE);
                    CHECK(r.on);
                }
                ready_judge();
                ui_text_set_language(UI_LANG_EN);
            }
        }
    }
    /* PORT red: RUDDER AUTO on OUTPUTS. */
    bench(SERVO_FN_RAUTO, AGAINST_NO_PINS, false);
    rdy_row_t r;
    CHECK(rauto_ready_row(RAR_PORT, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK(strncmp(supply_now().value, "ON ", 3u) == 0);
    CHECK(!supply_now().fix);               /* a tap does what it did */
    CHECK(rauto_ready_row(RAR_RANGE, &r));
    CHECK_STR_EQ(r.value, "--");
}

/* ARMED with a report on its way: ARM is red and still says ARMED, and the
 * port's pulse, on now, stays a bolt whether PORT is met or red. */
TEST_CASE(an_armed_bench_and_its_pulse_say_so_beside_a_reason)
{
    static const struct {
        servo_fn_t fn;
        int arm, pwm;
    } k[] = {
        { SERVO_FN_LIMRUN, LRR_ARM, LRR_PWM },
        { SERVO_FN_RAUTO, RAR_ARM, RAR_PWM },
        { SERVO_FN_TEST, TRR_ARM, -1 },
    };
    rdy_row_t r;
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        bench(k[i].fn, AGAINST_NONE, true);
        servo_screen_test_logger_busy(true);
        CHECK(ready_row(k[i].arm, &r));
        CHECK_EQ(r.st, (uint8_t)RDY_BAD);
        CHECK(r.why == ui_servo_str(SERVO_STR_START_BUSY));
        CHECK_STR_EQ(r.value, "ARMED");
        servo_screen_test_logger_busy(false);
        CHECK(ready_row(k[i].arm, &r));
        CHECK_EQ(r.st, (uint8_t)RDY_LIVE);
        CHECK_STR_EQ(r.value, "ARMED");
        for (int fed = 0; fed < 2 && k[i].pwm >= 0; ++fed) {
            feed(fed != 0);                     /* PORT's reason */
            CHECK(ready_row(0, &r));
            CHECK_EQ(r.st == (uint8_t)RDY_BAD, fed != 0);
            CHECK(ready_row(k[i].pwm, &r));
            CHECK_EQ(r.st, (uint8_t)RDY_LIVE);
            CHECK_STR_EQ(r.value, "ON");
        }
        feed(false);
    }
}

/* A red row whose output is on: ON and the reason in 20 cells for every tag
 * the table has, or ON alone, never cut, and red throughout. */
TEST_CASE(every_reason_fits_behind_the_word_that_it_is_on)
{
    static const struct {
        ui_text_id_t tag;
        const char *en, *de;
    } k[] = {
        { TX_RDY_TAG_SUPPLY_CAPS, "ON: ABOVE LIMITS", "EIN: ÜBER GRENZE" },
        { TX_RDY_TAG_NEEDS_PD, "ON: NO PD MINI", "EIN: KEIN PD MINI" },
        { TX_RDY_TAG_PD_5V, "ON: 5.0V NOT ALLOWED", "EIN: 5.0V GESPERRT" },
        { TX_RDY_TAG_BELOW_4V8, "ON: BELOW 4.8V", "EIN: UNTER 4.8V" },
        { TX_RDY_TAG_PD_OFF, "ON", "EIN" },         /* no room behind it */
    };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            rdy_row_t r = a_row("PD MINI", RDY_BAD, false);
            snprintf(r.value, sizeof(r.value), "%s", ui_tr(k[i].tag));
            ready_say_on(&r, ui_on_off(1), "5.0V");
            CHECK_STR_EQ(r.value, lang == (int)UI_LANG_DE ? k[i].de
                                                          : k[i].en);
            CHECK_EQ(r.st, (uint8_t)RDY_BAD);
            CHECK(r.on);
        }
        size_t n = 0u;
        const rdy_tag_t *t = ready_tags(&n);
        for (size_t i = 0; i < n; ++i) {
            rdy_row_t r = a_row("PD MINI", RDY_BAD, false);
            snprintf(r.value, sizeof(r.value), "%s", ui_tr(t[i].tag));
            ready_say_on(&r, "ARMED", NULL);
            CHECK(gfx_text_cells(r.value) <= READY_VALUE_CELLS);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    rdy_row_t r = a_row("PD MINI", RDY_IDLE, false);
    ready_say_on(&r, "ON", "5.0V");
    CHECK_STR_EQ(r.value, "ON 5.0V");
    CHECK_EQ(r.st, (uint8_t)RDY_LIVE);
    ready_say_on(&r, "ON", NULL);
    CHECK_STR_EQ(r.value, "ON");
}

int main(void)
{
    RUN(start_takes_a_press_if_and_only_if_no_row_is_red);
    RUN(the_line_names_the_first_row_a_tap_mends);
    RUN(targets_inside_the_tolerance_are_named_by_their_control);
    RUN(a_run_and_an_armed_bench_say_so);
    RUN(one_reason_is_one_red_row_on_live);
    RUN(a_meter_being_set_is_red_and_no_tap_mends_it);
    RUN(a_silent_meter_leaves_no_green_rail);
    RUN(every_line_fits_the_card_in_each_language);
    RUN(the_rail_line_has_the_quantities_colours);
    RUN(an_armed_bench_has_a_bolt_in_the_first_line);
    RUN(the_line_is_drawn_with_its_cross);
    RUN(the_first_row_a_tap_mends_is_named_past_one_that_none_does);
    RUN(a_line_that_says_running_repaints_over_the_same_rows);
    RUN(what_is_on_reads_on_in_every_state);
    RUN(an_armed_bench_and_its_pulse_say_so_beside_a_reason);
    RUN(every_reason_fits_behind_the_word_that_it_is_on);
    return test_summary("servo_ready_line");
}
