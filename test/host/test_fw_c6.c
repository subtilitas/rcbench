/**
 * @file
 * @brief The C6 radio's update (fw_c6.c): the carried image's check, the C6
 *         RADIO row's state and the order of its reasons, the reinstall offered
 *         to a C6 that runs the carried version and sent in full, and the
 *         update's steps: every answer of every step, a late answer and another
 *         update's answer ignored, each step's limit at one millisecond under
 *         it and at it, the same across the 32-bit millisecond wrap, the
 *         activate call only from 2.6.0 on, a failed write closed without an
 *         activate, and the write lengths at one byte under and over a run.
 *
 * Then the bench under the update: what is refused while it is busy, what
 * every other update (the IOmcu's, the Dial's, the nodes') refuses the same
 * way and which update a refusal names, the row blocked from a success to the
 * restart with its own reason, and the restart's wait: the run note and the
 * restart only in a quiet frame, the restart not before FW_C6_RESTART_MS, the
 * alert once and again every FW_C6_RESTART_TELL_MS.  The rcbench build
 * (FW_C6_BUILD): the reinstall only for the carried version with this build,
 * the update for esp_hosted's own build and every other.  The link's start
 * failure: one retry start before Wi-Fi came up, never a second, and the mark
 * that makes it, read once per start.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "fw_c6.h"
#include "fw_fixture.h"

static uint8_t *g_img;

static const fw_version_t k_carried = { 2u, 13u, 0u, 0u };
static const fw_version_t k_old = { 0u, 0u, 0u, 0u };
static const fw_version_t k_26 = { 2u, 6u, 0u, 0u };
static const fw_version_t k_25 = { 2u, 5u, 9u, 0u };

static fw_fix_t c6_fix(void)
{
    fw_fix_t f = fw_fix_default();
    f.chip = FW_CHIP_ESP32C6;
    f.project = FW_C6_PROJECT;
    f.version = "2.13.0";
    return f;
}

/* ------------------------------------------------------------ the image */

TEST_CASE(the_c6_image_passes_and_says_its_version)
{
    const fw_fix_t f = c6_fix();
    const uint32_t len = fw_fix_make(&f, g_img);
    fw_image_info_t info;
    CHECK_EQ(fw_c6_image_check(g_img, len, &info), FW_OK);
    CHECK_EQ(info.bytes, len);
    CHECK_EQ(info.version.major, 2u);
    CHECK_EQ(info.version.minor, 13u);
    CHECK_EQ(info.version.patch, 0u);
}

TEST_CASE(a_panel_image_is_no_c6_image)
{
    fw_fix_t f = c6_fix();
    f.chip = FW_CHIP_ESP32P4;
    uint32_t len = fw_fix_make(&f, g_img);
    CHECK_EQ(fw_c6_image_check(g_img, len, NULL), FW_ERR_CHIP);
    f = c6_fix();
    f.project = FW_PROJECT;
    len = fw_fix_make(&f, g_img);
    CHECK_EQ(fw_c6_image_check(g_img, len, NULL), FW_ERR_PROJECT);
    /* And the panel's own check refuses a C6 image. */
    f = c6_fix();
    len = fw_fix_make(&f, g_img);
    CHECK_EQ(fw_image_check(g_img, len, 0x3E0000u, NULL), FW_ERR_CHIP);
}

TEST_CASE(no_image_and_a_damaged_one_are_refused)
{
    CHECK_EQ(fw_c6_image_check(NULL, 0u, NULL), FW_ERR_EMPTY);
    const fw_fix_t f = c6_fix();
    const uint32_t len = fw_fix_make(&f, g_img);
    g_img[len / 2u] ^= 0x01u;
    CHECK_EQ(fw_c6_image_check(g_img, len, NULL), FW_ERR_HASH);
}

TEST_CASE(the_c6_slot_is_the_limit_to_the_byte)
{
    fw_fix_t f = c6_fix();
    f.body = 0u;
    const uint32_t empty = fw_fix_len(&f);
    /* The body that makes the image the slot's size exactly: segments of
     * 3, the length padded to 16 and the hash. */
    f.body = FW_C6_SLOT_BYTES - empty - 15u;
    while (fw_fix_len(&f) < FW_C6_SLOT_BYTES) {
        ++f.body;
    }
    while (fw_fix_len(&f) > FW_C6_SLOT_BYTES) {
        --f.body;
    }
    uint32_t len = fw_fix_make(&f, g_img);
    CHECK_EQ(len, FW_C6_SLOT_BYTES);
    CHECK_EQ(fw_c6_image_check(g_img, len, NULL), FW_OK);
    f.body += 16u;
    len = fw_fix_make(&f, g_img);
    CHECK(len > FW_C6_SLOT_BYTES);
    CHECK_EQ(fw_c6_image_check(g_img, len, NULL), FW_ERR_TOO_BIG);
}

/* ------------------------------------------------------------- the row */

static fw_c6_feed_t ready_feed(void)
{
    fw_c6_feed_t f;
    memset(&f, 0, sizeof(f));
    f.have_image = true;
    f.image_ok = true;
    f.carried = k_carried;
    f.build = -1;
    return f;
}

TEST_CASE(a_c6_that_reports_no_version_is_offered_the_update)
{
    fw_c6_feed_t f = ready_feed();
    fw_c6_why_t why = FW_C6_WHY_RADIO;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    CHECK_EQ(why, FW_C6_WHY_NONE);
    f.known = true;
    f.running = k_old;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    f.running = k_carried;
    /* The carried version without this release's build: esp_hosted's own
     * build (-1), a build of another release (0 never comes: the host reads
     * it as -1), the one after: offered the update, not the reinstall. */
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    f.build = FW_C6_BUILD - 1;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    f.build = FW_C6_BUILD + 1;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    f.build = FW_C6_BUILD;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_REINSTALL);
    CHECK_EQ(why, FW_C6_WHY_NONE);
    /* This build on another version is no reinstall either. */
    f.running = k_26;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    f.running = k_carried;
    /* A newer C6 than carried is offered the carried one: the host side
     * matches the carried image. */
    f.running.minor = 14u;
    CHECK_EQ(fw_c6_row(&f, NULL), FW_C6_ROW_READY);
}

