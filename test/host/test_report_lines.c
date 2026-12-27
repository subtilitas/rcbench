/**
 * @file
 * @brief The lines of the IOmcu's 3s console report (report_lines.h).
 *
 * The expected texts below are what iomcu_report.c printed through
 * IOMCU_SAY() before the report moved to shared/bench, for the same values:
 * its format strings copied verbatim into a host program, run once, and
 * its output pasted here.  The flash, loop and passes lines are the
 * exceptions: their text is the one report_lines.c writes, with no space
 * before a unit ("loop max 1530us").  docs/Bringup.md quotes these lines
 * and log readers parse them, so a difference is a change of the console
 * format.
 *
 * At the limits: every field at its widest (UINT32_MAX, INT16_MIN, 0xFFFF,
 * a reset text of 143 and a boot text of 111 characters, the longest their
 * buffers hold), a buffer one byte short, a line out of range.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "report_lines.h"

/* A snapshot with every line that can appear, ordinary values. */
static report_snap_t snap_a(void)
{
    report_snap_t s;
    memset(&s, 0, sizeof(s));
    s.store_off = true;
    s.slot = 1;
    s.on_trial = true;
    s.reset = "WHY-TEXT";
    s.boot = "BOOT-TEXT";
    s.qmi_m0.rcmd = 0x000000EBu;
    s.qmi_m0.rfmt = 0x000492A8u;
    s.qmi_m0.timing = 0x40000202u;
    s.can_up = true;
    s.bitrate = 1000000u;
    s.requests = 123456u;
    s.echoes = 7u;
    s.tec = 3u;
    s.rec = 4u;
    s.eflg = 0x15u;
    s.tx_drop = 9u;
    s.txq_max = 11u;
    s.restarts = 5u;
    s.overruns = 2u;
    s.sense_on = true;
    s.sn_flags = 0x0123u;
    s.sn_present = 0x0003u;
    s.i228_id = 0x2260u;
    s.i3221_id = 0x3220u;
    s.sn_errors = 5u;
    s.i228_resets = 1u;
    s.i3221_resets = 2u;
    s.temp_dc = -123;
    s.bn_cv = 1234u;
    s.bn_ca = 567u;
    s.bn_mah = 89u;
    s.bn_dwh = 10u;
    s.bn_flags = 0x1Fu;
    s.ss_window = 20u;
    s.ch1_ma = -45;
    s.ch1_mv = 5012u;
    s.ch_flags = 0x03u;
    s.cap_state = 2u;
    s.cap_seq = 17u;
    s.cap_move = 456u;
    s.cap_arrive = 789u;
    s.map_fit = 0x7u;
    s.map_fast = 1u;
    s.map_flags = 0x0301u;
    for (unsigned c = 0; c < REPORT_MAP_CHANNELS; ++c) {
        const int v = (int)c + 1;
        s.map_ma[c] = (int16_t)((c % 2u) == 0u ? v : -v);
    }
    s.over = 0x005u;
    s.over_count = 3u;
    s.loop.max_us = 1530u;
    s.loop.over = 12u;
    s.loop.sec_max_us[PASS_SEC_CAN] = 61u;
    s.loop.sec_max_us[PASS_SEC_REPORT] = 248u;
    s.loop.passes = 4321u;
    s.loop.bins[0] = 4000u;
    s.loop.bins[1] = 309u;
    s.loop.bins[2] = 10u;
    s.loop.bins[3] = 1u;
    s.loop.bins[4] = 1u;
    s.xip_miss = 98765u;
    return s;
}

/* Every line of the snapshot in order, the ones that apply joined. */
static size_t report_text(const report_snap_t *s, char *out, size_t cap,
                          unsigned *lines)
{
    size_t at = 0;
    *lines = 0;
    out[0] = '\0';
    for (unsigned i = 0; i < REPORT_LINES; ++i) {
        char buf[REPORT_LINE_MAX];
        const size_t n = report_line(s, i, buf, sizeof(buf));
        if (n == 0u) {
            continue;
        }
        if (n != strlen(buf)) {
            T_FAIL("line %u: returned %zu, holds %zu", i, n, strlen(buf));
        }
        if (at + n < cap) {
            memcpy(out + at, buf, n + 1u);
            at += n;
        }
        ++*lines;
    }
    return at;
}

