/**
 * @file
 * @brief The bring-up diagnosis: each fault is constructed here rather than
 *         waited for on a bench.
 *
 * The property that matters is the order.  A broken link shows several
 * symptoms at the same time (a silent one also times out on every poll), and
 * the module names the cause rather than the loudest consequence.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "link_bringup.h"
#include "link_can.h"
#include "link_dev.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_status.h"
#include "link_version.h"

/* A link that is working: a hundred polls, a hundred replies, both ends
 * agreeing, and the protocol this tree speaks. */
static link_bringup_t healthy(void)
{
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    b.polls = 100;
    b.replies = 100;
    b.have_status = true;
    b.dev_frames = 100;
    b.have_identity = true;
    b.proto_major = LINK_PROTOCOL_MAJOR;
    b.proto_minor = LINK_PROTOCOL_MINOR;
    return b;
}

TEST_CASE(a_working_link_is_reported_as_working)
{
    const link_bringup_t b = healthy();
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_OK);
    CHECK_STR_EQ(link_diag_text(LINK_DIAG_OK), "link healthy");
}

/* No verdict before 4 polls have been made. */
TEST_CASE(nothing_is_concluded_before_enough_has_been_asked)
{
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    for (uint32_t n = 0; n < 4; ++n) {
        b.polls = n;
        b.replies = 0;
        if (link_bringup_diagnose(&b) != LINK_DIAG_OK) {
            T_FAIL("a verdict after only %u polls", n);
        }
    }
    b.polls = 4;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_SILENT);
}

/*
 * The headline case, and the one whose ordering matters most: a silent link
 * times out on every poll, so timeouts are the loudest number in the struct
 * and the least useful thing to report.
 */
TEST_CASE(silence_is_reported_as_silence_and_not_as_timeouts)
{
    link_bringup_t b = healthy();
    b.replies = 0;
    b.timeouts = 100;
    b.have_status = false;   /* a status read cannot have succeeded either */
    b.have_identity = false;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_SILENT);
    CHECK_STR_EQ(link_diag_text(LINK_DIAG_SILENT), "no reply to any poll");
    CHECK(link_diag_hint(LINK_DIAG_SILENT)[0] != '\0');
}

/*
 * The diagnosis only both ends together can make.  The IOmcu decoded
 * every request; the panel heard no answers.  Nothing in the panel's own
 * counters distinguishes this from a dead IOmcu, and the two want
 * completely different things done about them.
 */
TEST_CASE(requests_landing_without_answers_is_the_return_path)
{
    link_bringup_t b = healthy();
    b.replies = 2;          /* almost nothing came back ... */
    b.dev_frames = 100;     /* ... but every request was decoded */
    b.timeouts = 98;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_REPLIES_LOST);
    CHECK(link_diag_hint(LINK_DIAG_REPLIES_LOST)[0] != '\0');

    /* Without the IOmcu's status the same panel counters are an
     * intermittent link, not a return-path fault. */
    b.have_status = false;
    CHECK(link_bringup_diagnose(&b) != LINK_DIAG_REPLIES_LOST);
}

/* An IOmcu that decoded nothing either is not a return-path fault --
 * that is a link that is down in both directions. */
TEST_CASE(neither_end_hearing_anything_is_not_a_return_path_fault)
{
    link_bringup_t b = healthy();
    b.replies = 0;
    b.dev_frames = 0;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_SILENT);
}

/*
 * The partial case: when the IOmcu misses requests too, the outbound
 * direction is failing and the return path is not the fault.  Reported as
 * intermittent (both directions working sometimes).
 */
TEST_CASE(both_directions_falling_short_is_not_the_return_path)
{
    link_bringup_t b = healthy();
    b.replies = 60;
    b.dev_frames = 62;   /* the far end is not hearing the requests either */
    b.timeouts = 40;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_INTERMITTENT);

    /* The distinguishing fact is the far end's count and nothing else: with
     * the requests all landing, the identical panel-side numbers mean the
     * return path. */
    b.dev_frames = 100;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_REPLIES_LOST);
}

TEST_CASE(a_protocol_skew_outranks_the_symptoms_it_causes)
{
    link_bringup_t b = healthy();
    b.proto_major = (uint16_t)(LINK_PROTOCOL_MAJOR + 1);
    /* A skew produces corruption and staleness as side effects; the skew is
     * still what wants fixing. */
    b.rx_crc_errors = 40;
    b.mismatches = 12;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_PROTOCOL_MISMATCH);

    /* A minor difference is compatible by construction and is not a fault. */
    b.proto_major = LINK_PROTOCOL_MAJOR;
    b.proto_minor = (uint16_t)(LINK_PROTOCOL_MINOR + 7);
    b.rx_crc_errors = 0;
    b.mismatches = 0;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_OK);
}

TEST_CASE(corruption_is_seen_from_whichever_end_sees_it)
{
    link_bringup_t b = healthy();
    b.rx_crc_errors = 3;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_CORRUPT);

    /* And the other direction: the requests are arriving corrupt, which the
     * panel can only learn by asking. */
    b = healthy();
    b.dev_crc_errors = 3;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_CORRUPT);
}