TEST_CASE(the_row_names_the_first_reason_in_order)
{
    CHECK_EQ(fw_c6_row(NULL, NULL), FW_C6_ROW_NO_IMAGE);
    fw_c6_feed_t f = ready_feed();
    f.armed = f.supply = f.run = f.drawing = f.iomcu = f.installing = true;
    f.radio_up = f.ble_starting = f.device = f.prog = f.ending = true;
    static const fw_c6_why_t order[] = {
        FW_C6_WHY_ARMED, FW_C6_WHY_SUPPLY, FW_C6_WHY_RUN, FW_C6_WHY_DRAWING,
        FW_C6_WHY_IOMCU, FW_C6_WHY_INSTALL, FW_C6_WHY_RADIO, FW_C6_WHY_BLE,
        FW_C6_WHY_DEVICE, FW_C6_WHY_PROG, FW_C6_WHY_ENDING,
    };
    bool *flags[] = { &f.armed, &f.supply, &f.run, &f.drawing, &f.iomcu,
                      &f.installing, &f.radio_up, &f.ble_starting,
                      &f.device, &f.prog, &f.ending };
    for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
        fw_c6_why_t why = FW_C6_WHY_NONE;
        CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_BLOCKED);
        CHECK_EQ(why, order[i]);
        *flags[i] = false;
    }
    CHECK_EQ(fw_c6_row(&f, NULL), FW_C6_ROW_READY);
}

TEST_CASE(image_update_and_link_come_before_the_bench_the_reinstall_after)
{
    fw_c6_feed_t f = ready_feed();
    f.armed = true;
    f.known = true;
    f.running = k_carried;
    fw_c6_why_t w = FW_C6_WHY_NONE;
    CHECK_EQ(fw_c6_row(&f, &w), FW_C6_ROW_BLOCKED);
    CHECK_EQ(w, FW_C6_WHY_ARMED);
    f.link_failed = true;
    CHECK_EQ(fw_c6_row(&f, NULL), FW_C6_ROW_LINK_FAILED);
    f.updating = true;
    CHECK_EQ(fw_c6_row(&f, NULL), FW_C6_ROW_UPDATING);
    f.image_ok = false;
    CHECK_EQ(fw_c6_row(&f, NULL), FW_C6_ROW_BAD_IMAGE);
    f.have_image = false;
    fw_c6_why_t why = FW_C6_WHY_RADIO;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_NO_IMAGE);
    CHECK_EQ(why, FW_C6_WHY_NONE);
}

/* ------------------------------------------------------------ the steps */

#define T0 1000u
#define WRAP_T0 (0xFFFFFFFFu - 99u)   /* 100ms before the wrap */
#define TOTAL (3u * FW_C6_RUN_BYTES + 100u)

static fw_c6_ota_t g_o;

/* A step a case cannot go on without: names the line and ends the
 * process. */
#define MUST(cond)                                                            \
    do {                                                                      \
        if (!(cond)) {                                                        \
            printf("      %s:%d: expected %s\n", __FILE__, __LINE__, #cond);  \
            fflush(stdout);                                                   \
            abort();                                                          \
        }                                                                     \
    } while (0)

static fw_c6_step_t next(uint32_t now)
{
    fw_c6_step_t s;
    memset(&s, 0, sizeof(s));
    MUST(fw_c6_ota_next(&g_o, now, &s));
    return s;
}

static bool ok(void)
{
    return fw_c6_ota_answer(&g_o, g_o.gen, 0, false, k_old);
}

static bool fail(int32_t err)
{
    return fw_c6_ota_answer(&g_o, g_o.gen, err, false, k_old);
}

static void start(uint32_t t0)
{
    fw_c6_ota_init(&g_o);
    MUST(fw_c6_ota_start(&g_o, TOTAL, k_carried, t0));
}

/* Through LINK with @p known/@p running and BEGIN, to the first write. */
static void to_write(uint32_t t0, bool known, fw_version_t running)
{
    start(t0);
    CHECK_EQ(next(t0).act, FW_C6_ACT_LINK);
    CHECK(fw_c6_ota_answer(&g_o, g_o.gen, 0, known, running));
    CHECK_EQ(next(t0).act, FW_C6_ACT_BEGIN);
    CHECK(ok());
}

/* Every write to the end. */
static void write_all(uint32_t t)
{
    uint32_t want = 0u;
    while (g_o.phase == FW_C6_PH_WRITE) {
        const fw_c6_step_t s = next(t);
        CHECK_EQ(s.act, FW_C6_ACT_WRITE);
        CHECK_EQ(s.offset, want);
        const uint32_t left = TOTAL - want;
        CHECK_EQ(s.len, left < FW_C6_RUN_BYTES ? left : FW_C6_RUN_BYTES);
        want += s.len;
        CHECK(ok());
    }
    CHECK_EQ(g_o.done, TOTAL);
    CHECK_EQ(fw_c6_ota_percent(&g_o), 100u);
}

TEST_CASE(an_old_c6_is_updated_without_the_activate_call)
{
    to_write(T0, false, k_old);
    CHECK_EQ(fw_c6_ota_percent(&g_o), 0u);
    write_all(T0);
    CHECK_EQ(g_o.phase, FW_C6_PH_END);
    CHECK_EQ(next(T0).act, FW_C6_ACT_END);
    CHECK(ok());
    CHECK_EQ(g_o.phase, FW_C6_PH_ENDED);
    CHECK_EQ(g_o.result, FW_C6_RES_UPDATED);
    CHECK(!fw_c6_ota_active(&g_o));
    fw_c6_step_t s;
    CHECK(!fw_c6_ota_next(&g_o, T0, &s));
}

TEST_CASE(a_c6_from_2_6_0_is_activated_after_its_check)
{
    to_write(T0, true, k_26);
    write_all(T0);
    CHECK_EQ(next(T0).act, FW_C6_ACT_END);
    CHECK(ok());
    CHECK_EQ(next(T0).act, FW_C6_ACT_ACTIVATE);
    CHECK(ok());
    CHECK_EQ(g_o.result, FW_C6_RES_UPDATED);
    /* 2.5.9 is taken for an old one. */
    to_write(T0, true, k_25);
    write_all(T0);
    (void)next(T0);
    CHECK(ok());
    CHECK_EQ(g_o.result, FW_C6_RES_UPDATED);
    CHECK(!fw_c6_has_activate(false, k_carried));
    CHECK(fw_c6_has_activate(true, k_carried));
}

/* A C6 on rcbench's 3-link 2.13.0 image and a panel that carries the
 * 5-link 2.13.0 image: both report 2.13.0.  The row offers the reinstall,
 * and the hold sends the whole image. */
TEST_CASE(a_c6_that_runs_the_carried_version_is_offered_and_sent_it_again)
{
    fw_c6_feed_t f = ready_feed();
    f.known = true;
    f.running = k_carried;
    f.build = FW_C6_BUILD;
    f.radio_up = true;
    fw_c6_why_t why = FW_C6_WHY_NONE;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_BLOCKED);
    CHECK_EQ(why, FW_C6_WHY_RADIO);
    f.radio_up = false;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_REINSTALL);
    start(T0);
    CHECK_EQ(next(T0).act, FW_C6_ACT_LINK);
    CHECK(fw_c6_ota_answer(&g_o, g_o.gen, 0, true, k_carried));
    CHECK(fw_c6_ota_active(&g_o));
    CHECK_EQ(next(T0).act, FW_C6_ACT_BEGIN);
    CHECK(ok());
    write_all(T0);
    CHECK_EQ(g_o.done, g_o.total);
    CHECK_EQ(next(T0).act, FW_C6_ACT_END);
    CHECK(ok());
    CHECK_EQ(next(T0).act, FW_C6_ACT_ACTIVATE);
    CHECK(ok());
    CHECK_EQ(g_o.result, FW_C6_RES_UPDATED);
}

