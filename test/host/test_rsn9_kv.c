/**
 * @file
 * @brief The servo node(9x)'s status line (shared/rsn9/rsn9_kv.c): the
 *        line a program reads from the release image every 500ms and from
 *        the console's `rsn9 status kv`.
 *
 * The failures this is about: a field that does not survive the trip
 * through the line, a line too long for the console's 200 bytes, a reader
 * that takes another version, a cut line or a value out of range, a state
 * read as the wrong name, a field taken from the wrong POWER register, and
 * a pace that sends lines with no host or catches up in a burst.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_power.h"
#include "link_pw_names.h"
#include "rsn9_kv.h"

/**
 * @brief Values with every field set and each one different.
 * @param kv Receives them.
 */
static void sample(rsn9_kv_t *kv)
{
    memset(kv, 0, sizeof(*kv));
    kv->state     = RSN9_ST_RUN;
    kv->reason    = 5u;
    kv->kept      = 13u;
    kv->latched   = true;
    kv->asked     = true;
    kv->set_mv    = 7400u;
    kv->vin_mv    = 12034u;
    kv->rail_mv   = 7391u;
    kv->rail_en   = true;
    kv->cut       = 0x03u;
    kv->ports_on  = 0x011u;
    kv->port_want = 0x013u;
    kv->fitted    = 0x1FFu;
    kv->bec       = 0x100u;
    kv->tripped   = 0x1200u;
    kv->hb        = true;
    kv->crit_n    = true;
    kv->tps_int_n = false;
    kv->sw_fitted = true;
    kv->checked   = true;
    kv->restarts  = 42u;
}

TEST_CASE(a_line_reads_back_every_field)
{
    rsn9_kv_t a;
    sample(&a);
    char line[RSN9_KV_BUF];
    const size_t n = rsn9_kv_format(&a, line, sizeof line);
    CHECK(n > 0u);
    CHECK_EQ(n, strlen(line));
    CHECK_STR_EQ(line,
                 "rsn9 kv v=1 state=RUN reason=5 kept=13 latch=1 ask=1 "
                 "set_mv=7400 vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 "
                 "want=13 fit=1FF bec=100 trip=1200 hb=1 crit=1 tint=0 swf=1 "
                 "chk=1 rst=42");
    rsn9_kv_t b;
    memset(&b, 0xA5, sizeof b);
    CHECK(rsn9_kv_parse(line, &b));
    CHECK_EQ(memcmp(&a, &b, sizeof a), 0);

    /* Each field alone: a field read into another's place shows here. */
    for (unsigned f = 0; f < 21u; ++f) {
        rsn9_kv_t one;
        memset(&one, 0, sizeof one);
        switch (f) {
        case 0u:  one.state = RSN9_ST_FAULT; break;
        case 1u:  one.reason = 26u; break;
        case 2u:  one.kept = 20u; break;
        case 3u:  one.latched = true; break;
        case 4u:  one.asked = true; break;
        case 5u:  one.set_mv = 800u; break;
        case 6u:  one.vin_mv = 8000u; break;
        case 7u:  one.rail_mv = 9000u; break;
        case 8u:  one.rail_en = true; break;
        case 9u:  one.cut = 0xFFu; break;
        case 10u: one.ports_on = 0x100u; break;
        case 11u: one.port_want = 0x080u; break;
        case 12u: one.fitted = 0x040u; break;
        case 13u: one.bec = 0x020u; break;
        case 14u: one.tripped = LINK_PW_TRIP_RAIL; break;
        case 15u: one.hb = true; break;
        case 16u: one.crit_n = true; break;
        case 17u: one.tps_int_n = true; break;
        case 18u: one.sw_fitted = true; break;
        case 19u: one.checked = true; break;
        default:  one.restarts = 65535u; break;
        }
        CHECK(rsn9_kv_format(&one, line, sizeof line) > 0u);
        rsn9_kv_t back;
        memset(&back, 0x5A, sizeof back);
        CHECK(rsn9_kv_parse(line, &back));
        CHECK_EQ(memcmp(&one, &back, sizeof one), 0);
    }
}

