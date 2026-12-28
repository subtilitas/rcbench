/**
 * @file
 * @brief Why the panel started (start_reason.h): the word and the log line of
 *         every reason, which starts raise an alert, both languages, and the
 *         line owed to the card: no card at first, a card that refuses it, a
 *         card taken out in between, the reason kept over the restart for the
 *         radio, and the alert that waits for the splash and for another alert.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "start_reason.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "../../shared/ui/frame/start_reason_test.h"

TEST_CASE(every_reason_has_its_own_word)
{
    for (int a = 0; a < (int)START_REASON_COUNT; ++a) {
        const char *w = start_reason_word((start_reason_t)a);
        CHECK(w != NULL && strlen(w) >= 3u && strlen(w) <= 13u);
        CHECK(strchr(w, ' ') == NULL);
        for (int b = 0; b < a; ++b) {
            CHECK(strcmp(w, start_reason_word((start_reason_t)b)) != 0);
        }
    }
    CHECK_STR_EQ(start_reason_word(START_REASON_COUNT), "UNKNOWN");
    CHECK_STR_EQ(start_reason_word((start_reason_t)-1), "UNKNOWN");
}

TEST_CASE(the_line_names_the_reason_and_the_firmware)
{
    char l[START_REASON_LINE];
    start_info_t s = { START_PANIC, 0x0Cu, false };
    start_reason_line(&s, "0.25.0", 3u, l, sizeof(l));
    CHECK_STR_EQ(l, "t=3s panel start: reset=PANIC firmware=0.25.0");
    s.reason = START_POWER_ON;
    start_reason_line(&s, NULL, 0u, l, sizeof(l));
    CHECK_STR_EQ(l, "t=0s panel start: reset=POWER_ON firmware=?");
    /* A reason without a name carries the boot ROM's own. */
    s.raw = 0x1Fu;
    s.reason = START_UNKNOWN;
    start_reason_line(&s, "0.25.0", 3u, l, sizeof(l));
    CHECK_STR_EQ(l, "t=3s panel start: reset=UNKNOWN rom=0x1F firmware=0.25.0");
    s.reason = START_REASON_COUNT;
    start_reason_line(&s, "0.25.0", 3u, l, sizeof(l));
    CHECK_STR_EQ(l, "t=3s panel start: reset=UNKNOWN rom=0x1F firmware=0.25.0");
    /* The start before the restart for the radio. */
    s.reason = START_PANIC;
    s.radio_restart = true;
    start_reason_line(&s, "0.25.0", 3u, l, sizeof(l));
    CHECK_STR_EQ(l, "t=3s panel start: reset=PANIC then=RADIO_RESTART firmware=0.25.0");
    /* The widest: 40 characters of version, the longest word or a raw
     * reason of 32 bits. */
    static const start_reason_t k_wide[2] = { START_TASK_WATCHDOG,
                                              START_UNKNOWN };
    s.raw = 0xFFFFFFFFu;
    for (unsigned i = 0; i < 2u; ++i) {
        s.reason = k_wide[i];
        start_reason_line(&s, "0123456789012345678901234567890123456789",
                          0xFFFFFFFFu, l, sizeof(l));
        CHECK(strlen(l) < sizeof(l) - 1u);
        CHECK_STR_EQ(l + strlen(l) - 2u, "89");
    }
}

TEST_CASE(a_fault_is_told_and_an_ordinary_start_is_not)
{
    static const struct {
        start_reason_t r;
        const char *en;
        const char *de;
    } k[] = {
        { START_PANIC,
          "The panel restarted after a fault of its firmware. Report it (PANIC).",
          "Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (PANIC)." },
        { START_INT_WATCHDOG,
          "The panel restarted after a fault of its firmware. Report it (INT_WATCHDOG).",
          "Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (INT_WATCHDOG)." },
        { START_TASK_WATCHDOG,
          "The panel restarted after a fault of its firmware. Report it (TASK_WATCHDOG).",
          "Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (TASK_WATCHDOG)." },
        { START_WATCHDOG,
          "The panel restarted after a fault of its firmware. Report it (WATCHDOG).",
          "Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (WATCHDOG)." },
        { START_CPU_LOCKUP,
          "The panel restarted after a fault of its firmware. Report it (CPU_LOCKUP).",
          "Das Panel startete nach einem Fehler seiner Firmware neu. Melde ihn (CPU_LOCKUP)." },
        { START_BROWNOUT,
          "The panel restarted: its supply voltage dropped (BROWNOUT). Check cable and supply.",
          "Panel neu gestartet: Versorgungsspannung eingebrochen (BROWNOUT). Prüfe Kabel und Netzteil." },
        { START_POWER_GLITCH,
          "The panel restarted: its supply voltage dropped (POWER_GLITCH). Check cable and supply.",
          "Panel neu gestartet: Versorgungsspannung eingebrochen (POWER_GLITCH). Prüfe Kabel und Netzteil." },
    };
    unsigned told = 0u;
    for (int r = 0; r <= (int)START_REASON_COUNT; ++r) {
        char a[UI_ALERT_MAX];
        memset(a, 'x', sizeof(a));
        ui_text_set_language(UI_LANG_EN);
        if (!start_reason_alert((start_reason_t)r, a, sizeof(a))) {
            CHECK_STR_EQ(a, "");
            continue;
        }
        CHECK(told < sizeof(k) / sizeof(k[0]));
        CHECK_EQ(r, (int)k[told].r);
        CHECK_STR_EQ(a, k[told].en);
        ui_text_set_language(UI_LANG_DE);
        CHECK(start_reason_alert((start_reason_t)r, a, sizeof(a)));
        CHECK_STR_EQ(a, k[told].de);
        ui_text_set_language(UI_LANG_EN);
        ++told;
    }
    CHECK_EQ(told, sizeof(k) / sizeof(k[0]));
}