TEST_CASE(each_failing_call_ends_the_update_with_its_reason)
{
    /* LINK */
    start(T0);
    (void)next(T0);
    CHECK(fail(-1));
    CHECK_EQ(g_o.result, FW_C6_RES_NO_LINK);
    CHECK_EQ(g_o.failed_in, FW_C6_PH_LINK);
    CHECK_EQ(g_o.error, -1);
    /* BEGIN: the C6 takes no update over SDIO */
    start(T0);
    (void)next(T0);
    CHECK(ok());
    (void)next(T0);
    CHECK(fail(0x107));
    CHECK_EQ(g_o.result, FW_C6_RES_REFUSED);
    CHECK_EQ(g_o.failed_in, FW_C6_PH_BEGIN);
    /* END: the C6's check of the image */
    to_write(T0, true, k_26);
    write_all(T0);
    (void)next(T0);
    CHECK(fail(0x1503));
    CHECK_EQ(g_o.result, FW_C6_RES_VERIFY);
    CHECK_EQ(g_o.failed_in, FW_C6_PH_END);
    /* ACTIVATE */
    to_write(T0, true, k_26);
    write_all(T0);
    (void)next(T0);
    CHECK(ok());
    (void)next(T0);
    CHECK(fail(-2));
    CHECK_EQ(g_o.result, FW_C6_RES_ACTIVATE);
    CHECK_EQ(g_o.failed_in, FW_C6_PH_ACTIVATE);
}

TEST_CASE(a_failed_write_is_closed_and_never_activated)
{
    to_write(T0, true, k_26);
    (void)next(T0);
    CHECK(ok());
    const fw_c6_step_t w = next(T0);
    CHECK_EQ(w.offset, FW_C6_RUN_BYTES);
    CHECK(fail(-3));
    CHECK_EQ(g_o.phase, FW_C6_PH_CLOSE);
    CHECK_EQ(g_o.done, FW_C6_RUN_BYTES);
    CHECK_EQ(next(T0).act, FW_C6_ACT_CLOSE);
    /* The close's answer, OK or not, ends it as the write's failure. */
    CHECK(ok());
    CHECK_EQ(g_o.result, FW_C6_RES_WRITE);
    CHECK_EQ(g_o.failed_in, FW_C6_PH_WRITE);
    CHECK_EQ(g_o.error, -3);
    to_write(T0, true, k_26);
    (void)next(T0);
    CHECK(fail(-3));
    (void)next(T0);
    CHECK(fail(-4));
    CHECK_EQ(g_o.result, FW_C6_RES_WRITE);
}

/* Takes the update to @p ph at @p t0 with its step out at @p t0. */
static void to_phase(fw_c6_phase_t ph, uint32_t t0)
{
    if (ph == FW_C6_PH_LINK) {
        start(t0);
    } else if (ph == FW_C6_PH_BEGIN) {
        start(t0);
        (void)next(t0);
        CHECK(ok());
    } else {
        to_write(t0, true, k_26);
        if (ph == FW_C6_PH_END || ph == FW_C6_PH_ACTIVATE) {
            write_all(t0);
            if (ph == FW_C6_PH_ACTIVATE) {
                (void)next(t0);
                CHECK(ok());
            }
        } else if (ph == FW_C6_PH_CLOSE) {
            (void)next(t0);
            CHECK(fail(-3));
        }
    }
    CHECK_EQ(g_o.phase, ph);
    (void)next(t0);
}

static void limit_holds(fw_c6_phase_t ph, uint32_t t0)
{
    const uint32_t lim = fw_c6_ota_limit_ms(ph);
    CHECK(lim > 0u);
    to_phase(ph, t0);
    fw_c6_ota_tick(&g_o, t0 + lim - 1u);
    CHECK_EQ(g_o.phase, ph);
    CHECK(fw_c6_ota_active(&g_o));
    fw_c6_ota_tick(&g_o, t0 + lim);
    CHECK_EQ(g_o.phase, FW_C6_PH_ENDED);
    CHECK_EQ(g_o.result, ph == FW_C6_PH_CLOSE ? FW_C6_RES_WRITE
                                              : FW_C6_RES_NO_ANSWER);
    /* The late answer changes nothing. */
    CHECK(!ok());
    CHECK_EQ(g_o.phase, FW_C6_PH_ENDED);
}

static const fw_c6_phase_t k_steps[] = {
    FW_C6_PH_LINK, FW_C6_PH_BEGIN, FW_C6_PH_WRITE, FW_C6_PH_END,
    FW_C6_PH_ACTIVATE, FW_C6_PH_CLOSE,
};

TEST_CASE(every_step_ends_at_its_limit_and_not_a_millisecond_before)
{
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_LINK), 30000u);
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_BEGIN), 20000u);
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_WRITE), 10000u);
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_END), 10000u);
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_ACTIVATE), 10000u);
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_CLOSE), 10000u);
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_IDLE), 0u);
    CHECK_EQ(fw_c6_ota_limit_ms(FW_C6_PH_ENDED), 0u);
    /* A value past the last phase reads no limit, not the next word. */
    const unsigned past = (unsigned)FW_C6_PH_ENDED + 1u;
    fw_c6_phase_t odd;
    memcpy(&odd, &past, sizeof(odd));
    CHECK_EQ(fw_c6_ota_limit_ms(odd), 0u);
    for (size_t i = 0; i < sizeof(k_steps) / sizeof(k_steps[0]); ++i) {
        limit_holds(k_steps[i], T0);
    }
}