TEST_CASE(late_answers_are_reported_as_late_rather_than_as_loss)
{
    link_bringup_t b = healthy();
    b.mismatches = 5;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_STALE);
    CHECK(link_diag_hint(LINK_DIAG_STALE)[0] != '\0');
}

/* A link that mostly works is a different report from one that does not, and
 * the boundary is where the difference stops being one dropped frame. */
TEST_CASE(an_occasional_drop_is_intermittent_and_not_a_fault)
{
    link_bringup_t b = healthy();
    b.replies = 96;              /* 4% lost */
    b.dev_frames = 100;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_OK);

    b.replies = 80;              /* 20% lost, with the requests landing */
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_REPLIES_LOST);

    /* The same loss with no word from the far end is only intermittent. */
    b.have_status = false;
    CHECK_EQ(link_bringup_diagnose(&b), LINK_DIAG_INTERMITTENT);
}

/* ---------------------------------------------------------- report window */

/*
 * The panel reports every 60s while the link is up.  A burst of late answers
 * at an IOmcu drop is the verdict of the window that holds it; the next
 * window, clean, is healthy again.
 */
TEST_CASE(a_clean_window_after_a_burst_of_late_answers_is_healthy)
{
    link_bringup_t first = healthy();
    first.mismatches = 7;            /* the drop's late answers */
    link_bringup_t w;
    link_bringup_window(&first, NULL, &w);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_STALE);

    /* 60s later at 20Hz: 1200 more polls, every one answered, none late. */
    link_bringup_t second = first;
    second.polls      += 1200u;
    second.replies    += 1200u;
    second.dev_frames += 1200u;
    link_bringup_window(&second, &first, &w);
    CHECK_EQ(w.polls, 1200u);
    CHECK_EQ(w.mismatches, 0u);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_OK);
    /* The totals still hold the burst. */
    CHECK_EQ(link_bringup_diagnose(&second), LINK_DIAG_STALE);
}

TEST_CASE(a_burst_inside_the_window_is_stale)
{
    const link_bringup_t prev = healthy();
    link_bringup_t now = prev;
    now.polls      += 1200u;
    now.replies    += 1190u;
    now.timeouts   += 10u;
    now.mismatches += 3u;
    now.dev_frames += 1200u;
    link_bringup_t w;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(w.mismatches, 3u);
    CHECK_EQ(w.timeouts, 10u);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_STALE);
}

/*
 * The IOmcu's CAN error counters are levels: one that reads the same at
 * two reports, errors and good frames balancing, still says corrupt.
 */
TEST_CASE(the_iomcu_error_counters_are_levels_not_counts)
{
    link_bringup_t prev = healthy();
    prev.polls          = 5000u;
    prev.replies        = 5000u;
    prev.dev_frames     = 5000u;
    prev.dev_crc_errors = 40u;
    prev.dev_resyncs    = 12u;

    link_bringup_t now = prev;
    now.polls      = 6200u;
    now.replies    = 6200u;
    now.dev_frames = 6200u;
    link_bringup_t w;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(w.dev_crc_errors, 40u);
    CHECK_EQ(w.dev_resyncs, 12u);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_CORRUPT);

    /* Good frames brought the level to 0: healthy again. */
    now.dev_crc_errors = 0u;
    now.dev_resyncs    = 0u;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_OK);
}

/*
 * An IOmcu that restarted counts from 0 again.  Its counters below the
 * previous report's are the window's counts, not a wrap to 4 billion.
 */
TEST_CASE(an_iomcu_that_restarted_counts_from_its_new_values)
{
    link_bringup_t prev = healthy();
    prev.polls          = 5000u;
    prev.replies        = 5000u;
    prev.dev_frames     = 5000u;
    prev.dev_crc_errors = 9u;
    prev.dev_resyncs    = 4u;
    prev.have_refused   = true;
    prev.dev_refused    = 2u;

    link_bringup_t now = prev;
    now.polls          = 6200u;
    now.replies        = 6200u;
    now.dev_frames     = 1180u;   /* restarted inside the window */
    now.dev_crc_errors = 1u;
    now.dev_resyncs    = 0u;
    now.dev_refused    = 0u;
    link_bringup_t w;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(w.polls, 1200u);
    CHECK_EQ(w.dev_frames, 1180u);
    CHECK_EQ(w.dev_crc_errors, 1u);   /* a level: taken as it is */
    CHECK_EQ(w.dev_resyncs, 0u);
    CHECK_EQ(w.dev_refused, 0u);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_CORRUPT);

    /* The panel's own counters are treated the same way. */
    now.polls = 10u;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(w.polls, 10u);
}

/*
 * Answers recovered by their repeat are counted in the window and are no
 * fault: every poll was answered.  Retried counts wrap like the others.
 */
