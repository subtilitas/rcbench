/*
 * Why the panel started (start_reason.h): the word and the log line of every
 * reason, which starts raise an alert, both languages, and the line owed to
 * the card: no card at first, a card that refuses it, a card taken out in
 * between.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "start_reason.h"
#include "ui_screen.h"
#include "ui_text.h"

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
    start_reason_line(START_PANIC, "0.25.0", 3u, l, sizeof(l));
    CHECK_STR_EQ(l, "t=3s panel start: reset=PANIC firmware=0.25.0");
    start_reason_line(START_POWER_ON, NULL, 0u, l, sizeof(l));
    CHECK_STR_EQ(l, "t=0s panel start: reset=POWER_ON firmware=?");
    /* The widest: 40 characters of version, the longest word. */
    start_reason_line(START_TASK_WATCHDOG,
                      "0123456789012345678901234567890123456789",
                      0xFFFFFFFFu, l, sizeof(l));
    CHECK(strlen(l) < sizeof(l) - 1u);
    CHECK_STR_EQ(l + strlen(l) - 2u, "89");
}

TEST_CASE(a_fault_is_told_and_an_ordinary_start_is_not)
{
    static const struct {
        start_reason_t r;
        const char *en;
        const char *de;
    } k[] = {
        { START_PANIC,
          "The panel restarted after a firmware fault (PANIC).",
          "Panel nach einem Firmware-Fehler neu gestartet (PANIC)." },
        { START_INT_WATCHDOG,
          "The panel restarted after a firmware fault (INT_WATCHDOG).",
          "Panel nach einem Firmware-Fehler neu gestartet (INT_WATCHDOG)." },
        { START_TASK_WATCHDOG,
          "The panel restarted after a firmware fault (TASK_WATCHDOG).",
          "Panel nach einem Firmware-Fehler neu gestartet (TASK_WATCHDOG)." },
        { START_WATCHDOG,
          "The panel restarted after a firmware fault (WATCHDOG).",
          "Panel nach einem Firmware-Fehler neu gestartet (WATCHDOG)." },
        { START_CPU_LOCKUP,
          "The panel restarted after a firmware fault (CPU_LOCKUP).",
          "Panel nach einem Firmware-Fehler neu gestartet (CPU_LOCKUP)." },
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

int main(void)
{
    RUN(every_reason_has_its_own_word);
    RUN(the_line_names_the_reason_and_the_firmware);
    RUN(a_fault_is_told_and_an_ordinary_start_is_not);
    RUN(the_line_waits_for_the_first_card);
    RUN(a_card_that_refuses_the_line_is_asked_three_times);
    return test_summary("start_reason");
}