TEST_CASE(every_limit_holds_across_the_millisecond_wrap)
{
    for (size_t i = 0; i < sizeof(k_steps) / sizeof(k_steps[0]); ++i) {
        limit_holds(k_steps[i], WRAP_T0);
    }
}

TEST_CASE(the_limit_runs_from_when_the_step_went_out)
{
    start(T0);
    /* The step goes out 5s after the start: its 30s count from there. */
    (void)next(T0 + 5000u);
    fw_c6_ota_tick(&g_o, T0 + 5000u + FW_C6_LINK_MS - 1u);
    CHECK(fw_c6_ota_active(&g_o));
    fw_c6_ota_tick(&g_o, T0 + 5000u + FW_C6_LINK_MS);
    CHECK_EQ(g_o.result, FW_C6_RES_NO_ANSWER);
    /* No step out, no limit. */
    start(T0);
    fw_c6_ota_tick(&g_o, T0 + 10u * FW_C6_LINK_MS);
    CHECK(fw_c6_ota_active(&g_o));
}

TEST_CASE(an_answer_for_another_update_or_no_step_is_ignored)
{
    start(T0);
    const uint32_t first = g_o.gen;
    /* No step out yet. */
    CHECK(!ok());
    (void)next(T0);
    CHECK(!fw_c6_ota_answer(&g_o, first + 1u, 0, false, k_old));
    CHECK(!fw_c6_ota_answer(&g_o, first - 1u, 0, false, k_old));
    CHECK_EQ(g_o.phase, FW_C6_PH_LINK);
    /* An ended update's step answering late: the next update's gen moves
     * on, so its answer is not taken for the new one's. */
    fw_c6_ota_tick(&g_o, T0 + FW_C6_LINK_MS);
    CHECK(fw_c6_ota_start(&g_o, TOTAL, k_carried, T0));
    CHECK_EQ(g_o.gen, first + 1u);
    (void)next(T0);
    CHECK(!fw_c6_ota_answer(&g_o, first, 0, true, k_carried));
    CHECK_EQ(g_o.phase, FW_C6_PH_LINK);
    /* One step out at a time. */
    fw_c6_step_t s;
    CHECK(!fw_c6_ota_next(&g_o, T0, &s));
    CHECK(!fw_c6_ota_next(&g_o, T0, NULL));
}

TEST_CASE(a_start_while_one_runs_or_out_of_range_changes_nothing)
{
    start(T0);
    (void)next(T0);
    const uint32_t gen = g_o.gen;
    CHECK(!fw_c6_ota_start(&g_o, TOTAL, k_carried, T0));
    CHECK_EQ(g_o.gen, gen);
    CHECK(g_o.issued);
    fw_c6_ota_init(&g_o);
    CHECK(!fw_c6_ota_start(&g_o, 0u, k_carried, T0));
    CHECK(!fw_c6_ota_start(&g_o, FW_C6_SLOT_BYTES + 1u, k_carried, T0));
    CHECK(!fw_c6_ota_active(&g_o));
    CHECK(fw_c6_ota_start(&g_o, FW_C6_SLOT_BYTES, k_carried, T0));
    CHECK(!fw_c6_ota_active(NULL));
    CHECK_EQ(fw_c6_ota_percent(NULL), 0u);
}

TEST_CASE(the_last_write_is_the_rest_of_the_image)
{
    fw_c6_ota_init(&g_o);
    MUST(fw_c6_ota_start(&g_o, 1u, k_carried, T0));
    (void)next(T0);
    CHECK(ok());
    (void)next(T0);
    CHECK(ok());
    const fw_c6_step_t s = next(T0);
    CHECK_EQ(s.act, FW_C6_ACT_WRITE);
    CHECK_EQ(s.offset, 0u);
    CHECK_EQ(s.len, 1u);
    CHECK(ok());
    CHECK_EQ(g_o.phase, FW_C6_PH_END);
    /* An image of exactly one run. */
    fw_c6_ota_init(&g_o);
    MUST(fw_c6_ota_start(&g_o, FW_C6_RUN_BYTES, k_carried, T0));
    (void)next(T0);
    CHECK(ok());
    (void)next(T0);
    CHECK(ok());
    CHECK_EQ(next(T0).len, FW_C6_RUN_BYTES);
    CHECK(ok());
    CHECK_EQ(g_o.phase, FW_C6_PH_END);
}

TEST_CASE(a_step_carries_its_update_and_a_success_names_no_failed_phase)
{
    start(T0);
    const fw_c6_step_t l = next(T0);
    CHECK_EQ(l.gen, g_o.gen);
    CHECK(fw_c6_ota_answer(&g_o, l.gen, 0, true, k_26));
    (void)next(T0);
    CHECK(ok());
    write_all(T0);
    (void)next(T0);
    CHECK(ok());
    (void)next(T0);
    CHECK(ok());
    CHECK_EQ(g_o.result, FW_C6_RES_UPDATED);
    CHECK_EQ(g_o.failed_in, FW_C6_PH_IDLE);
}

TEST_CASE(an_image_one_byte_short_of_a_run_is_one_short_write)
{
    fw_c6_ota_init(&g_o);
    MUST(fw_c6_ota_start(&g_o, FW_C6_RUN_BYTES - 1u, k_carried, T0));
    (void)next(T0);
    CHECK(ok());
    (void)next(T0);
    CHECK(ok());
    CHECK_EQ(next(T0).len, FW_C6_RUN_BYTES - 1u);
    CHECK(ok());
    CHECK_EQ(g_o.phase, FW_C6_PH_END);
    /* One byte over a run: a full run, then one byte. */
    fw_c6_ota_init(&g_o);
    MUST(fw_c6_ota_start(&g_o, FW_C6_RUN_BYTES + 1u, k_carried, T0));
    (void)next(T0);
    CHECK(ok());
    (void)next(T0);
    CHECK(ok());
    CHECK_EQ(next(T0).len, FW_C6_RUN_BYTES);
    CHECK(ok());
    const fw_c6_step_t last = next(T0);
    CHECK_EQ(last.offset, FW_C6_RUN_BYTES);
    CHECK_EQ(last.len, 1u);
}