TEST_CASE(answers_recovered_by_a_repeat_are_counted_and_are_no_fault)
{
    link_bringup_t prev = healthy();
    prev.polls   = 5000u;
    prev.replies = 5000u;
    prev.dev_frames = 5000u;
    prev.retried = 0xFFFFFFFEu;

    link_bringup_t now = prev;
    now.polls      = 6200u;
    now.replies    = 6200u;
    now.dev_frames = 6203u;   /* the three repeats are frames there */
    now.retried    = 1u;      /* three more, across 2^32 */
    link_bringup_t w;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(w.retried, 1u);  /* a counter that went back counts from 0 */
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_OK);

    now.retried = 0xFFFFFFFFu;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(w.retried, 1u);
    CHECK_EQ(w.timeouts, 0u);
}

/* The first report has no previous one: its window is the whole run, the
 * same as a previous report of all zeros. */
TEST_CASE(the_first_window_is_everything_so_far)
{
    link_bringup_t now = healthy();
    now.mismatches = 2u;
    now.timeouts   = 1u;
    link_bringup_t zero;
    memset(&zero, 0, sizeof(zero));
    link_bringup_t a;
    link_bringup_t b;
    link_bringup_window(&now, NULL, &a);
    link_bringup_window(&now, &zero, &b);
    const link_bringup_t *const got[] = { &a, &b };
    for (size_t i = 0; i < 2u; ++i) {
        CHECK_EQ(got[i]->polls, now.polls);
        CHECK_EQ(got[i]->replies, now.replies);
        CHECK_EQ(got[i]->timeouts, 1u);
        CHECK_EQ(got[i]->mismatches, 2u);
        CHECK_EQ(got[i]->dev_frames, now.dev_frames);
        CHECK_EQ(link_bringup_diagnose(got[i]), LINK_DIAG_STALE);
    }
}

/* Identity, the status flags and the round trip are this report's, not a
 * difference. */
TEST_CASE(the_window_keeps_identity_flags_and_round_trip_of_now)
{
    link_bringup_t prev;
    memset(&prev, 0, sizeof(prev));
    prev.polls = 100u;
    link_bringup_add_rtt(&prev, 500u);

    link_bringup_t now = healthy();
    now.polls       = 300u;
    now.replies     = 300u;
    now.have_refused = true;
    now.proto_major = (uint16_t)(LINK_PROTOCOL_MAJOR + 1u);
    link_bringup_add_rtt(&now, 600u);
    link_bringup_add_rtt(&now, 800u);

    link_bringup_t w;
    link_bringup_window(&now, &prev, &w);
    CHECK(w.have_status);
    CHECK(w.have_refused);
    CHECK(w.have_identity);
    CHECK_EQ(w.proto_major, now.proto_major);
    CHECK_EQ(w.proto_minor, now.proto_minor);
    CHECK_EQ(w.rt_samples, 2u);
    CHECK_EQ(w.rt_min_us, 600u);
    CHECK_EQ(w.rt_max_us, 800u);
    CHECK_EQ(w.rt_mean_us, now.rt_mean_us);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_PROTOCOL_MISMATCH);

    /* The output may be the snapshot itself. */
    link_bringup_window(&now, &prev, &now);
    CHECK_EQ(now.polls, 200u);
}

/*
 * The 4-poll floor applies to the window.  A link that is down is probed
 * about once a second, so a 5s window holds 4 or 5 polls: silent at 4,
 * no verdict at 3.
 */
TEST_CASE(a_window_of_under_four_polls_draws_no_conclusion)
{
    link_bringup_t prev = healthy();
    link_bringup_t now  = prev;
    now.polls    += 3u;
    now.timeouts += 3u;
    link_bringup_t w;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(w.replies, 0u);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_OK);

    now.polls    += 1u;
    now.timeouts += 1u;
    link_bringup_window(&now, &prev, &w);
    CHECK_EQ(link_bringup_diagnose(&w), LINK_DIAG_SILENT);
}

TEST_CASE(a_window_without_a_snapshot_is_refused)
{
    link_bringup_t out = healthy();
    link_bringup_window(NULL, NULL, &out);
    CHECK_EQ(out.polls, 100u);
    const link_bringup_t now = healthy();
    link_bringup_window(&now, NULL, NULL);
}

/* -------------------------------------------------------- round-trip stats */

TEST_CASE(the_round_trip_keeps_its_extremes_and_its_mean)
{
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    const uint32_t us[] = { 400, 380, 900, 410, 390 };
    for (size_t i = 0; i < sizeof(us) / sizeof(us[0]); ++i) {
        link_bringup_add_rtt(&b, us[i]);
    }
    CHECK_EQ(b.rt_samples, 5);
    CHECK_EQ(b.rt_min_us, 380);
    CHECK_EQ(b.rt_max_us, 900);
    /* The max is what matters for a turnaround: the worst round trip is what
     * a poll period has to clear, not the typical one. */
    CHECK(b.rt_mean_us >= 490 && b.rt_mean_us <= 500);
}