TEST_CASE(the_line_waits_for_the_first_card)
{
    start_note_t s = { 0 };
    for (int i = 0; i < 1000; ++i) {
        CHECK(!start_note_due(&s, false));
    }
    CHECK(start_note_due(&s, true));
    /* Taken out between the look and the write: still owed. */
    for (int i = 0; i < 10; ++i) {
        start_note_took(&s, false, true);
        CHECK(start_note_due(&s, true));
    }
    start_note_took(&s, true, false);
    CHECK(!start_note_due(&s, true));       /* once a start */
}

TEST_CASE(a_card_that_refuses_the_line_is_asked_three_times)
{
    start_note_t s = { 0 };
    unsigned writes = 0u;
    while (start_note_due(&s, true) && writes < 100u) {
        ++writes;
        start_note_took(&s, false, false);
    }
    CHECK_EQ(writes, START_NOTE_TRIES);
}

TEST_CASE(the_reason_survives_the_restart_for_the_radio)
{
    start_keep_t k;
    memset(&k, 0xA5, sizeof(k));            /* RAM as the cells come up */
    start_info_t s = start_keep_begin(&k, START_PANIC, 0x0Cu, false);
    CHECK_EQ(s.reason, START_PANIC);
    CHECK_EQ(s.raw, 0x0Cu);
    CHECK(!s.radio_restart);
    /* The radio failed before a card took the line: told by the PANIC. */
    s = start_keep_begin(&k, START_SOFTWARE, 0x03u, true);
    CHECK_EQ(s.reason, START_PANIC);
    CHECK_EQ(s.raw, 0x0Cu);
    CHECK(s.radio_restart);
    /* Still not logged, still kept. */
    s = start_keep_begin(&k, START_SOFTWARE, 0x03u, true);
    CHECK_EQ(s.reason, START_PANIC);
    /* Logged: the restart is a software restart. */
    start_keep_clear(&k);
    s = start_keep_begin(&k, START_SOFTWARE, 0x03u, true);
    CHECK_EQ(s.reason, START_SOFTWARE);
    CHECK(!s.radio_restart);
}

TEST_CASE(a_kept_reason_is_no_other_starts)
{
    start_keep_t k;
    memset(&k, 0, sizeof(k));
    (void)start_keep_begin(&k, START_PANIC, 0x0Cu, false);
    /* A restart asked for by the operator is its own reason. */
    start_info_t s = start_keep_begin(&k, START_SOFTWARE, 0x03u, false);
    CHECK_EQ(s.reason, START_SOFTWARE);
    CHECK(!s.radio_restart);
    /* A fault in the start for the radio is that fault. */
    (void)start_keep_begin(&k, START_PANIC, 0x0Cu, false);
    s = start_keep_begin(&k, START_BROWNOUT, 0x0Fu, true);
    CHECK_EQ(s.reason, START_BROWNOUT);
    /* One bit wrong in any word, or a reason that is none: not taken. */
    for (unsigned w = 0; w < 4u; ++w) {
        (void)start_keep_begin(&k, START_PANIC, 0x0Cu, false);
        uint32_t *at[4] = { &k.magic, &k.reason, &k.raw, &k.check };
        *at[w] ^= 0x100u;
        s = start_keep_begin(&k, START_SOFTWARE, 0x03u, true);
        CHECK_EQ(s.reason, START_SOFTWARE);
    }
    k.magic  = START_KEEP_MAGIC;
    k.reason = (uint32_t)START_REASON_COUNT;
    k.raw    = 0u;
    k.check  = ~(k.magic ^ k.reason ^ k.raw);
    s = start_keep_begin(&k, START_SOFTWARE, 0x03u, true);
    CHECK_EQ(s.reason, START_SOFTWARE);
}

TEST_CASE(the_starts_alert_waits_for_the_splash_and_another_alert)
{
    CHECK(!start_alert_due(false, false, 0u));
    CHECK(!start_alert_due(true, true, 0u));
    CHECK(!start_alert_due(true, false, 7u));   /* raised in the splash */
    CHECK(start_alert_due(true, false, 0u));
}

/* An update kept shows in the green band, not as an alert; a build that went
 * back is an alert. */
TEST_CASE(a_good_line_of_the_start_is_a_success_and_no_alert)
{
    ui_router_init();
    start_note_show("Panel firmware 0.24.2 installed.", true);
    CHECK(ui_router_alert_is_success());
    CHECK_STR_EQ(ui_router_alert(), "Panel firmware 0.24.2 installed.");
    start_note_show("Panel firmware 0.24.2 did not start.", false);
    CHECK(!ui_router_alert_is_success());
    CHECK_STR_EQ(ui_router_alert(), "Panel firmware 0.24.2 did not start.");
}

int main(void)
{
    RUN(every_reason_has_its_own_word);
    RUN(the_line_names_the_reason_and_the_firmware);
    RUN(a_fault_is_told_and_an_ordinary_start_is_not);
    RUN(the_line_waits_for_the_first_card);
    RUN(a_card_that_refuses_the_line_is_asked_three_times);
    RUN(the_reason_survives_the_restart_for_the_radio);
    RUN(a_kept_reason_is_no_other_starts);
    RUN(the_starts_alert_waits_for_the_splash_and_another_alert);
    RUN(a_good_line_of_the_start_is_a_success_and_no_alert);
    return test_summary("start_reason");
}
