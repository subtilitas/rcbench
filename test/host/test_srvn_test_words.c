/**
 * @file test_srvn_test_words.c
 * @brief The state line of SERVO NODE > TEST's card over a whole run, read
 *        back from the pixels (srvn_test_tab_rig.h): the step's voltage, the
 *        phase and the port that moves.
 *
 * The failures this is about: a line that names another phase, voltage or
 * port than the one that is driven, and one left standing after an end.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_test_tab_rig.h"

/** @brief The line's box on the card (srvn_test_draw.c), its face's and the
 *         narrower one's. */
#define LINE_X (SN_X0 + 14)
#define LINE_Y (SN_BODY_Y + 22)
#define LINE_W (SN_T_W - 28)
#define LINE_H 18

static gfx_color_t s_want[W * H];

/** @brief Whether the card's state line reads @p text in @p ink. */
static bool line_reads(const char *text, gfx_color_t ink)
{
    gfx_canvas_t want;
    gfx_canvas_init(&want, s_want, W, H, W);
    gfx_fill_rect(&want, LINE_X, LINE_Y, LINE_W, LINE_H, UI_PANEL);
    const gfx_font_t *f = gfx_text_width(&gfx_font_10x20, text, 1) <= LINE_W
                              ? &gfx_font_10x20 : UI_FONT_LABEL;
    sn_text(&want, gfx_rect_make(LINE_X, LINE_Y, LINE_W, LINE_H), text, f, ink,
            GFX_ALIGN_LEFT);
    gfx_clear(&cv, UI_BG);
    sn_draw_test(&cv);
    for (int y = LINE_Y; y < LINE_Y + LINE_H; ++y) {
        if (memcmp(&fb[y * W + LINE_X], &s_want[y * W + LINE_X],
                   LINE_W * sizeof(fb[0])) != 0) {
            return false;
        }
    }
    return true;
}

/** @brief The tab's run. */
static const snt_t *the_run(void)
{
    uint16_t chans = 0u, sag = 0u;
    uint8_t move = 0u, list = 0u;
    bool hv = false;
    int of = 0;
    return sn_test_state(&chans, &move, &sag, &hv, &list, &of);
}

/** @brief The phases of a run and their words. */
static const struct {
    uint8_t     st;     /**< snt_state_t */
    int8_t      bo;     /**< of the brown-out walk, -1 either */
    int8_t      all;    /**< every port at once, -1 either */
    const char *word;   /**< on the line */
} k_words[] = {
    { SNT_SET, -1, -1, "SET" },
    { SNT_SETTLE, -1, -1, "SETTLE" },
    { SNT_IDLE_PH, -1, -1, "IDLE" },
    { SNT_OUT, 1, -1, "BROWN-OUT" },
    { SNT_OUT, 0, 1, "MOVE ALL" },
    { SNT_OUT, 0, 0, "MOVE ONE" },
    { SNT_HOLD, -1, 1, "HOLD ALL" },
    { SNT_HOLD, 0, 0, "HOLD ONE" },
    { SNT_BACK, 1, -1, "BROWN-OUT BACK" },
    { SNT_BACK, 0, 1, "BACK ALL" },
    { SNT_BACK, 0, 0, "BACK ONE" },
};
#define WORDS ((int)(sizeof(k_words) / sizeof(k_words[0])))

/** @brief The row of k_words the run is in; -1 none. */
static int word_of(const snt_t *t)
{
    for (int i = 0; i < WORDS; ++i) {
        if (k_words[i].st == t->st
            && (k_words[i].bo < 0 || (k_words[i].bo != 0) == t->bo)
            && (k_words[i].all < 0 || (k_words[i].all != 0) == t->group_all)) {
            return i;
        }
    }
    return -1;
}

/** @brief 50ms of the panel and the node's model, which has taken what was
 *         asked in it at its end. */
static void step(void)
{
    g.now += 50u;
    sim_state();
    sim_window();
    tab_view();
    ui_router_tick(DT);
    srvn_req_t r;
    while (srvn_screen_take(&r)) {
        io_ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
    }
    uint16_t cmd[RCNODE_SRV_CH];
    if (srvn_screen_take_cmd(cmd)) {
        io_cmd(&g, cmd);
    }
}