TEST_CASE(the_first_sample_is_the_min_the_max_and_the_mean)
{
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    link_bringup_add_rtt(&b, 742);
    CHECK_EQ(b.rt_samples, 1);
    CHECK_EQ(b.rt_min_us, 742);
    CHECK_EQ(b.rt_max_us, 742);
    CHECK_EQ(b.rt_mean_us, 742);
}

/*
 * A bench runs for days.  A 32-bit microsecond sum overflows in about an hour
 * of polling, so the mean is kept incrementally.
 */
TEST_CASE(the_mean_survives_a_session_longer_than_a_sum_would)
{
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    for (uint32_t i = 0; i < 200000u; ++i) {
        link_bringup_add_rtt(&b, 4000);
    }
    CHECK_EQ(b.rt_samples, 200000);
    /* 200,000 x 4000us is 8e8 us, which a 32-bit sum would have wrapped. */
    CHECK(b.rt_mean_us >= 3990 && b.rt_mean_us <= 4000);
    CHECK_EQ(b.rt_max_us, 4000);
}

TEST_CASE(null_arguments_are_refused_rather_than_dereferenced)
{
    link_bringup_add_rtt(NULL, 100);
    CHECK_EQ(link_bringup_diagnose(NULL), LINK_DIAG_OK);
    CHECK(link_diag_text(LINK_DIAG_OK)[0] != '\0');
    CHECK(link_diag_hint((link_diag_t)99)[0] == '\0');
}

/*
 * Every diagnosis has words and a hint, so the panel never shows a fault it
 * cannot describe.  The logic tests above prove which code comes out; this
 * proves each code can be turned into something a person reads.
 */
TEST_CASE(every_diagnosis_has_text_and_a_hint)
{
    const link_diag_t all[] = {
        LINK_DIAG_OK, LINK_DIAG_SILENT, LINK_DIAG_PROTOCOL_MISMATCH,
        LINK_DIAG_REPLIES_LOST, LINK_DIAG_CORRUPT, LINK_DIAG_STALE,
        LINK_DIAG_INTERMITTENT,
    };
    for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); ++i) {
        const char *text = link_diag_text(all[i]);
        const char *hint = link_diag_hint(all[i]);
        CHECK(text != NULL && text[0] != '\0');   /* every code has text */
        CHECK(hint != NULL);                        /* OK has the hint "" */
        if (all[i] != LINK_DIAG_OK) {
            CHECK(hint[0] != '\0');                /* every fault has a hint */
        }
    }
    /* An out-of-range value falls to the healthy default rather than reading
     * off the end of the table. */
    CHECK(link_diag_text((link_diag_t)99)[0] != '\0');
    CHECK(link_diag_hint((link_diag_t)99) != NULL);
}

/* ------------------------------------------------------------ status page */

/*
 * An IOmcu's STATUS page, as wide as its minor makes it, and the refusal
 * count it keeps the way the firmware keeps it: in the registers before each
 * read.
 */
typedef struct {
    uint16_t regs[LINK_ST_COUNT];
    uint32_t refused;
} copro_t;

static copro_t     g_co;
static link_dev_t  g_dev;
static link_host_t g_host;

static void st_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    copro_t *c = (copro_t *)ctx;
    c->regs[LINK_ST_REFUSED_LO] = (uint16_t)(c->refused & 0xFFFFu);
    c->regs[LINK_ST_REFUSED_HI] = (uint16_t)(c->refused >> 16);
    memcpy(out, c->regs + off, (size_t)n * 2u);
}

static const link_page_t k_status_new[] = {
    { LINK_PAGE_STATUS, LINK_ST_COUNT, st_read, NULL },
};
static const link_page_t k_status_old[] = {
    { LINK_PAGE_STATUS, LINK_ST_COUNT_V420, st_read, NULL },
};

static void copro(bool old)
{
    memset(&g_co, 0, sizeof(g_co));
    g_co.regs[LINK_ST_FAULTS]     = 0x0011u;
    g_co.regs[LINK_ST_FRAMES_LO]  = 0x5678u;
    g_co.regs[LINK_ST_FRAMES_HI]  = 0x0001u;
    g_co.regs[LINK_ST_CRC_ERRORS] = 3u;
    g_co.regs[LINK_ST_RESYNCS]    = 4u;
    link_dev_init(&g_dev, old ? k_status_old : k_status_new, 1u, &g_co, 0u);
    link_host_init(&g_host, 0u);
}

/*
 * A read of @p count STATUS registers, over CAN frames both ways.  Each
 * request frame goes through the IOmcu's counted decode, so a frame
 * it refuses is in the count the reply carries.
 */