/* --------------------------------------------- the bench under the update */

TEST_CASE(arm_supply_on_prog5v_on_and_a_session_are_refused_while_busy)
{
    static const fw_c6_ask_t ons[] = { FW_C6_ASK_ARM, FW_C6_ASK_SUPPLY_ON,
                                       FW_C6_ASK_PROG5V_ON,
                                       FW_C6_ASK_SESSION };
    for (size_t i = 0; i < sizeof(ons) / sizeof(ons[0]); ++i) {
        CHECK(fw_c6_refuses(true, ons[i]));
        CHECK(!fw_c6_refuses(false, ons[i]));
    }
    /* What switches off or gives a port back is never refused. */
    CHECK(!fw_c6_refuses(true, FW_C6_ASK_OFF));
    CHECK(!fw_c6_refuses(false, FW_C6_ASK_OFF));
}

/* CLEANUP item 1: every other update refuses what the C6's refuses, and
 * never an OFF. */
TEST_CASE(every_update_refuses_supply_on_prog5v_on_and_a_session)
{
    static const fw_upd_t runs[] = { FW_UPD_C6, FW_UPD_IOMCU, FW_UPD_DIAL,
                                     FW_UPD_PNODE, FW_UPD_BAL };
    static const fw_c6_ask_t ons[] = { FW_C6_ASK_ARM, FW_C6_ASK_SUPPLY_ON,
                                       FW_C6_ASK_PROG5V_ON,
                                       FW_C6_ASK_SESSION };
    for (size_t r = 0; r < sizeof(runs) / sizeof(runs[0]); ++r) {
        for (size_t i = 0; i < sizeof(ons) / sizeof(ons[0]); ++i) {
            CHECK(fw_upd_refuses(runs[r], ons[i]));
            CHECK(!fw_upd_refuses(FW_UPD_NONE, ons[i]));
        }
        CHECK(!fw_upd_refuses(runs[r], FW_C6_ASK_OFF));
    }
    CHECK(!fw_upd_refuses(FW_UPD_NONE, FW_C6_ASK_OFF));
}

/* The refusal names the update that runs: the C6's first, then the
 * IOmcu's, then a device's; none when nothing runs. */
TEST_CASE(the_running_update_is_the_c6s_then_the_iomcus_then_a_devices)
{
    CHECK_EQ(fw_upd_running(false, false, FW_UPD_NONE), FW_UPD_NONE);
    CHECK_EQ(fw_upd_running(true, false, FW_UPD_NONE), FW_UPD_C6);
    CHECK_EQ(fw_upd_running(false, true, FW_UPD_NONE), FW_UPD_IOMCU);
    CHECK_EQ(fw_upd_running(false, false, FW_UPD_DIAL), FW_UPD_DIAL);
    CHECK_EQ(fw_upd_running(false, false, FW_UPD_PNODE), FW_UPD_PNODE);
    CHECK_EQ(fw_upd_running(false, false, FW_UPD_BAL), FW_UPD_BAL);
    CHECK_EQ(fw_upd_running(true, true, FW_UPD_BAL), FW_UPD_C6);
    CHECK_EQ(fw_upd_running(false, true, FW_UPD_DIAL), FW_UPD_IOMCU);
    /* A device slot that names no device is none. */
    CHECK_EQ(fw_upd_running(false, false, FW_UPD_C6), FW_UPD_NONE);
    CHECK_EQ(fw_upd_running(false, false, FW_UPD_IOMCU), FW_UPD_NONE);
    CHECK_EQ(fw_upd_running(false, false, (fw_upd_t)99), FW_UPD_NONE);
}

/* R08-6: from a success to the restart the C6 still reports the version it
 * ran before; the row must not offer the hold again. */
TEST_CASE(the_row_is_blocked_from_a_success_to_the_restart)
{
    fw_c6_feed_t f = ready_feed();
    f.known = true;
    f.running = k_old;
    fw_c6_why_t why = FW_C6_WHY_NONE;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    fw_c6_restart_t r;
    memset(&r, 0, sizeof(r));
    CHECK(!fw_c6_restart_pending(&r));
    CHECK(!fw_c6_restart_pending(NULL));
    fw_c6_restart_due(&r, 1000u);
    f.restarting = fw_c6_restart_pending(&r);
    CHECK(f.restarting);
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_BLOCKED);
    /* Its own reason: the restart waits for the bench, not for an answer
     * of the C6 (FW_C6_WHY_ENDING). */
    CHECK_EQ(why, FW_C6_WHY_RESTART);
    CHECK_EQ(fw_c6_row(&f, NULL), FW_C6_ROW_BLOCKED);
    /* The same on the carried version: no reinstall either. */
    f.running = k_carried;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_BLOCKED);
    /* An update running and a bad image still come first. */
    f.updating = true;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_UPDATING);
}

/* D3: no update starts while a programmer holds a port. */
TEST_CASE(a_programmer_on_a_port_blocks_the_update)
{
    fw_c6_feed_t f = ready_feed();
    fw_c6_why_t why = FW_C6_WHY_NONE;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_READY);
    f.prog = true;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_BLOCKED);
    CHECK_EQ(why, FW_C6_WHY_PROG);
    /* The reinstall the same. */
    f.known = true;
    f.running = k_carried;
    f.build = FW_C6_BUILD;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_BLOCKED);
    CHECK_EQ(why, FW_C6_WHY_PROG);
    f.prog = false;
    CHECK_EQ(fw_c6_row(&f, &why), FW_C6_ROW_REINSTALL);
}

