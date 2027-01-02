/**
 * @file
 * @brief The READY rows' tags with a servo node port or the receiver as
 *        the reason: every line that can refuse a function of SERVO there
 *        shows a tag that fits the row's 20 cells, in English and German,
 *        and the row keeps the whole line for the alert band.
 *
 * The lines are taken from the text table by the prefixes of the modules
 * that build them (PNP_WHY_ prog_node.c, PREF_NO servo_node_target.c, SND_
 * servo_node_drive.c, SNR_ servo_node_runs.c, SNT_WHY_ srvn_test_report.c,
 * RXP_SERVO_ rx_pass_map.c), so a line added there without a tag fails.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "servo_node_runs_rig.h"

#include "ready_judge.h"
#include "../../shared/ui/frame/ui_text_test.h"

/** @brief Whether @p t fits a row's state. */
static bool fits(const char *t)
{
    return gfx_text_cells(t) <= READY_VALUE_CELLS;
}

/** @brief Format @p fmt filled in: @p who, 65535. */
static void fill(const char *fmt, const char *who, char *b, size_t n)
{
    size_t at = 0u;
    for (; *fmt != '\0' && at + 12u < n; ++fmt) {
        if (*fmt != '%') {
            b[at++] = *fmt;
            continue;
        }
        ++fmt;
        at += (size_t)snprintf(b + at, n - at, "%s",
                               *fmt == '%' ? "%"
                               : *fmt == 's' ? who : "65535");
    }
    b[at] = '\0';
}

/** @brief Whether text @p name is a line that refuses on a READY row. */
static bool refuses(const char *name)
{
    static const char *const k_of[] = { "PNP_WHY_", "PREF_NO_", "PREF_NOT_",
                                        "SND_", "SNR_",
                                        "SNT_WHY_", "RXP_SERVO_" };
    /* A label, SWEEP's and the sync measure's refusals on their own keys,
     * the run's alert, the control task's short form, the port's names and
     * the rows' tags. */
    static const char *const k_not[] = {
        "SND_RAIL", "SND_SWEEP_FAST", "SND_SYNC_BOARDS", "SNR_ALERT",
        "RXP_SERVO_FED_CTRL",
    };
    for (size_t i = 0; i < sizeof(k_not) / sizeof(k_not[0]); ++i) {
        if (strcmp(name, k_not[i]) == 0) {
            return false;
        }
    }
    for (size_t i = 0; i < sizeof(k_of) / sizeof(k_of[0]); ++i) {
        if (strncmp(name, k_of[i], strlen(k_of[i])) == 0) {
            return strncmp(name, "SND_ROW_", 8u) != 0;
        }
    }
    return false;
}

/* Every line of these modules, filled in and copied to a buffer of its
 * own: its tag fits, is the table's, and is not the line cut. */
TEST_CASE(every_node_and_receiver_line_has_a_tag_that_fits)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        int seen = 0;
        size_t n = 0u;
        const rdy_tag_t *k = ready_tags(&n);
        for (int id = 0; id < (int)TX_COUNT; ++id) {
            const char *name = ui_text_name((ui_text_id_t)id);
            if (!refuses(name)) {
                continue;
            }
            char line[160], tag[64], want[64] = "";
            /* A pass-through's output, else the node port. */
            const char *who = id == (int)TX_RXP_SERVO_FED ? "OUT03"
                              : lang == (int)UI_LANG_DE   ? "MODUL S9"
                                                          : "NODE S9";
            fill(ui_tr((ui_text_id_t)id), who, line, sizeof(line));
            for (size_t i = 0; i < n; ++i) {
                if (k[i].src == (uint8_t)RDY_TXT_LINE && k[i].full == id) {
                    fill(ui_tr(k[i].tag), who, want, sizeof(want));
                }
            }
            (void)ready_tag(line, tag, sizeof(tag));
            if (want[0] == '\0' || strcmp(tag, want) != 0 || !fits(tag)) {
                T_FAIL("%s: \"%s\" shows \"%s\"", name, line, tag);
            }
            ++seen;
        }
        CHECK_EQ(seen, 40);
        /* Another line, and one that only starts like it: themselves. */
        char tag[64];
        CHECK_STR_EQ(ready_tag("NODE S3: ANOTHER", tag, sizeof(tag)),
                     "NODE S3: ANOTHER");
        CHECK_STR_EQ(ready_tag("", tag, sizeof(tag)), "");
        CHECK_STR_EQ(ready_tag("NODE S3", tag, sizeof(tag)), "NODE S3");
    }
    ui_text_set_language(UI_LANG_EN);
}