static bool status_over_can(uint8_t count, link_msg_t *got)
{
    link_msg_t req;
    if (!link_host_read(&g_host, LINK_PAGE_STATUS, 0u, count, 1u, &req)) {
        return false;
    }
    link_can_frame_t out[LINK_CAN_MAX_FRAMES];
    const size_t n = link_can_encode(&req, out, LINK_CAN_MAX_FRAMES);
    link_msg_t part, reply;
    bool have = false;
    for (size_t i = 0; i < n; ++i) {
        if (link_can_decode_counted(&out[i], &part, &g_co.refused)) {
            have = link_dev_dispatch(&g_dev, &part, &reply, 1u);
        }
    }
    if (!have) {
        return false;
    }
    link_can_frame_t back[LINK_CAN_MAX_FRAMES];
    const size_t m = link_can_encode(&reply, back, LINK_CAN_MAX_FRAMES);
    bool answered = false;
    for (size_t k = 0; k < m; ++k) {
        if (link_can_decode(&back[k], &part)
            && link_host_accept(&g_host, &part, 1u, got)) {
            answered = true;
        }
    }
    return answered;
}

/* The page length a panel asks for follows the minor that answered. */
TEST_CASE(the_status_read_is_as_long_as_the_coprocessors_page)
{
    CHECK_EQ(link_bringup_status_count(0u), LINK_ST_COUNT_V420);
    CHECK_EQ(link_bringup_status_count(LINK_MINOR_REFUSED - 1u),
             LINK_ST_COUNT_V420);
    CHECK_EQ(link_bringup_status_count(LINK_MINOR_REFUSED), LINK_ST_COUNT);
    CHECK_EQ(link_bringup_status_count(LINK_PROTOCOL_MINOR), LINK_ST_COUNT);
    CHECK_EQ(link_bringup_status_count(0xFFFFu), LINK_ST_COUNT);
}

/*
 * The count crosses the link whole: both halves, low first, from 0x0001FFFF
 * where a half read alone would be wrong, and on to the 2^32 wrap.  A frame
 * the IOmcu refuses on the way is in the next answer.
 */
TEST_CASE(the_refusal_count_crosses_the_link_and_wraps)
{
    copro(false);
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    uint16_t faults = 0;
    link_msg_t st;
    memset(&st, 0, sizeof(st));

    CHECK(status_over_can(link_bringup_status_count(LINK_PROTOCOL_MINOR),
                          &st));
    CHECK_EQ(st.count, LINK_ST_COUNT);
    CHECK(link_bringup_take_status(&b, &st, &faults));
    CHECK(b.have_status);
    CHECK(b.have_refused);
    CHECK_EQ(b.dev_refused, 0u);
    CHECK_EQ(b.dev_frames, 0x00015678u);
    CHECK_EQ(b.dev_crc_errors, 3u);
    CHECK_EQ(b.dev_resyncs, 4u);
    CHECK_EQ(faults, 0x0011u);

    /* A READ that arrives as DLC 8, as from an ESP-IDF v5.5.0 panel. */
    link_can_frame_t bad;
    memset(&bad, 0, sizeof(bad));
    bad.id  = link_can_id(LINK_CAN_PRIO_NORMAL, LINK_OP_READ,
                          LINK_PAGE_STATUS, 0, LINK_ST_COUNT);
    bad.dlc = 8;
    link_msg_t part;
    CHECK(!link_can_decode_counted(&bad, &part, &g_co.refused));
    CHECK(status_over_can(LINK_ST_COUNT, &st));
    CHECK(link_bringup_take_status(&b, &st, NULL));
    CHECK_EQ(b.dev_refused, 1u);

    g_co.refused = 0x0001FFFFu;
    CHECK(status_over_can(LINK_ST_COUNT, &st));
    CHECK(link_bringup_take_status(&b, &st, NULL));
    CHECK_EQ(b.dev_refused, 0x0001FFFFu);

    g_co.refused = 0xFFFFFFFFu;
    CHECK(status_over_can(LINK_ST_COUNT, &st));
    CHECK(link_bringup_take_status(&b, &st, NULL));
    CHECK_EQ(b.dev_refused, 0xFFFFFFFFu);
    CHECK(!link_can_decode_counted(&bad, &part, &g_co.refused));
    CHECK(status_over_can(LINK_ST_COUNT, &st));
    CHECK(link_bringup_take_status(&b, &st, NULL));
    CHECK_EQ(b.dev_refused, 0u);
    CHECK(b.have_refused);
}

/*
 * A 4.20 IOmcu has 8 STATUS registers.  The 10-register read is
 * refused whole, which is why the panel asks by minor; the 8 it has carry
 * every counter but the refusals, and no count from an earlier IOmcu
 * survives.
 */