TEST_CASE(a_claimed_start_counts_as_a_held_port_for_2000ms_or_until_taken)
{
    fw_c6_prog_t c;
    memset(&c, 0, sizeof(c));
    CHECK(!fw_c6_prog_open(&c, false, 0u));
    CHECK(fw_c6_prog_open(&c, true, 0u));
    CHECK(!fw_c6_prog_open(&c, false, 1u));
    /* Claimed: held before the link's status says so. */
    const uint32_t t0 = 0xFFFFFFFFu - 500u;    /* across the wrap */
    fw_c6_prog_claim(&c, t0);
    CHECK(fw_c6_prog_open(&c, false, t0));
    CHECK(fw_c6_prog_open(&c, false, t0 + FW_C6_PROG_CLAIM_MS - 1u));
    CHECK(!fw_c6_prog_open(&c, false, t0 + FW_C6_PROG_CLAIM_MS));
    /* Run out: an earlier clock does not bring it back. */
    CHECK(!fw_c6_prog_open(&c, false, t0 + 1u));
    /* The port reads taken: the status decides alone from there. */
    fw_c6_prog_claim(&c, 100u);
    CHECK(fw_c6_prog_open(&c, true, 105u));
    CHECK(!fw_c6_prog_open(&c, false, 110u));
    /* A refused start gives the claim back at once. */
    fw_c6_prog_claim(&c, 200u);
    fw_c6_prog_release(&c);
    CHECK(!fw_c6_prog_open(&c, false, 200u));
    CHECK(FW_C6_PROG_CLAIM_MS > 1000u);        /* LINK_HOST_TIMEOUT_MS */
}

/*
 * A session's start on the control task against the update's hold on the
 * render side, in every order of their four steps.  Each side publishes its
 * flag (P) and then reads the other's (R): control Pc Rc, render Pr Rr.
 * The side that reads before the other published starts; of two that both
 * published, the first to read is refused and withdraws.  Never do both
 * start, in any order.
 */
TEST_CASE(a_session_start_and_an_update_start_never_both_pass)
{
    /* The six interleavings that keep each side's P before its R:
     * 'c' a control step, 'r' a render step. */
    static const char *const orders[] = { "ccrr", "crcr", "crrc",
                                          "rccr", "rcrc", "rrcc" };
    unsigned session_won = 0u, update_won = 0u;
    for (size_t i = 0; i < sizeof(orders) / sizeof(orders[0]); ++i) {
        bool busy = false;            /* render's flag: panel_c6_busy() */
        bool open = false;            /* control's flag: s_prog_open    */
        fw_c6_prog_t claim;
        memset(&claim, 0, sizeof(claim));
        unsigned cs = 0u, rs = 0u;
        bool session = false, update = false;
        for (const char *p = orders[i]; *p != '\0'; ++p) {
            if (*p == 'c' && cs++ == 0u) {
                fw_c6_prog_claim(&claim, 10u);
                open = fw_c6_prog_open(&claim, false, 10u);
            } else if (*p == 'c') {
                session = !fw_c6_refuses(busy, FW_C6_ASK_SESSION);
                if (!session) {
                    fw_c6_prog_release(&claim);
                    open = fw_c6_prog_open(&claim, false, 10u);
                }
            } else if (rs++ == 0u) {
                busy = true;
            } else {
                fw_c6_feed_t f = ready_feed();
                f.prog = open;
                update = fw_c6_row(&f, NULL) == FW_C6_ROW_READY;
                busy = update;
            }
        }
        CHECK(!(session && update));
        session_won += session ? 1u : 0u;
        update_won += update ? 1u : 0u;
    }
    /* The session in the orders where the control task reads last or
     * before the render side publishes (ccrr, crrc, rcrc); the update in
     * the other three. */
    CHECK_EQ(session_won, 3u);
    CHECK_EQ(update_won, 3u);
    /* And with the flag left up after a refusal, as the firmware leaves
     * s_prog_open until its next look: both refused, never both started. */
    bool busy = true;                       /* render published        */
    fw_c6_prog_t claim;
    fw_c6_prog_claim(&claim, 10u);          /* control published       */
    const bool open = true;
    CHECK(fw_c6_refuses(busy, FW_C6_ASK_SESSION));
    fw_c6_feed_t f = ready_feed();
    f.prog = open;
    CHECK_EQ(fw_c6_row(&f, NULL), FW_C6_ROW_BLOCKED);
}

TEST_CASE(a_quiet_bench_gets_the_note_at_once_and_the_restart_after_3000ms)
{
    fw_c6_restart_t r;
    memset(&r, 0, sizeof(r));
    CHECK_EQ(fw_c6_restart_step(&r, true, 0u), FW_C6_RST_IDLE);
    CHECK_EQ(fw_c6_restart_step(&r, false, 0u), FW_C6_RST_IDLE);
    const uint32_t t0 = 50000u;
    fw_c6_restart_due(&r, t0);
    CHECK_EQ(fw_c6_restart_step(&r, true, t0), FW_C6_RST_NOTE);
    /* The note once; then the alert shows. */
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 + 16u), FW_C6_RST_SHOWING);
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 + FW_C6_RESTART_MS - 1u),
             FW_C6_RST_SHOWING);
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 + FW_C6_RESTART_MS),
             FW_C6_RST_GO);
    CHECK(fw_c6_restart_pending(&r));
}

/* R10-1, R08-1: the supply on at the update's end.  No note and no restart
 * until the bench is quiet. */
TEST_CASE(the_note_and_the_restart_wait_for_a_quiet_bench)
{
    fw_c6_restart_t r;
    const uint32_t t0 = 7000u;
    fw_c6_restart_due(&r, t0);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0), FW_C6_RST_TELL);
    for (uint32_t t = t0 + 16u; t < t0 + 20000u; t += 16u) {
        CHECK_EQ(fw_c6_restart_step(&r, false, t), FW_C6_RST_WAITING);
    }
    /* Quiet at last, long past 3000ms: the note first, the restart in the
     * next quiet frame. */
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 + 20000u), FW_C6_RST_NOTE);
    /* A frame that is not quiet between the two holds the restart. */
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + 20016u), FW_C6_RST_WAITING);
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 + 20032u), FW_C6_RST_GO);
}

TEST_CASE(a_bench_that_stops_being_quiet_inside_the_3000ms_holds_the_restart)
{
    fw_c6_restart_t r;
    const uint32_t t0 = 100u;
    fw_c6_restart_due(&r, t0);
    CHECK_EQ(fw_c6_restart_step(&r, true, t0), FW_C6_RST_NOTE);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + 1000u), FW_C6_RST_TELL);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + FW_C6_RESTART_MS),
             FW_C6_RST_WAITING);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + 2u * FW_C6_RESTART_MS),
             FW_C6_RST_WAITING);
    /* The note is not asked for twice. */
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 + 2u * FW_C6_RESTART_MS + 16u),
             FW_C6_RST_GO);
}