/** @brief Every row of the card shown fits; a red one with a line longer
 *         than a row keeps that line in `why`.  @param reds counts them */
static void rows_fit(const char *state, unsigned *reds)
{
    for (int i = 0; i < ready_count(); ++i) {
        rdy_row_t r;
        CHECK(ready_row(i, &r));
        if (!fits(r.value)) {
            T_FAIL("%s, fn %d, row %d %s: \"%s\"", state,
                   (int)servo_screen_fn(), i, r.label, r.value);
        }
        if (r.st == (uint8_t)RDY_BAD) {
            CHECK(r.why != NULL && r.why[0] != '\0');
            *reds += !fits(r.why) ? 1u : 0u;
        }
    }
}

/** @brief The states of the node and its programmer that refuse. */
enum { ST_NO_NODE, ST_BOARD_3, ST_STALE, ST_UNREAD, ST_NO_PIN, ST_THROTTLE,
       ST_PASS, ST_RAIL_OFF, ST_PORT_OFF, ST_RAIL_8V, ST_SLEW, ST_NO_SET,
       ST_COUNT };

/** @brief The rig's ready node, then state @p st. */
static void node_in(servo_fn_t fn, int st)
{
    screen_on(fn, 5000u);
    kst_in_pwm();
    uint16_t *slot = &snap.out[2u * LINK_OS_STRIDE];
    switch (st) {
    case ST_NO_NODE:  v.fresh = false; break;
    case ST_BOARD_3:  v.f.board = 3u; break;
    case ST_STALE:    v.win_age_ms = SRV_WIN_STALE_MS; break;
    case ST_UNREAD:   snap.complete = false; break;
    case ST_NO_PIN:
        slot[LINK_OS_DRIVER] = LINK_DRIVER_NONE;
        snap.prog[LINK_PG_REG(RIG_PORT, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
        break;
    case ST_THROTTLE:
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
        break;
    case ST_PASS:     v.w.win.src = 0u; break;
    case ST_RAIL_OFF: v.f.flags = (uint16_t)(v.f.flags & ~RCNODE_SF_RAIL);
                      break;
    case ST_PORT_OFF: v.f.port_on = 0u; break;
    case ST_RAIL_8V:  v.f.rail_mv = 8000u; break;
    case ST_SLEW:     snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_SLEW] = 25u;
                      break;
    default:          v.pw_fresh = false; v.pw.set_mv = 0u; break;
    }
    push();
    servo_node_drive_set_snap(&snap, now);
}

/* Every function on a node port in every state that refuses there, and
 * with every reason of the node's programmer half, in both languages. */
TEST_CASE(every_row_on_a_node_port_fits)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (int fn = SERVO_FN_LIVE; fn < SERVO_FN_COUNT; ++fn) {
            unsigned reds = 0u;
            for (int st = 0; st < ST_COUNT; ++st) {
                char at[16];
                snprintf(at, sizeof(at), "state %d", st);
                node_in((servo_fn_t)fn, st);
                ui_text_set_language((ui_lang_t)lang);
                rows_fit(at, &reds);
                ui_text_set_language(UI_LANG_EN);
            }
            screen_on((servo_fn_t)fn, 5000u);
            kst_in_pwm();
            ui_text_set_language((ui_lang_t)lang);
            for (uint8_t why = 0u; why < (uint8_t)RIO_PROG_WHY_COUNT; ++why) {
                char at[16];
                snprintf(at, sizeof(at), "reason %u", (unsigned)why);
                prog_node_set(why, false);
                rows_fit(at, &reds);
            }
            prog_node_set(0u, false);
            v.pw.bec = K_BIT;           /* and a BEC on the port */
            push();
            rows_fit("bec", &reds);
            ui_text_set_language(UI_LANG_EN);
            if (ready_count() > 0) {
                CHECK(reds >= 3u);
            }
        }
    }
}