TEST_CASE(an_older_coprocessor_is_read_without_the_count)
{
    copro(true);
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    b.have_refused = true;      /* the IOmcu that answered before */
    b.dev_refused  = 9u;
    link_msg_t st;
    memset(&st, 0, sizeof(st));

    CHECK(status_over_can(LINK_ST_COUNT, &st));
    CHECK_EQ(st.op, LINK_OP_NACK);
    CHECK_EQ(st.regs[0], LINK_NACK_BAD_RANGE);
    CHECK(!link_bringup_take_status(&b, &st, NULL));
    CHECK_EQ(b.dev_refused, 9u);    /* nothing taken from a refusal */

    CHECK(status_over_can(link_bringup_status_count(LINK_MINOR_REFUSED - 1u),
                          &st));
    CHECK_EQ(st.op, LINK_OP_DATA);
    CHECK_EQ(st.count, LINK_ST_COUNT_V420);
    uint16_t faults = 0;
    CHECK(link_bringup_take_status(&b, &st, &faults));
    CHECK(b.have_status);
    CHECK(!b.have_refused);
    CHECK_EQ(b.dev_refused, 0u);
    CHECK_EQ(b.dev_frames, 0x00015678u);
    CHECK_EQ(faults, 0x0011u);
}

/* Only a DATA reply from register 0 with at least the 4.20 page is taken. */
TEST_CASE(a_status_reply_that_is_not_the_page_is_not_taken)
{
    link_bringup_t b;
    memset(&b, 0, sizeof(b));
    link_msg_t st;
    memset(&st, 0, sizeof(st));
    st.op    = LINK_OP_DATA;
    st.page  = LINK_PAGE_STATUS;
    st.count = LINK_ST_COUNT_V420 - 1u;
    CHECK(!link_bringup_take_status(&b, &st, NULL));
    st.count  = LINK_ST_COUNT;
    st.offset = 1u;
    CHECK(!link_bringup_take_status(&b, &st, NULL));
    st.offset = 0u;
    st.op     = LINK_OP_ACK;
    CHECK(!link_bringup_take_status(&b, &st, NULL));
    st.op     = LINK_OP_DATA;
    st.count  = LINK_MAX_REGS + 1u;
    CHECK(!link_bringup_take_status(&b, &st, NULL));
    CHECK(!b.have_status);
    CHECK(!link_bringup_take_status(&b, NULL, NULL));
    /* Nine registers: the low half without the high one is no count. */
    st.count = LINK_ST_COUNT - 1u;
    st.regs[LINK_ST_REFUSED_LO] = 5u;
    CHECK(link_bringup_take_status(&b, &st, NULL));
    CHECK(!b.have_refused);
    CHECK_EQ(b.dev_refused, 0u);
    /* A record is optional: the faults alone. */
    uint16_t faults = 0;
    st.regs[LINK_ST_FAULTS] = 0x0020u;
    CHECK(link_bringup_take_status(NULL, &st, &faults));
    CHECK_EQ(faults, 0x0020u);
}

/* ------------------------------------------------------ console report */

/**
 * @brief Every line of report @p r, into @p out, and the warnings.
 * @param r     the report
 * @param out   receives the lines
 * @param warn  receives each line's warning flag
 * @return the lines
 */
static unsigned report_lines(const link_report_in_t *r,
                             char out[LINK_REPORT_LINES + 1][LINK_REPORT_LINE],
                             bool warn[LINK_REPORT_LINES + 1])
{
    unsigned n = 0u;
    while (n <= LINK_REPORT_LINES
           && link_report_line(r, n, out[n], LINK_REPORT_LINE, &warn[n])
                  > 0u) {
        ++n;
    }
    return n;
}

_Static_assert(sizeof(link_report_in_t) < 300u,
               "a report crosses a queue in under 300 bytes");

/* The lines the console printed, in its order and its words. */
TEST_CASE(a_healthy_report_prints_the_lines_the_console_printed)
{
    link_report_in_t r;
    memset(&r, 0, sizeof(r));
    r.win = healthy();
    r.total = healthy();
    r.total.rt_samples = 3u;
    r.total.rt_min_us = 400u;
    r.total.rt_mean_us = 450u;
    r.total.rt_max_us = 500u;
    r.win_s = 60u;
    r.bus.have = true;
    r.bus.bus_errors = 2u;
    r.bus.rx_overrun = 3u;
    r.bus.rx_missed = 1u;
    char t[LINK_REPORT_LINES + 1][LINK_REPORT_LINE];
    bool w[LINK_REPORT_LINES + 1];
    CHECK_EQ(report_lines(&r, t, w), 6u);
    CHECK_STR_EQ(t[0], "LINK link healthy");
    CHECK_STR_EQ(t[1], "  last 60s  polls 100 replies 100 timeouts 0 "
                       "retried 0 stale 0 nack 0  iomcu frames 100 crc 0 "
                       "resync 0 refused 0");
    CHECK_STR_EQ(t[2], "  panel  polls 100 replies 100 timeouts 0 "
                       "retried 0 stale 0 nack 0 crc 0 resync 0");
    CHECK_STR_EQ(t[3], "  iomcu  frames 100 crc 0 resync 0 refused 0");
    CHECK_STR_EQ(t[4], "  round trip min 400 avg 450 max 500 us");
    /* Frames the receive FIFO or the driver's queue had no room for: lost with
     * no error on the bus. */
    CHECK_STR_EQ(t[5], "  bus    tx errors 0 rx errors 0 bus errors 2 "
                       "rx overrun 3 rx missed 1");
    for (unsigned i = 0; i < 6u; ++i) {
        CHECK(!w[i]);
    }
    /* Past the last line: nothing, and no warning. */
    bool warn = true;
    char line[LINK_REPORT_LINE] = "x";
    CHECK_EQ(link_report_line(&r, 6u, line, sizeof(line), &warn), 0u);
    CHECK_STR_EQ(line, "");
    CHECK(!warn);
    CHECK_EQ(link_report_line(&r, 1000u, line, sizeof(line), NULL), 0u);
}