TEST_CASE(the_longest_line_fits_the_console_line)
{
    rsn9_kv_t kv;
    memset(&kv, 0, sizeof kv);
    kv.state = RSN9_ST_FAULT;   /* with PORTS, the longest name */
    kv.reason = 0xFFu;
    kv.kept = 0xFFu;
    kv.latched = kv.asked = kv.rail_en = kv.hb = kv.crit_n = true;
    kv.tps_int_n = kv.sw_fitted = kv.checked = true;
    kv.set_mv = kv.vin_mv = kv.rail_mv = kv.restarts = 0xFFFFu;
    kv.cut = 0xFFu;
    kv.ports_on = kv.port_want = kv.fitted = kv.bec = kv.tripped = 0xFFFFu;
    char line[RSN9_KV_BUF];
    const size_t n = rsn9_kv_format(&kv, line, sizeof line);
    CHECK(n > 0u);
    /* With its LF, within the console's 200-byte line (PAGE_CONSOLE_OUT_LINE). */
    CHECK(n + 1u <= RSN9_KV_LINE_MAX);
    CHECK_EQ(n + 1u, 197u);
    rsn9_kv_t back;
    CHECK(rsn9_kv_parse(line, &back));
    CHECK_EQ(memcmp(&kv, &back, sizeof kv), 0);
    /* A buffer one short gives nothing, not a cut line. */
    char small[197];
    memset(small, 'x', sizeof small);
    CHECK_EQ(rsn9_kv_format(&kv, small, n), 0u);
    CHECK_EQ(small[0], '\0');
    CHECK_EQ(rsn9_kv_format(&kv, NULL, 8u), 0u);
    CHECK_EQ(rsn9_kv_format(&kv, small, 0u), 0u);
}

TEST_CASE(a_line_ending_in_cr_lf_or_with_later_pairs_reads)
{
    rsn9_kv_t a;
    sample(&a);
    char line[RSN9_KV_BUF + 16];
    const size_t n = rsn9_kv_format(&a, line, RSN9_KV_BUF);
    rsn9_kv_t b;
    memcpy(line + n, "\r\n", 3u);
    CHECK(rsn9_kv_parse(line, &b));
    CHECK_EQ(memcmp(&a, &b, sizeof a), 0);
    memcpy(line + n, " new=7", 7u);
    CHECK(rsn9_kv_parse(line, &b));
    CHECK_EQ(memcmp(&a, &b, sizeof a), 0);
}

TEST_CASE(another_version_a_cut_line_and_bad_values_are_refused)
{
    rsn9_kv_t a;
    sample(&a);
    char good[RSN9_KV_BUF];
    const size_t n = rsn9_kv_format(&a, good, sizeof good);
    rsn9_kv_t out;
    memset(&out, 0x77, sizeof out);
    rsn9_kv_t keep;
    memcpy(&keep, &out, sizeof keep);

    /* Every cut of the line before the last value's first digit is
     * refused, and the values are left as they were. */
    char cut[RSN9_KV_BUF];
    for (size_t k = 0; k + 2u < n; ++k) {
        memcpy(cut, good, k);
        cut[k] = '\0';
        CHECK(!rsn9_kv_parse(cut, &out));
    }
    CHECK_EQ(memcmp(&out, &keep, sizeof out), 0);

    static const char *const k_bad[] = {
        "rsn9 kv v=2 state=RUN",
        "rsn9 kv v=12 state=RUN reason=5",
        "rsn9 kv v=0",
        "rsn9 status",
        "",
        /* A misplaced key. */
        "rsn9 kv v=1 reason=5 state=RUN kept=13 latch=1 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        /* An unknown state. */
        "rsn9 kv v=1 state=RUNS reason=5 kept=13 latch=1 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        /* A flag of 2. */
        "rsn9 kv v=1 state=RUN reason=5 kept=13 latch=2 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        /* A value past 16 bits. */
        "rsn9 kv v=1 state=RUN reason=5 kept=13 latch=1 ask=1 set_mv=65536 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        /* A reason past 8 bits. */
        "rsn9 kv v=1 state=RUN reason=256 kept=13 latch=1 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        /* Hexadecimal where decimal belongs, a lower-case hex digit. */
        "rsn9 kv v=1 state=RUN reason=A kept=13 latch=1 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        "rsn9 kv v=1 state=RUN reason=5 kept=13 latch=1 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1ff bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        /* Two spaces, an empty value. */
        "rsn9 kv v=1 state=RUN  reason=5 kept=13 latch=1 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
        "rsn9 kv v=1 state=RUN reason= kept=13 latch=1 ask=1 set_mv=7400 "
        "vin_mv=12034 rail_mv=7391 en=1 cut=3 on=11 want=13 fit=1FF bec=100 "
        "trip=1200 hb=1 crit=1 tint=0 swf=1 chk=1 rst=42",
    };
    for (size_t i = 0; i < sizeof k_bad / sizeof k_bad[0]; ++i) {
        CHECK(!rsn9_kv_parse(k_bad[i], &out));
    }
    CHECK_EQ(memcmp(&out, &keep, sizeof out), 0);
    CHECK(!rsn9_kv_parse(NULL, &out));
    CHECK(!rsn9_kv_parse(good, NULL));

    /* Later pairs of any length are taken, a broken one after rst too. */
    char longer[RSN9_KV_BUF + 600];
    memcpy(longer, good, n);
    size_t at = n;
    while (at + 6u < sizeof longer) {
        memcpy(longer + at, " ab=12", 6u);
        at += 6u;
    }
    longer[at] = '\0';
    rsn9_kv_t back;
    CHECK(rsn9_kv_parse(longer, &back));
    CHECK_EQ(memcmp(&a, &back, sizeof a), 0);
    /* Text after the line's LF is not read. */
    memcpy(longer, good, n);
    memcpy(longer + n, "\nrsn9 kv v=2", 13u);
    CHECK(rsn9_kv_parse(longer, &back));
    /* A CR inside the line ends it there: a cut line. */
    memcpy(longer, good, n + 1u);
    longer[20] = '\r';
    CHECK(!rsn9_kv_parse(longer, &out));
}