/** @brief The red rows of the card shown.  @return how many */
static unsigned reds_now(void)
{
    unsigned n = 0u;
    for (int i = 0; i < ready_count(); ++i) {
        rdy_row_t r;
        n += ready_row(i, &r) && r.st == (uint8_t)RDY_BAD ? 1u : 0u;
    }
    return n;
}

/** @brief NODE RAIL while the node reports its rail on: ON, behind a bolt or
 *         a cross, and never else. */
static void rail_judge(void)
{
    const bool on = v.fresh && (v.f.flags & RCNODE_SF_RAIL) != 0u;
    for (int i = 0; i < ready_count(); ++i) {
        rdy_row_t r;
        if (!ready_row(i, &r) || strcmp(r.label, TR(SND_RAIL)) != 0) {
            continue;
        }
        const char *word = ui_on_off(1);
        const bool says = strncmp(r.value, word, strlen(word)) == 0;
        if (says != on || (on && r.st != (uint8_t)RDY_LIVE
                           && r.st != (uint8_t)RDY_BAD)) {
            T_FAIL("fn %d: a rail %s reads \"%s\", state %u",
                   (int)servo_screen_fn(), ui_on_off(on), r.value,
                   (unsigned)r.st);
        }
    }
}

/* One cause, one red row, in both languages: PORT for a node that is not
 * there, takes no commands or streams nothing on LIVE, SWEEP and RUDDER,
 * NODE RAIL for its rail or its switch; what follows from PORT's has a
 * dash, ARM's too.  A rail that is on reads ON beside any of them. */
TEST_CASE(one_cause_is_one_red_row_on_a_node_port)
{
    static const servo_fn_t k_fn[] = { SERVO_FN_LIVE, SERVO_FN_SWEEP,
                                       SERVO_FN_RUDDER, SERVO_FN_LIMRUN,
                                       SERVO_FN_RAUTO };
    static const int k_st[] = { ST_NO_NODE, ST_BOARD_3, ST_STALE, ST_UNREAD,
                                ST_NO_PIN, ST_THROTTLE, ST_PASS, ST_RAIL_OFF,
                                ST_PORT_OFF };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (size_t f = 0; f < sizeof(k_fn) / sizeof(k_fn[0]); ++f) {
            screen_on(k_fn[f], 5000u);
            kst_in_pwm();
            const unsigned own = reds_now();    /* the rig's, of no node */
            for (size_t i = 0; i < sizeof(k_st) / sizeof(k_st[0]); ++i) {
                node_in(k_fn[f], k_st[i]);
                ui_text_set_language((ui_lang_t)lang);
                /* A throttle's channel is no matter of a run's own port. */
                const bool red = k_st[i] != ST_THROTTLE
                                 || (k_fn[f] != SERVO_FN_LIMRUN
                                     && k_fn[f] != SERVO_FN_RAUTO);
                if (reds_now() != own + (red ? 1u : 0u)) {
                    T_FAIL("fn %d, state %d: %u red, %u without it",
                           (int)k_fn[f], k_st[i], reds_now(), own);
                }
                ready_judge();
                rail_judge();
                rdy_row_t r;
                if (k_st[i] == ST_STALE && k_fn[f] == SERVO_FN_LIMRUN) {
                    /* The node's meter: the panel's SENSORS mend nothing. */
                    CHECK(ready_row(LRR_METER, &r));
                    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
                    CHECK(!r.fix);
                }
                if (k_st[i] == ST_STALE && k_fn[f] == SERVO_FN_RAUTO) {
                    CHECK(ready_row(RAR_METER, &r));
                    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
                    CHECK(!r.fix);
                }
                ui_text_set_language(UI_LANG_EN);
            }
        }
    }
}