/* A silent link: the hint as a warning, the window without the IOmcu's
 * counts, no round trip, and what never answered named. */
TEST_CASE(a_silent_link_warns_and_names_what_never_answered)
{
    link_report_in_t r;
    memset(&r, 0, sizeof(r));
    r.win.polls = 5u;
    r.win.timeouts = 5u;
    r.total = r.win;
    r.win_s = 5u;
    char t[LINK_REPORT_LINES + 1][LINK_REPORT_LINE];
    bool w[LINK_REPORT_LINES + 1];
    CHECK_EQ(report_lines(&r, t, w), 6u);
    CHECK_STR_EQ(t[0], "LINK no reply to any poll");
    CHECK(!w[0]);
    CHECK_STR_EQ(t[1], "  check: iomcu powered? CANH/CANL swapped? same bit "
                       "rate? terminators?");
    CHECK(w[1]);
    CHECK_STR_EQ(t[2], "  last 5s  polls 5 replies 0 timeouts 5 retried 0 "
                       "stale 0 nack 0");
    CHECK_STR_EQ(t[4], "  iomcu  never answered a status read");
    CHECK_STR_EQ(t[5], "  bus    the controller is not running");
    r.bus.have = true;
    r.bus.off = true;
    r.bus.tx_errors = 256u;
    char line[LINK_REPORT_LINE];
    CHECK(link_report_line(&r, 5u, line, sizeof(line), NULL) > 0u);
    CHECK_STR_EQ(line, "  bus    tx errors 256 rx errors 0 bus errors 0 "
                       "rx overrun 0 rx missed 0 -- BUS OFF");
}

/* Every counter at 4,294,967,295 in every shape a report takes: no more
 * than LINK_REPORT_LINES lines, none cut at LINK_REPORT_LINE bytes. */
TEST_CASE(every_report_line_fits_at_the_largest_counters)
{
    unsigned most = 0u;
    size_t longest = 0u;
    for (unsigned shape = 0u; shape < 64u; ++shape) {
        link_report_in_t r;
        memset(&r, 0xFF, sizeof(r));
        r.win.have_status = (shape & 1u) != 0u;
        r.total.have_status = (shape & 2u) != 0u;
        r.total.rt_samples = (shape & 4u) != 0u ? UINT32_MAX : 0u;
        r.bus.have = (shape & 8u) != 0u;
        r.bus.off = (shape & 16u) != 0u;
        r.win.have_identity = false;
        r.win.have_refused = r.win.have_status;
        r.total.have_refused = r.total.have_status;
        /* A fault (corrupt frames) or a healthy window. */
        r.win.rx_crc_errors = (shape & 32u) != 0u ? 1u : 0u;
        r.win.dev_crc_errors = r.win.rx_crc_errors;
        r.win.mismatches = 0u;
        char t[LINK_REPORT_LINES + 1][LINK_REPORT_LINE];
        bool w[LINK_REPORT_LINES + 1];
        const unsigned n = report_lines(&r, t, w);
        CHECK(n >= 5u && n <= LINK_REPORT_LINES);
        most = (n > most) ? n : most;
        for (unsigned i = 0u; i < n; ++i) {
            char big[512];
            const size_t len = link_report_line(&r, i, big, sizeof(big),
                                                NULL);
            CHECK(len < LINK_REPORT_LINE);
            CHECK_STR_EQ(t[i], big);
            longest = (len > longest) ? len : longest;
        }
    }
    CHECK_EQ(most, (unsigned)LINK_REPORT_LINES);
    CHECK_EQ(longest, (size_t)186);
    CHECK_EQ(LINK_REPORT_LINE, 192);   /* the longest line and its NUL, rounded up */
}

/* A short buffer takes the start of the line and the count says it was
 * cut; no buffer counts only; no report is no line. */
TEST_CASE(a_report_line_is_cut_to_its_buffer_and_counted)
{
    link_report_in_t r;
    memset(&r, 0, sizeof(r));
    r.win = healthy();
    r.total = healthy();
    char line[8];
    CHECK_EQ(link_report_line(&r, 0u, line, sizeof(line), NULL),
             strlen("LINK link healthy"));
    CHECK_STR_EQ(line, "LINK li");
    CHECK_EQ(link_report_line(&r, 0u, NULL, 0u, NULL),
             strlen("LINK link healthy"));
    bool warn = true;
    CHECK_EQ(link_report_line(NULL, 0u, line, sizeof(line), &warn), 0u);
    CHECK_STR_EQ(line, "");
    CHECK(!warn);
}