TEST_CASE(every_state_and_reason_has_its_name)
{
    static const char *const k_want[] = {
        "OFF", "ACK", "RAMP", "F7", "F8", "F9A", "F9B", "PORTS", "RUN",
        "HOLD", "FAULT",
    };
    for (unsigned s = 0; s < sizeof k_want / sizeof k_want[0]; ++s) {
        CHECK_STR_EQ(rsn9_kv_state_name(s), k_want[s]);
        rsn9_kv_t kv;
        memset(&kv, 0, sizeof kv);
        kv.state = (uint8_t)s;
        char line[RSN9_KV_BUF];
        CHECK(rsn9_kv_format(&kv, line, sizeof line) > 0u);
        rsn9_kv_t back;
        CHECK(rsn9_kv_parse(line, &back));
        CHECK_EQ(back.state, s);
    }
    CHECK_STR_EQ(rsn9_kv_state_name(RSN9_ST_FAULT + 1u), "?");
    CHECK_STR_EQ(rsn9_kv_state_name(0xFFFFFFFFu), "?");
    /* The line carries REASON's number; each of the 27 reads back, and
     * link_pw_reason_name() names it. */
    for (unsigned r = 0; r < LINK_PW_REASON_COUNT; ++r) {
        rsn9_kv_t kv;
        memset(&kv, 0, sizeof kv);
        kv.reason = (uint8_t)r;
        kv.kept = (uint8_t)r;
        char line[RSN9_KV_BUF];
        CHECK(rsn9_kv_format(&kv, line, sizeof line) > 0u);
        rsn9_kv_t back;
        CHECK(rsn9_kv_parse(line, &back));
        CHECK_EQ(back.reason, r);
        CHECK_EQ(back.kept, r);
        CHECK(strcmp(link_pw_reason_name(back.reason), "?") != 0);
    }
    CHECK_EQ((unsigned)RSN9_R_COUNT, LINK_PW_REASON_COUNT);
}