static void check_lines(const report_snap_t *s, const char *const *want,
                        unsigned count)
{
    unsigned k = 0;
    for (unsigned i = 0; i < REPORT_LINES; ++i) {
        char buf[REPORT_LINE_MAX];
        if (report_line(s, i, buf, sizeof(buf)) == 0u) {
            continue;
        }
        if (k >= count) {
            T_FAIL("line %u is one too many: %s", i, buf);
            return;
        }
        if (strcmp(buf, want[k]) != 0) {
            T_FAIL("line %u:\n        got  %s        want %s", i, buf,
                   want[k]);
        }
        ++k;
    }
    CHECK_EQ(k, count);
}

TEST_CASE(the_lines_read_as_before)
{
    static const char *const a[] = {
        "rcbench-iomcu: flash store OFF -- core 1 did not register for the flash lock-out; set-ups run from RAM and are lost at restart\n",
        "rcbench-iomcu: running from slot B, on trial until the panel buys it\n",
        "rcbench-iomcu: reset WHY-TEXT\n",
        "rcbench-iomcu: BOOT-TEXT\n",
        "rcbench-iomcu: flash read m0 rcmd 0x000000EB rfmt 0x000492A8 timing 0x40000202, m1 at reset\n",
        "rcbench-iomcu: CAN up, 1000000 bit/s, 123456 requests served, 7 self-test echoes, tx_err 3 rx_err 4 eflg 0x15 tx_drop 9 txq_max 11 restarts 5\n",
        "rcbench-iomcu: CAN receive buffers overran 2 time(s) -- frames arrived with nowhere to put them; not a bus fault\n",
        "rcbench-iomcu: sense flags 0x0123 present 0x0003 ids 0x2260 0x3220 errors 5 resets 1 2 | bench 1234 cV 567 cA 89 mAh 10 dWh flags 0x1F | temp -123 dC\n",
        "rcbench-iomcu: sense window 20 CH1 -45 mA 5012 mV ch_flags 0x03 | capture state 2 seq 17 move 456 arrive 789\n",
        "rcbench-iomcu: sense map fit 0x7 fast 1 flags 0x0301 | mA 1 -2 3 -4 5 -6 7 -8 9 -10 11 -12 | over 0x005 count 3\n",
        "rcbench-iomcu: loop max 1530us, over 500us 12, can max 61us, report max 248us\n",
        "rcbench-iomcu: passes 4321, <=250us 4000, <=500us 309, <=1000us 10, <=2000us 1, >2000us 1, xip miss 98765\n",
    };
    report_snap_t s = snap_a();
    check_lines(&s, a, 12u);

    /* CAN down, no current monitor, slot A not on trial, the store on. */
    static const char *const b[] = {
        "rcbench-iomcu: running from slot A\n",
        "rcbench-iomcu: reset WHY-TEXT\n",
        "rcbench-iomcu: BOOT-TEXT\n",
        "rcbench-iomcu: flash read m0 rcmd 0x000000EB rfmt 0x000492A8 timing 0x40000202, m1 at reset\n",
        "rcbench-iomcu: CAN did not answer on SPI -- module fitted? wiring on GP9-12?\n",
        "rcbench-iomcu: loop max 1530us, over 500us 12, can max 61us, report max 248us\n",
        "rcbench-iomcu: passes 4321, <=250us 4000, <=500us 309, <=1000us 10, <=2000us 1, >2000us 1, xip miss 98765\n",
    };
    s = snap_a();
    s.store_off = false;
    s.slot = 0;
    s.on_trial = false;
    s.can_up = false;
    s.sense_on = false;
    check_lines(&s, b, 7u);

    /* No partition table, CAN up without an overrun. */
    static const char *const c[] = {
        "rcbench-iomcu: no partition table -- firmware updates over CAN need one USB load of rcbench-iomcu-install.uf2\n",
        "rcbench-iomcu: reset WHY-TEXT\n",
        "rcbench-iomcu: BOOT-TEXT\n",
        "rcbench-iomcu: flash read m0 rcmd 0x000000EB rfmt 0x000492A8 timing 0x40000202, m1 at reset\n",
        "rcbench-iomcu: CAN up, 1000000 bit/s, 123456 requests served, 7 self-test echoes, tx_err 3 rx_err 4 eflg 0x15 tx_drop 9 txq_max 11 restarts 5\n",
        "rcbench-iomcu: loop max 1530us, over 500us 12, can max 61us, report max 248us\n",
        "rcbench-iomcu: passes 4321, <=250us 4000, <=500us 309, <=1000us 10, <=2000us 1, >2000us 1, xip miss 98765\n",
    };
    s = snap_a();
    s.store_off = false;
    s.slot = -1;
    s.overruns = 0u;
    s.sense_on = false;
    check_lines(&s, c, 7u);
}