/* LIMIT RUN with the node ARMED: PROGRAMMER's tag, the line in the band. */
TEST_CASE(the_programmer_row_shows_node_not_safe)
{
    static const char *const k_tag[UI_LANG_COUNT] = { "NODE NOT SAFE",
                                                      "MODULSIGNAL EIN" };
    screen_on(SERVO_FN_LIMRUN, 5000u);
    kst_in_pwm();
    prog_node_set((uint8_t)RIO_PROG_NODE_ARMED, false);
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        rdy_row_t r;
        ui_text_set_language((ui_lang_t)lang);
        CHECK(lim_ready_row(LRR_PROG, &r));
        CHECK_EQ(r.st, (uint8_t)RDY_BAD);
        CHECK_STR_EQ(r.value, k_tag[lang]);
        CHECK(r.why == prog_node_why());
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The tag of each reason in its own words, from the line as the bench
 * shows it.  Text behind the end of a line, or no number in a number's
 * place, makes it another line, which shows itself. */
TEST_CASE(each_reason_shows_its_own_tag)
{
    static const struct {
        ui_lang_t   lang;
        const char *line, *tag;
    } k[] = {
        { UI_LANG_EN, "NODE S1: STOP LATCHED", "NODE S1: STOP LATCHED" },
        { UI_LANG_DE, "MODUL S1: STOP GESETZT", "MODUL S1: STOP GESETZT" },
        { UI_LANG_EN, "NODE S1: THE BENCH IS ARMED, DISARM FIRST",
          "BENCH ARMED: DISARM" },
        { UI_LANG_DE, "MODUL S1: SERVO ODER MOTOR IST EIN, ERST AUSSCHALTEN",
          "SERVO/MOTOR IST EIN" },
        { UI_LANG_EN, "NODE NOT SAFE",
          "NODE NOT SAFE" },
        { UI_LANG_DE, "MODULSIGNAL EIN",
          "MODULSIGNAL EIN" },
        { UI_LANG_EN, "NODE S1: A BEC FEEDS THIS PORT", "NODE S1: A BEC FEEDS THIS PORT" },
        { UI_LANG_DE, "MODUL S1: EIN BEC SPEIST DIESEN PORT",
          "MODUL S1: EIN BEC SPEIST DIESEN PORT" },
        { UI_LANG_EN, "NODE S9: NODE RAIL OFF, SERVO NODE'S POWER TAB "
          "SWITCHES IT ON", "NODE RAIL OFF" },
        { UI_LANG_DE, "MODUL S9: MODULSCHIENE AUS, TAB VERSORGUNG VON "
          "SERVO MODUL SCHALTET SIE EIN", "MODULSCHIENE AUS" },
        { UI_LANG_EN, "NODE S9: PORT OFF, SERVO NODE'S POWER TAB SWITCHES "
          "IT ON", "NODE PORT OFF" },
        { UI_LANG_DE, "MODUL S9: PORT AUS, TAB VERSORGUNG VON SERVO MODUL "
          "SCHALTET IHN EIN", "MODULPORT AUS" },
        { UI_LANG_EN, "NODE S9: SET THE NODE RAIL TO 5.00V ON SERVO NODE'S "
          "POWER TAB", "NEEDS 5.00V" },
        { UI_LANG_DE, "MODUL S9: MODULSCHIENE AUF 5.00V STELLEN, TAB "
          "VERSORGUNG VON SERVO MODUL", "BRAUCHT 5.00V" },
        { UI_LANG_EN, "NODE S2: ONLY ON A SERVO NODE(9x), THIS NODE "
          "IS BOARD 3", "NODE S2: ONLY ON A SERVO NODE(9x), THIS NODE IS BOARD 3" },
        { UI_LANG_DE, "MODUL S2: NUR AM SERVO MODUL(9x), DIESES MODUL HAT "
          "PLATINE 3", "MODUL S2: NUR AM SERVO MODUL(9x), DIESES MODUL HAT PLATINE 3" },
    };
    char tag[128], more[160];
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        ui_text_set_language(k[i].lang);
        CHECK_STR_EQ(ready_tag(k[i].line, tag, sizeof(tag)), k[i].tag);
        snprintf(more, sizeof(more), "%s AND MORE", k[i].line);
        CHECK_STR_EQ(ready_tag(more, tag, sizeof(tag)), more);
    }
    ui_text_set_language(UI_LANG_EN);
    static const char k_none[] = "NODE S2: ONLY ON A SERVO NODE(9x), "
                                 "THIS NODE IS BOARD ";
    CHECK_STR_EQ(ready_tag(k_none, tag, sizeof(tag)), k_none);
}