TEST_CASE(the_fields_come_from_the_report_the_page_and_the_pins)
{
    rsn9_status_t st;
    memset(&st, 0, sizeof st);
    st.state = RSN9_ST_HOLD;
    st.reason = RSN9_R_GATE_BLOCK;
    st.latched = true;
    st.set_mv = 6000u;
    st.vin_mv = 11800u;
    st.rail_mv = 5950u;
    st.ports = 0x003u;
    st.sw_fitted = true;
    st.ports_checked = true;
    st.restarts = 7u;
    st.bec = 0x0F0u;    /* POWER's BEC is the one taken */
    uint16_t pw[RSN9_KV_POWER_REGS];
    for (unsigned r = 0; r < RSN9_KV_POWER_REGS; ++r) {
        pw[r] = (uint16_t)(0x1000u + r);
    }
    pw[LINK_PW_PORT_ON] = 0x003u;
    const rsn9_kv_hw_t hw = {
        .kept = RSN9_R_CRIT, .asked = true, .rail_en = false, .cut = 0x02u,
        .hb = true, .crit_n = false, .tps_int_n = true,
    };
    rsn9_kv_t kv;
    memset(&kv, 0x33, sizeof kv);
    rsn9_kv_fill(&st, pw, &hw, &kv);
    CHECK_EQ(kv.state, RSN9_ST_HOLD);
    CHECK_EQ(kv.reason, RSN9_R_GATE_BLOCK);
    CHECK_EQ(kv.kept, RSN9_R_CRIT);
    CHECK(kv.latched);
    CHECK(kv.asked);
    CHECK_EQ(kv.set_mv, 6000u);
    CHECK_EQ(kv.vin_mv, 11800u);
    CHECK_EQ(kv.rail_mv, 5950u);
    CHECK(!kv.rail_en);
    CHECK_EQ(kv.cut, 0x02u);
    CHECK_EQ(kv.ports_on, 0x003u);
    CHECK_EQ(kv.port_want, 0x1000u + LINK_PW_PORT_WANT);
    CHECK_EQ(kv.fitted, 0x1000u + LINK_PW_FITTED);
    CHECK_EQ(kv.bec, 0x1000u + LINK_PW_BEC);
    CHECK_EQ(kv.tripped, 0x1000u + LINK_PW_TRIPPED);
    CHECK(kv.hb);
    CHECK(!kv.crit_n);
    CHECK(kv.tps_int_n);
    CHECK(kv.sw_fitted);
    CHECK(kv.checked);
    CHECK_EQ(kv.restarts, 7u);
}

TEST_CASE(a_line_every_500ms_only_while_a_host_has_the_port)
{
    rsn9_kv_tick_t t;
    memset(&t, 0, sizeof t);
    /* No host: nothing, however long. */
    for (uint32_t now = 0u; now < 5000u; now += 10u) {
        CHECK(!rsn9_kv_tick(&t, now, false));
    }
    /* The host opens the port: a line at once, then every 500ms. */
    CHECK(rsn9_kv_tick(&t, 5000u, true));
    unsigned lines = 0u;
    for (uint32_t now = 5001u; now <= 7000u; ++now) {
        if (rsn9_kv_tick(&t, now, true)) {
            ++lines;
            CHECK_EQ((now - 5000u) % RSN9_KV_PERIOD_MS, 0u);
        }
    }
    CHECK_EQ(lines, 4u);
    /* A pass 2s late takes one line, not four. */
    CHECK(rsn9_kv_tick(&t, 9000u, true));
    CHECK(!rsn9_kv_tick(&t, 9001u, true));
    CHECK(!rsn9_kv_tick(&t, 9499u, true));
    CHECK(rsn9_kv_tick(&t, 9500u, true));
    /* Closed and opened again: a line at once. */
    CHECK(!rsn9_kv_tick(&t, 9600u, false));
    CHECK(rsn9_kv_tick(&t, 9601u, true));
    /* Across the clock's wrap. */
    memset(&t, 0, sizeof t);
    CHECK(rsn9_kv_tick(&t, 0xFFFFFF00u, true));
    CHECK(!rsn9_kv_tick(&t, 0xFFFFFFFFu, true));
    CHECK(!rsn9_kv_tick(&t, 0x000000F3u, true));
    CHECK(rsn9_kv_tick(&t, 0x000000F4u, true));
}

int main(void)
{
    RUN(a_line_reads_back_every_field);
    RUN(the_longest_line_fits_the_console_line);
    RUN(a_line_ending_in_cr_lf_or_with_later_pairs_reads);
    RUN(another_version_a_cut_line_and_bad_values_are_refused);
    RUN(every_state_and_reason_has_its_name);
    RUN(the_fields_come_from_the_report_the_page_and_the_pins);
    RUN(a_line_every_500ms_only_while_a_host_has_the_port);
    return test_summary("rsn9_kv");
}