TEST_CASE(a_failed_save_has_a_line_in_every_report)
{
    report_snap_t s = snap_a();
    s.store_off = false;
    s.store_failed = true;
    char l[REPORT_LINE_MAX];
    for (unsigned i = 0; i < 3u; ++i) {
        (void)report_line(&s, REPORT_L_STORE_OFF, l, sizeof(l));
        CHECK_STR_EQ(l, "rcbench-iomcu: last save FAILED -- the flash read "
                        "back wrong; the set-up runs from RAM and is lost at "
                        "restart\n");
    }
    const size_t failed = strlen(l);
    /* The store off says more, and the report is sized for it. */
    s.store_off = true;
    CHECK(report_line(&s, REPORT_L_STORE_OFF, l, sizeof(l)) >= failed);
    CHECK(strstr(l, "last save") == NULL);
    s.store_off = s.store_failed = false;
    CHECK_EQ(report_line(&s, REPORT_L_STORE_OFF, l, sizeof(l)), 0u);
}

TEST_CASE(the_loop_line_reads_its_four_figures)
{
    report_snap_t s;
    memset(&s, 0, sizeof(s));
    s.loop.max_us = 1u;
    s.loop.over = 2u;
    s.loop.sec_max_us[PASS_SEC_CAN] = 3u;
    s.loop.sec_max_us[PASS_SEC_REPORT] = 4u;
    char buf[REPORT_LINE_MAX];
    CHECK(report_line(&s, REPORT_L_LOOP, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: loop max 1us, over 500us 2, can max "
                      "3us, report max 4us\n");
    /* The passes line follows it as the last line; both always apply. */
    CHECK_EQ(REPORT_L_LOOP, REPORT_LINES - 2);
    CHECK_EQ(REPORT_L_PASSES, REPORT_LINES - 1);
}

TEST_CASE(the_passes_line_reads_the_count_each_bin_and_the_misses)
{
    report_snap_t s;
    memset(&s, 0, sizeof(s));
    s.loop.passes = 15u;
    for (unsigned k = 0; k < PASS_STATS_BINS; ++k) {
        s.loop.bins[k] = k + 1u;
    }
    s.xip_miss = 6u;
    char buf[REPORT_LINE_MAX];
    CHECK(report_line(&s, REPORT_L_PASSES, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: passes 15, <=250us 1, <=500us 2, "
                      "<=1000us 3, <=2000us 4, >2000us 5, xip miss 6\n");
    /* A snapshot of zeros still prints it. */
    memset(&s, 0, sizeof(s));
    CHECK(report_line(&s, REPORT_L_PASSES, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: passes 0, <=250us 0, <=500us 0, "
                      "<=1000us 0, <=2000us 0, >2000us 0, xip miss 0\n");
}

TEST_CASE(the_flash_line_names_m1_only_when_it_is_set_up)
{
    report_snap_t s;
    memset(&s, 0, sizeof(s));
    s.qmi_m0.rcmd = 0x0000A003u;
    s.qmi_m0.rfmt = 0x00001000u;
    s.qmi_m0.timing = 0x40000004u;
    s.qmi_m1 = s.qmi_m0;
    s.qmi_m1.rcmd = 0x000000EBu;
    char buf[REPORT_LINE_MAX];
    CHECK(report_line(&s, REPORT_L_FLASH, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: flash read m0 rcmd 0x0000A003 rfmt "
                      "0x00001000 timing 0x40000004, m1 at reset\n");
    s.qmi_m1_set = true;
    CHECK(report_line(&s, REPORT_L_FLASH, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: flash read m0 rcmd 0x0000A003 rfmt "
                      "0x00001000 timing 0x40000004, m1 rcmd 0x000000EB rfmt "
                      "0x00001000 timing 0x40000004\n");
    CHECK_EQ(REPORT_L_FLASH, REPORT_L_BOOT + 1);
}

/* Every field at its widest. */
static report_snap_t snap_widest(char *why, char *boot)
{
    memset(why, 'R', 143);
    why[143] = '\0';
    memset(boot, 'B', 111);
    boot[111] = '\0';
    report_snap_t s;
    memset(&s, 0xFF, sizeof(s));
    s.store_off = true;
    s.slot = 1;
    s.on_trial = true;
    s.reset = why;
    s.boot = boot;
    s.qmi_m1_set = true;
    s.can_up = true;
    s.uart = false;
    s.bitrate = 1000000u;       /* IOMCU_CAN_BITRATE, the one rate */
    s.sense_on = true;
    s.temp_dc = INT16_MIN;
    s.ch1_ma = INT16_MIN;
    for (unsigned c = 0; c < REPORT_MAP_CHANNELS; ++c) {
        s.map_ma[c] = INT16_MIN;
    }
    return s;
}

TEST_CASE(every_line_fits_at_its_widest)
{
    char why[144], boot[112];
    report_snap_t s = snap_widest(why, boot);
    for (int up = 0; up < 2; ++up) {
        s.can_up = up != 0;
        for (unsigned i = 0; i < REPORT_LINES; ++i) {
            char buf[REPORT_LINE_MAX + 64u];
            const size_t n = report_line(&s, i, buf, sizeof(buf));
            if (n + 1u > REPORT_LINE_MAX) {
                T_FAIL("line %u takes %zu bytes", i, n + 1u);
            }
        }
    }
    /* A buffer one byte short of a line cuts it and says what it holds. */
    char buf[REPORT_LINE_MAX];
    const size_t n = report_line(&s, REPORT_L_SENSE_MAP, buf, sizeof(buf));
    char small[REPORT_LINE_MAX];
    CHECK_EQ(report_line(&s, REPORT_L_SENSE_MAP, small, n), n - 1u);
    CHECK_EQ(strlen(small), n - 1u);
    CHECK(strncmp(small, buf, n - 1u) == 0);
}

TEST_CASE(the_whole_report_is_at_most_report_bytes_max)
{
    char why[144], boot[112];
    report_snap_t s = snap_widest(why, boot);
    static char out[4096];
    unsigned lines;
    CHECK_EQ(report_text(&s, out, sizeof(out), &lines), REPORT_BYTES_MAX);
    CHECK_EQ(lines, 12);
    s.can_up = false;
    CHECK(report_text(&s, out, sizeof(out), &lines) < REPORT_BYTES_MAX);
    CHECK_EQ(lines, 11);
    /* On the UART: its one line in place of the CAN up and overrun lines,
     * shorter than the two. */
    s.uart = true;
    s.can_up = true;
    CHECK(report_text(&s, out, sizeof(out), &lines) < REPORT_BYTES_MAX);
    CHECK_EQ(lines, 11);
}

/* The UART line with ordinary values and at its widest; the CAN lines are
 * left out while it is printed, and it is left out on CAN. */
TEST_CASE(the_uart_line_replaces_the_can_lines)
{
    report_snap_t s = snap_a();
    char buf[REPORT_LINE_MAX];
    CHECK_EQ(report_line(&s, REPORT_L_UART, buf, sizeof(buf)), 0u);
    s.uart = true;
    s.uart_crc = 1u;
    s.uart_resync = 2u;
    s.uart_laps = 3u;
    s.uart_txq_max = 136u;
    CHECK(report_line(&s, REPORT_L_UART, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: UART up, 1000000 baud, 123456 requests "
                      "served, 7 self-test echoes, crc 1 resync 2 laps 3 "
                      "overruns 2 tx_drop 9 txq_max 136\n");
    CHECK_EQ(report_line(&s, REPORT_L_CAN_UP, buf, sizeof(buf)), 0u);
    CHECK_EQ(report_line(&s, REPORT_L_CAN_DOWN, buf, sizeof(buf)), 0u);
    CHECK_EQ(report_line(&s, REPORT_L_CAN_OVERRUN, buf, sizeof(buf)), 0u);
    /* Down: one line that says why, and no counters. */
    s.can_up = false;
    CHECK(report_line(&s, REPORT_L_CAN_DOWN, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: UART did not start -- no free DMA "
                      "channel\n");
    CHECK_EQ(report_line(&s, REPORT_L_UART, buf, sizeof(buf)), 0u);

    char why[144], boot[112];
    s = snap_widest(why, boot);
    s.uart = true;
    const size_t n = report_line(&s, REPORT_L_UART, buf, sizeof(buf));
    CHECK(n + 1u <= REPORT_LINE_MAX);
    s.uart = false;
    char can[REPORT_LINE_MAX];
    const size_t up = report_line(&s, REPORT_L_CAN_UP, can, sizeof(can));
    const size_t ov = report_line(&s, REPORT_L_CAN_OVERRUN, can, sizeof(can));
    CHECK(n < up + ov);
}

TEST_CASE(a_line_out_of_range_or_without_a_buffer_is_empty)
{
    report_snap_t s = snap_a();
    char buf[REPORT_LINE_MAX];
    strcpy(buf, "x");
    CHECK_EQ(report_line(&s, REPORT_LINES, buf, sizeof(buf)), 0);
    CHECK_STR_EQ(buf, "");
    CHECK_EQ(report_line(NULL, REPORT_L_RESET, buf, sizeof(buf)), 0);
    CHECK_EQ(report_line(&s, REPORT_L_RESET, NULL, sizeof(buf)), 0);
    CHECK_EQ(report_line(&s, REPORT_L_RESET, buf, 0u), 0);
    /* No text reads as an empty one. */
    s.reset = NULL;
    s.boot = NULL;
    CHECK(report_line(&s, REPORT_L_RESET, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: reset \n");
    CHECK(report_line(&s, REPORT_L_BOOT, buf, sizeof(buf)) > 0u);
    CHECK_STR_EQ(buf, "rcbench-iomcu: \n");
}

int main(void)
{
    RUN(the_lines_read_as_before);
    RUN(a_failed_save_has_a_line_in_every_report);
    RUN(the_loop_line_reads_its_four_figures);
    RUN(the_passes_line_reads_the_count_each_bin_and_the_misses);
    RUN(the_flash_line_names_m1_only_when_it_is_set_up);
    RUN(every_line_fits_at_its_widest);
    RUN(the_whole_report_is_at_most_report_bytes_max);
    RUN(a_line_out_of_range_or_without_a_buffer_is_empty);
    RUN(the_uart_line_replaces_the_can_lines);
    return test_summary("report_lines");
}