/* A run of one voltage, ONE BY ONE + ALL, then the brown-out walk: in every
 * phase the line has the voltage the node is asked for, the phase, and the
 * port while one moves alone. */
TEST_CASE(the_line_names_the_phase_the_voltage_and_the_port)
{
    open_tab();
    settings_set(SET_SERVO_STEP_48, 1.0f);
    settings_set(SET_SERVO_STEP_60, 0.0f);
    settings_set(SET_SERVO_BROWNOUT, 1.0f);
    settings_set(SET_SERVO_SETTLE_MS, 200.0f);
    CHECK(line_reads("SERVOS ON S1-S9", UI_TEXT));
    CHECK(!line_reads("SERVOS ON S1-S8", UI_TEXT));     /* it tells them */
    CHECK(!line_reads("SERVOS ON S1-S9", UI_WARN));
    hold_part(SRVN_P_T_RUN, 0, 0u);
    const snt_t *t = the_run();
    CHECK(snt_running(t));
    CHECK(line_reads("SOURCES TO BENCH, SET POINT TO THE FIRST STEP", UI_TEXT));
    bool seen[WORDS] = { false };
    int shown = -1;
    unsigned who = 0u;
    for (int i = 0; i < 6000 && snt_running(t); ++i) {
        step();
        const int w = word_of(t);
        if (t->st == (uint8_t)SNT_ARM) {
            /* A paired node takes the ARM without a card: the hold there
             * is asked for while its card is open, and only then. */
            const uint8_t arm = sn.view.f.arm;
            sn.view.f.arm = RCNODE_SRV_SAFE;
            CHECK(line_reads("ARMING THE SERVO NODE", UI_TEXT));
            sn.view.f.arm = RCNODE_SRV_ARM_ASK;
            CHECK(line_reads("CONFIRM ON THE NODE: HOLD 2s ON ITS SCREEN",
                             UI_WARN));
            sn.view.f.arm = arm;
        } else if (t->st == (uint8_t)SNT_POWER) {
            CHECK(line_reads("RAIL AND PORTS ON", UI_TEXT));
        }
        if (w < 0 || (w == shown && t->who == who)) {
            continue;
        }
        shown = w;
        who = t->who;
        seen[w] = true;
        const unsigned mv = g.v.pw.set_mv;
        char want[64];
        int n = snprintf(want, sizeof(want), "%u.%02uV %s", mv / 1000u,
                         mv % 1000u / 10u, k_words[w].word);
        if (k_words[w].all == 0) {
            (void)snprintf(want + n, sizeof(want) - (size_t)n, " S%u",
                           who + 1u);
        }
        if (!line_reads(want, UI_TEXT)) {
            T_FAIL("the line is not \"%s\"", want);
        }
    }
    CHECK_EQ(t->end, SNT_END_DONE);
    for (int i = 0; i < WORDS; ++i) {
        if (!seen[i]) {
            T_FAIL("%s never shown", k_words[i].word);
        }
    }
    CHECK(line_reads(t->run_fail ? "RUN FAIL" : "RUN PASS",
                     t->run_fail ? UI_DANGER : UI_OK));
}

/* STOP TEST in a phase: the line names the end at once and no phase. */
TEST_CASE(an_end_takes_the_phase_off_the_line)
{
    open_tab();
    hold_part(SRVN_P_T_RUN, 0, 0u);
    const snt_t *t = the_run();
    for (int i = 0; i < 400 && t->st != (uint8_t)SNT_HOLD; ++i) {
        step();
    }
    CHECK_EQ(t->st, SNT_HOLD);
    CHECK((g.v.f.flags & RCNODE_SF_RAIL) != 0u);
    tap_part(SRVN_P_T_RUN, 0);
    CHECK(!snt_running(t));
    CHECK(line_reads(snt_end_text((snt_end_t)t->end), UI_WARN));
    step();
    CHECK_EQ(g.v.f.flags & RCNODE_SF_RAIL, 0u);
    CHECK_EQ(g.v.f.port_on, 0u);
}

int main(void)
{
    RUN(the_line_names_the_phase_the_voltage_and_the_port);
    RUN(an_end_takes_the_phase_off_the_line);
    return test_summary("srvn_test_words");
}
