/**
 * @file test_servo_node_tags.c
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
#include "servo_node_runs_rig.h"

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
        CHECK_EQ(seen, 39);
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

/* LIMIT RUN with the node ARMED: PROGRAMMER's tag, the line in the band. */
TEST_CASE(the_programmer_row_shows_node_not_safe)
{
    static const char *const k_tag[UI_LANG_COUNT] = { "NODE NOT SAFE",
                                                      "MODUL NICHT SAFE" };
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

int main(void)
{
    RUN(every_node_and_receiver_line_has_a_tag_that_fits);
    RUN(every_row_on_a_node_port_fits);
    RUN(the_programmer_row_shows_node_not_safe);
    return test_summary("servo_node_tags");
}