TEST_CASE(the_waiting_alert_is_posted_once_and_again_every_30000ms)
{
    fw_c6_restart_t r;
    const uint32_t t0 = 0u;
    fw_c6_restart_due(&r, t0);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0), FW_C6_RST_TELL);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + FW_C6_RESTART_TELL_MS - 1u),
             FW_C6_RST_WAITING);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + FW_C6_RESTART_TELL_MS),
             FW_C6_RST_TELL);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + FW_C6_RESTART_TELL_MS + 1u),
             FW_C6_RST_WAITING);
    CHECK_EQ(fw_c6_restart_step(&r, false,
                                t0 + 2u * FW_C6_RESTART_TELL_MS - 1u),
             FW_C6_RST_WAITING);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + 2u * FW_C6_RESTART_TELL_MS),
             FW_C6_RST_TELL);
}

TEST_CASE(the_restart_wait_holds_across_the_millisecond_wrap)
{
    fw_c6_restart_t r;
    const uint32_t t0 = 0xFFFFFFFFu - 1000u;
    fw_c6_restart_due(&r, t0);
    CHECK_EQ(fw_c6_restart_step(&r, true, t0), FW_C6_RST_NOTE);
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 + FW_C6_RESTART_MS - 1u),
             FW_C6_RST_SHOWING);
    CHECK_EQ(fw_c6_restart_step(&r, false, t0 + FW_C6_RESTART_MS),
             FW_C6_RST_TELL);
    /* 3000ms once passed stay passed, whatever the clock reads later. */
    CHECK_EQ(fw_c6_restart_step(&r, true, t0 - 5u), FW_C6_RST_GO);
}

/* ------------------------------------------- the build and the link fail */

TEST_CASE(only_a_reported_version_with_this_build_is_this_build)
{
    CHECK(fw_c6_build_ok(true, FW_C6_BUILD));
    CHECK(!fw_c6_build_ok(false, FW_C6_BUILD));
    CHECK(!fw_c6_build_ok(true, -1));
    CHECK(!fw_c6_build_ok(true, 0));
    CHECK(!fw_c6_build_ok(true, FW_C6_BUILD - 1));
    CHECK(!fw_c6_build_ok(true, FW_C6_BUILD + 1));
    CHECK(FW_C6_BUILD >= 1);
}

/* A failure at Bluetooth's start (Wi-Fi not up yet) in a normal start gets
 * the one retry; the retry's own failure, and any failure after Wi-Fi came
 * up, holds the C6 as before. */
TEST_CASE(one_retry_before_wifi_and_never_a_second)
{
    CHECK_EQ(fw_c6_on_link_fail(FW_C6_BOOT_NORMAL, false), FW_C6_FAIL_RETRY);
    CHECK_EQ(fw_c6_on_link_fail(FW_C6_BOOT_NORMAL, true), FW_C6_FAIL_HOLD);
    CHECK_EQ(fw_c6_on_link_fail(FW_C6_BOOT_RETRY, false), FW_C6_FAIL_HOLD);
    CHECK_EQ(fw_c6_on_link_fail(FW_C6_BOOT_RETRY, true), FW_C6_FAIL_HOLD);
}

/* The mark: a retry start only after a software restart with the mark
 * set; read once, so the start after it is normal again and gets its own
 * retry. */
TEST_CASE(the_mark_makes_one_retry_start_and_clears_itself)
{
    fw_c6_mark_t m;
    memset(&m, 0, sizeof(m));
    CHECK_EQ(fw_c6_mark_take(&m, true), FW_C6_BOOT_NORMAL);
    fw_c6_mark_set(&m);
    CHECK_EQ(fw_c6_mark_take(&m, true), FW_C6_BOOT_RETRY);
    /* The retry start fails again: held, no second mark; the next start
     * is normal. */
    CHECK_EQ(fw_c6_on_link_fail(FW_C6_BOOT_RETRY, false), FW_C6_FAIL_HOLD);
    CHECK_EQ(fw_c6_mark_take(&m, true), FW_C6_BOOT_NORMAL);
    /* That normal start fails at Bluetooth's start: its own retry. */
    CHECK_EQ(fw_c6_on_link_fail(FW_C6_BOOT_NORMAL, false), FW_C6_FAIL_RETRY);
    fw_c6_mark_set(&m);
    CHECK_EQ(fw_c6_mark_take(&m, true), FW_C6_BOOT_RETRY);
}

TEST_CASE(a_power_up_or_a_crash_never_reads_the_mark_as_set)
{
    fw_c6_mark_t m;
    fw_c6_mark_set(&m);
    /* A power-up, a watchdog or a panic: not a software restart. */
    CHECK_EQ(fw_c6_mark_take(&m, false), FW_C6_BOOT_NORMAL);
    CHECK_EQ(m.magic, 0u);
    /* Cells that came up with the magic but not its complement. */
    m.magic = FW_C6_MARK_MAGIC;
    m.check = 0u;
    CHECK_EQ(fw_c6_mark_take(&m, true), FW_C6_BOOT_NORMAL);
    m.magic = 0xFFFFFFFFu;
    m.check = 0xFFFFFFFFu;
    CHECK_EQ(fw_c6_mark_take(&m, true), FW_C6_BOOT_NORMAL);
    m.magic = FW_C6_MARK_MAGIC;
    m.check = FW_C6_MARK_MAGIC;
    CHECK_EQ(fw_c6_mark_take(&m, true), FW_C6_BOOT_NORMAL);
}

/* The tester's 0.24.1-rc2 panel: the card's start found 608 bytes in one
 * block.  Under FW_C6_LINK_RAM_MIN a failed start is NOT ENOUGH INTERNAL
 * RAM, at it and over NO ANSWER; a failure after the start is LOST. */
TEST_CASE(a_failed_start_without_dma_ram_is_no_ram)
{
    CHECK_EQ(fw_c6_link_judge(true, 608u), FW_C6_LINK_NO_RAM);
    CHECK_EQ(fw_c6_link_judge(true, 0u), FW_C6_LINK_NO_RAM);
    CHECK_EQ(fw_c6_link_judge(true, FW_C6_LINK_RAM_MIN - 1u),
             FW_C6_LINK_NO_RAM);
    CHECK_EQ(fw_c6_link_judge(true, FW_C6_LINK_RAM_MIN),
             FW_C6_LINK_NO_ANSWER);
    CHECK_EQ(fw_c6_link_judge(true, 200000u), FW_C6_LINK_NO_ANSWER);
    CHECK_EQ(fw_c6_link_judge(false, 0u), FW_C6_LINK_LOST);
    CHECK_EQ(fw_c6_link_judge(false, 200000u), FW_C6_LINK_LOST);
    /* The bar holds the card's 512-byte buffer and two packet buffers. */
    CHECK(FW_C6_LINK_RAM_MIN >= 512u + 2u * 1600u);
}