/* The card's line: the shape docs/Screens.md shows, only while the link is
 * down. */
TEST_CASE(the_cards_line_exists_while_the_link_is_down_only)
{
    link_report_in_t r;
    memset(&r, 0, sizeof(r));
    r.total.polls = 5323u;
    r.total.replies = 5279u;
    r.total.timeouts = 44u;
    r.bus = (link_report_bus_t){ .have = true, .off = true,
                                 .tx_errors = 248u, .bus_errors = 1976u };
    link_card_in_t c = { .link_up = false, .up_s = 182u, .down_s = 47u,
                         .rejoins = 44u, .rejoins_total = 45u };
    char line[256];
    const size_t n = link_card_line(&r, &c, line, sizeof(line));
    CHECK_STR_EQ(line, "t=182s link=down for 47s  bus=OFF tx_err=248 "
                       "rx_err=0 bus_err=1976 rx_ovr=0 rx_miss=0 "
                       "rejoins=44/45  polls=5323 replies=5279 timeouts=44 "
                       "retried=0");
    CHECK_EQ(n, strlen(line));
    /* A controller not read: "?" in its columns, the same shape. */
    r.bus.have = false;
    CHECK(link_card_line(&r, &c, line, sizeof(line)) > 0u);
    CHECK(strstr(line, "bus=not running tx_err=? rx_err=? bus_err=? "
                       "rx_ovr=? rx_miss=? rejoins=") != NULL);
    r.bus.have = true;
    r.bus.off = false;
    CHECK(link_card_line(&r, &c, line, sizeof(line)) > 0u);
    CHECK(strstr(line, " bus=on ") != NULL);
    /* The link up, the report's every 60s: no line. */
    c.link_up = true;
    CHECK_EQ(link_card_line(&r, &c, line, sizeof(line)), 0u);
    CHECK_STR_EQ(line, "");
    /* Never answered since the start: down, with no time to name. */
    c.link_up = false;
    c.down_s = 0u;
    CHECK(link_card_line(&r, &c, line, sizeof(line)) > 0u);
    /* Every counter at its largest fits the caller's 256 bytes. */
    memset(&r, 0xFF, sizeof(r));
    r.bus.have = true;
    r.bus.off = false;
    memset(&c, 0xFF, sizeof(c));
    c.link_up = false;
    CHECK(link_card_line(&r, &c, line, sizeof(line)) < sizeof(line));
}

int main(void)
{
    RUN(a_working_link_is_reported_as_working);
    RUN(nothing_is_concluded_before_enough_has_been_asked);
    RUN(silence_is_reported_as_silence_and_not_as_timeouts);
    RUN(requests_landing_without_answers_is_the_return_path);
    RUN(neither_end_hearing_anything_is_not_a_return_path_fault);
    RUN(both_directions_falling_short_is_not_the_return_path);
    RUN(a_protocol_skew_outranks_the_symptoms_it_causes);
    RUN(corruption_is_seen_from_whichever_end_sees_it);
    RUN(late_answers_are_reported_as_late_rather_than_as_loss);
    RUN(an_occasional_drop_is_intermittent_and_not_a_fault);
    RUN(a_clean_window_after_a_burst_of_late_answers_is_healthy);
    RUN(a_burst_inside_the_window_is_stale);
    RUN(an_iomcu_that_restarted_counts_from_its_new_values);
    RUN(answers_recovered_by_a_repeat_are_counted_and_are_no_fault);
    RUN(the_first_window_is_everything_so_far);
    RUN(the_window_keeps_identity_flags_and_round_trip_of_now);
    RUN(the_iomcu_error_counters_are_levels_not_counts);
    RUN(a_window_of_under_four_polls_draws_no_conclusion);
    RUN(a_window_without_a_snapshot_is_refused);
    RUN(the_round_trip_keeps_its_extremes_and_its_mean);
    RUN(the_first_sample_is_the_min_the_max_and_the_mean);
    RUN(the_mean_survives_a_session_longer_than_a_sum_would);
    RUN(null_arguments_are_refused_rather_than_dereferenced);
    RUN(every_diagnosis_has_text_and_a_hint);
    RUN(the_status_read_is_as_long_as_the_coprocessors_page);
    RUN(the_refusal_count_crosses_the_link_and_wraps);
    RUN(an_older_coprocessor_is_read_without_the_count);
    RUN(a_status_reply_that_is_not_the_page_is_not_taken);
    RUN(a_healthy_report_prints_the_lines_the_console_printed);
    RUN(a_silent_link_warns_and_names_what_never_answered);
    RUN(every_report_line_fits_at_the_largest_counters);
    RUN(a_report_line_is_cut_to_its_buffer_and_counted);
    RUN(the_cards_line_exists_while_the_link_is_down_only);
    return test_summary("link_bringup");
}