/* The supply row on a node port is the node's rail by its own name, with
 * the live dot only while the node reports the rail on: during a run too,
 * whose rows refuse nothing. */
TEST_CASE(the_node_rail_row_is_live_only_with_the_rail_on)
{
    static const struct { servo_fn_t fn; int row; } k[] = {
        { SERVO_FN_LIMRUN, LRR_SUPPLY }, { SERVO_FN_RAUTO, RAR_SUPPLY },
    };
    rdy_row_t r, rail;
    for (int i = 0; i < 2; ++i) {
        screen_on(k[i].fn, 5000u);
        kst_in_pwm();
        CHECK(ready_row(k[i].row, &r));
        CHECK_EQ(r.st, (uint8_t)RDY_LIVE);
        v.f.flags = (uint16_t)(v.f.flags & ~RCNODE_SF_RAIL);
        push();
        CHECK(ready_row(k[i].row, &r));
        CHECK(r.st != (uint8_t)RDY_LIVE);
    }
    screen_on(SERVO_FN_LIMRUN, 5000u);
    v.f.flags = (uint16_t)(v.f.flags & ~RCNODE_SF_RAIL);
    push();
    CHECK(lim_ready_row(LRR_SUPPLY, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_IDLE);
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        CHECK(lim_ready_row(LRR_SUPPLY, &r));
        CHECK(lim_ready_row(LRR_RAIL, &rail));
        CHECK(strcmp(r.label, rail.label) != 0);
        CHECK(gfx_text_cells(r.label) * 10 <= READY_LABEL_W);
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The PORT row on a node port names it whatever the panel's own outputs
 * read: TEST with the local target OUTPUTS and its pins not read. */
TEST_CASE(the_port_row_names_the_node_with_the_local_pins_unread)
{
    static const servo_fn_t k_fn[] = { SERVO_FN_TEST, SERVO_FN_LIMRUN,
                                       SERVO_FN_RAUTO };
    for (int i = 0; i < 3; ++i) {
        rdy_row_t r;
        screen_on(k_fn[i], 5000u);
        servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, true);
        servo_screen_set_pins(0u, false);
        CHECK(ready_row(0, &r));
        CHECK_STR_EQ(r.value, "NODE S3");
    }
    /* The panel's own outputs: the row says what is missing. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    go(SERVO_FN_LIMRUN);
    rdy_row_t r;
    CHECK(ready_row(0, &r));
    CHECK_STR_EQ(r.value, "PINS NOT READ");
}

int main(void)
{
    RUN(every_node_and_receiver_line_has_a_tag_that_fits);
    RUN(every_row_on_a_node_port_fits);
    RUN(one_cause_is_one_red_row_on_a_node_port);
    RUN(the_programmer_row_shows_node_not_safe);
    RUN(each_reason_shows_its_own_tag);
    RUN(the_node_rail_row_is_live_only_with_the_rail_on);
    RUN(the_port_row_names_the_node_with_the_local_pins_unread);
    return test_summary("servo_node_tags");
}