/* The retry restart waits for every blocker on its own, in the order of
 * fw_c6_busy_t, and goes only with none; NULL never restarts. */
TEST_CASE(the_retry_restart_waits_for_every_update_write_and_session)
{
    fw_c6_bench_t b;
    memset(&b, 0, sizeof(b));
    CHECK_EQ(fw_c6_bench_busy(&b), FW_C6_BUSY_NONE);
    CHECK_EQ(fw_c6_bench_busy(NULL), FW_C6_BUSY_ARMED);
    bool *const field[] = {
        &b.armed, &b.supply, &b.c6_update, &b.iomcu_update, &b.install,
        &b.device, &b.image, &b.programmer, &b.log_run, &b.card,
        &b.drawing, &b.backup, &b.printing,
    };
    const fw_c6_busy_t want[] = {
        FW_C6_BUSY_ARMED, FW_C6_BUSY_SUPPLY, FW_C6_BUSY_C6_UPDATE,
        FW_C6_BUSY_IOMCU_UPDATE, FW_C6_BUSY_INSTALL, FW_C6_BUSY_DEVICE,
        FW_C6_BUSY_IMAGE, FW_C6_BUSY_PROGRAMMER, FW_C6_BUSY_LOG_RUN,
        FW_C6_BUSY_CARD, FW_C6_BUSY_DRAWING, FW_C6_BUSY_BACKUP,
        FW_C6_BUSY_PRINTING,
    };
    const size_t n = sizeof(field) / sizeof(field[0]);
    CHECK_EQ(n, sizeof(want) / sizeof(want[0]));
    CHECK_EQ((unsigned)n, (unsigned)FW_C6_BUSY_PRINTING);
    for (size_t i = 0; i < n; ++i) {
        memset(&b, 0, sizeof(b));
        *field[i] = true;
        CHECK_EQ(fw_c6_bench_busy(&b), want[i]);
        /* With every later blocker on as well, this one is named. */
        for (size_t j = i; j < n; ++j) {
            *field[j] = true;
        }
        CHECK_EQ(fw_c6_bench_busy(&b), want[i]);
    }
    /* An IOmcu update under the restart's wait (the review's case): the
     * restart step sees a bench that is not quiet past 3000ms. */
    fw_c6_restart_t r;
    fw_c6_restart_due(&r, 0u);
    memset(&b, 0, sizeof(b));
    b.iomcu_update = true;
    for (uint32_t t = 0u; t <= 10000u; t += 500u) {
        const fw_c6_rst_t s =
            fw_c6_restart_step(&r, fw_c6_bench_busy(&b) == FW_C6_BUSY_NONE,
                               t);
        CHECK(s != FW_C6_RST_GO);
    }
    b.iomcu_update = false;
    (void)fw_c6_restart_step(&r, fw_c6_bench_busy(&b) == FW_C6_BUSY_NONE,
                             10500u);
    CHECK_EQ(fw_c6_restart_step(&r, fw_c6_bench_busy(&b) == FW_C6_BUSY_NONE,
                                11000u),
             FW_C6_RST_GO);
}

int main(void)
{
    g_img = malloc(FW_C6_SLOT_BYTES + 64u);
    REQUIRE_ALLOC(g_img);
    RUN(the_c6_image_passes_and_says_its_version);
    RUN(a_panel_image_is_no_c6_image);
    RUN(no_image_and_a_damaged_one_are_refused);
    RUN(the_c6_slot_is_the_limit_to_the_byte);
    RUN(a_c6_that_reports_no_version_is_offered_the_update);
    RUN(the_row_names_the_first_reason_in_order);
    RUN(image_update_and_link_come_before_the_bench_the_reinstall_after);
    RUN(an_old_c6_is_updated_without_the_activate_call);
    RUN(a_c6_from_2_6_0_is_activated_after_its_check);
    RUN(a_c6_that_runs_the_carried_version_is_offered_and_sent_it_again);
    RUN(each_failing_call_ends_the_update_with_its_reason);
    RUN(a_failed_write_is_closed_and_never_activated);
    RUN(every_step_ends_at_its_limit_and_not_a_millisecond_before);
    RUN(every_limit_holds_across_the_millisecond_wrap);
    RUN(the_limit_runs_from_when_the_step_went_out);
    RUN(an_answer_for_another_update_or_no_step_is_ignored);
    RUN(a_start_while_one_runs_or_out_of_range_changes_nothing);
    RUN(the_last_write_is_the_rest_of_the_image);
    RUN(a_step_carries_its_update_and_a_success_names_no_failed_phase);
    RUN(an_image_one_byte_short_of_a_run_is_one_short_write);
    RUN(arm_supply_on_prog5v_on_and_a_session_are_refused_while_busy);
    RUN(the_row_is_blocked_from_a_success_to_the_restart);
    RUN(a_programmer_on_a_port_blocks_the_update);
    RUN(a_claimed_start_counts_as_a_held_port_for_2000ms_or_until_taken);
    RUN(a_session_start_and_an_update_start_never_both_pass);
    RUN(a_quiet_bench_gets_the_note_at_once_and_the_restart_after_3000ms);
    RUN(the_note_and_the_restart_wait_for_a_quiet_bench);
    RUN(a_bench_that_stops_being_quiet_inside_the_3000ms_holds_the_restart);
    RUN(the_waiting_alert_is_posted_once_and_again_every_30000ms);
    RUN(the_restart_wait_holds_across_the_millisecond_wrap);
    RUN(every_update_refuses_supply_on_prog5v_on_and_a_session);
    RUN(only_a_reported_version_with_this_build_is_this_build);
    RUN(a_failed_start_without_dma_ram_is_no_ram);
    RUN(the_retry_restart_waits_for_every_update_write_and_session);
    RUN(one_retry_before_wifi_and_never_a_second);
    RUN(the_mark_makes_one_retry_start_and_clears_itself);
    RUN(a_power_up_or_a_crash_never_reads_the_mark_as_set);
    RUN(the_running_update_is_the_c6s_then_the_iomcus_then_a_devices);
    free(g_img);
    return test_summary("fw_c6");
}
