/**
 * @file
 * @brief The panel's end of the servo node's page tunnel
 *         (shared/ui/node_link/srv_tun.c): writes of up to 18 frames, answers
 *         by tag, the 1000ms limits, BUSY, DROPPED, CLOSED, a NACK, a STOP and
 *         the link's end.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "bleuart.h"
#include "srv_tun.h"
#include "srv_win.h"
#include "../../shared/ui/node_link/srv_tun_test.h"
#include "../../shared/ui/node_link/srv_win_test.h"

#include <stdint.h>
#include <string.h>

static srv_tun_t     g_t;
static srv_tun_job_t g_job;
static uint32_t      g_now;

/* A job of @p n frames, each its index in the identifier. */
static void job(uint16_t n)
{
    memset(&g_job, 0, sizeof g_job);
    g_job.n = n;
    for (uint16_t i = 0u; i < n && i < SRV_TUN_JOB_MAX; ++i) {
        g_job.f[i].id = 0x100u + i;
        g_job.f[i].dlc = 2u;
        g_job.f[i].data[0] = (uint8_t)i;
    }
}

static void fresh(void)
{
    srv_tun_init(&g_t);
    g_now = 5000u;
}

/* The write due now, sent and acknowledged; its decoded copy. */
static rcnode_tun_t send_ack(uint8_t ka, uint16_t mtu)
{
    rcnode_tun_t w;
    memset(&w, 0, sizeof w);
    const uint16_t len = srv_tun_build(&g_t, ka, (uint16_t)g_now, mtu, g_now);
    CHECK(len > 0u);
    CHECK_EQ(rcnode_dec_tun(g_t.wire, len, &w), RCNODE_OK);
    srv_tun_sent(&g_t, g_now);
    srv_tun_written(&g_t, true, 0u, g_now);
    return w;
}

/* The node's answer to tag @p tag: @p n answers, @p status. */
static bool answer(uint8_t tag, uint8_t n, uint8_t status)
{
    rcnode_tans_t a;
    memset(&a, 0, sizeof a);
    a.hdr.type = RCNODE_T_SRV_TANS;
    a.tag = tag;
    a.n = n;
    a.status = status;
    for (uint8_t i = 0u; i < n; ++i) {
        a.f[i].id = 0x200u + i;
        a.f[i].dlc = 8u;
    }
    uint8_t b[RCNODE_TANS_MAX];
    const size_t len = rcnode_enc_tans(&a, b, sizeof b);
    CHECK(len > 0u);
    return srv_tun_feed(&g_t, b, len, g_now);
}

TEST_CASE(a_write_answered_at_999ms_is_taken_at_1000ms_times_out)
{
    fresh();
    job(3u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK(srv_tun_due(&g_t));
    const rcnode_tun_t w = send_ack(0u, 247u);
    CHECK_EQ(w.tag, 1u);
    CHECK_EQ(w.n, 3u);
    CHECK_EQ(w.ka, 0u);
    CHECK_EQ(w.ka_ms, (uint16_t)g_now);
    CHECK_EQ(w.f[2].id, 0x102u);
    g_now += 999u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_take(&g_t) == NULL);
    CHECK(answer(1u, 3u, RCNODE_TUN_DONE));
    const srv_tun_job_t *j = srv_tun_take(&g_t);
    CHECK(j == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_DONE);
    CHECK_EQ(g_job.got, 3u);
    CHECK_EQ(g_job.ans[2].id, 0x202u);
    CHECK(srv_tun_take(&g_t) == NULL);

    /* The next one: no answer by 1000ms. */
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK_EQ(send_ack(0u, 247u).tag, 2u);
    g_now += 1000u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_TIMEOUT);
    /* An answer at 1000ms that comes before the tick: TIMEOUT too. */
    CHECK(srv_tun_take(&g_t) == NULL);
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    const uint8_t t4 = send_ack(0u, 247u).tag;
    g_now += 1000u;
    CHECK(answer(t4, 1u, RCNODE_TUN_DONE));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_TIMEOUT);
    CHECK_EQ(g_job.got, 0u);
    /* An answer after a timeout is late and dropped. */
    const uint32_t late = g_t.late;
    CHECK(answer(2u, 1u, RCNODE_TUN_DONE));
    CHECK_EQ(g_t.late, late + 1u);
    CHECK_EQ(g_t.ends[SRV_TUN_TIMEOUT], 2u);
}

TEST_CASE(the_clock_wraps_inside_the_answer_limit)
{
    fresh();
    g_now = 0xFFFFFF00u;
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    (void)send_ack(0u, 247u);
    g_now += 999u;   /* past the wrap */
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_take(&g_t) == NULL);
    g_now += 1u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_TIMEOUT);
}

TEST_CASE(tags_run_1_to_255_and_a_stale_tag_is_dropped)
{
    fresh();
    g_t.tag = 254u;
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK_EQ(send_ack(0u, 247u).tag, 255u);
    CHECK(answer(255u, 1u, RCNODE_TUN_DONE));
    CHECK(srv_tun_take(&g_t) == &g_job);
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK_EQ(send_ack(0u, 247u).tag, 1u);
    /* The tag before: dropped, the write still waits. */
    CHECK(answer(255u, 1u, RCNODE_TUN_DONE));
    CHECK_EQ(g_t.late, 1u);
    CHECK_EQ(g_t.state, SRV_TUN_WAITING);
    CHECK(answer(1u, 1u, RCNODE_TUN_DONE));
    CHECK(srv_tun_take(&g_t) == &g_job);
    /* Not a SRV_TANS: not taken. */
    const uint8_t other[2] = { RCNODE_T_SRV, 0u };
    CHECK(!srv_tun_feed(&g_t, other, sizeof other, g_now));
    /* A SRV_TANS that does not decode: taken, counted. */
    const uint8_t bad[3] = { RCNODE_T_SRV_TANS, 0u, 0u };
    CHECK(srv_tun_feed(&g_t, bad, sizeof bad, g_now));
    CHECK_EQ(g_t.bad, 1u);
}

TEST_CASE(busy_goes_again_while_its_first_is_under_1000ms)
{
    fresh();
    job(2u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    const uint8_t tag = send_ack(0u, 247u).tag;
    CHECK(answer(tag, 0u, RCNODE_TUN_BUSY));
    CHECK(srv_tun_due(&g_t));
    const uint32_t first = g_now;
    g_now = first + 999u;
    CHECK_EQ(send_ack(0u, 247u).tag, tag);   /* the same write again */
    CHECK(answer(tag, 0u, RCNODE_TUN_BUSY));
    CHECK(srv_tun_due(&g_t));
    CHECK_EQ(g_t.busies, 2u);
    /* At 1000ms no retry goes, even before a tick: the job ends BUSY. */
    g_now = first + 1000u;
    const uint32_t writes = g_t.writes;
    CHECK_EQ(srv_tun_build(&g_t, 0u, 1u, 247u, g_now), 0u);
    CHECK_EQ(g_t.writes, writes);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_BUSY);
    CHECK_EQ(g_job.got, 0u);
    /* The same by the tick alone. */
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    const uint8_t t3 = send_ack(0u, 247u).tag;
    CHECK(answer(t3, 0u, RCNODE_TUN_BUSY));
    g_now += 999u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_due(&g_t));
    g_now += 1u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_BUSY);

    /* A BUSY then the batch: answered, the BUSY clock reset. */
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    const uint8_t t2 = send_ack(0u, 247u).tag;
    CHECK(answer(t2, 0u, RCNODE_TUN_BUSY));
    (void)send_ack(0u, 247u);
    CHECK(answer(t2, 1u, RCNODE_TUN_DONE));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_DONE);
    CHECK(!g_t.busy_any);
}

TEST_CASE(dropped_is_never_sent_again)
{
    fresh();
    job(40u);   /* 18, 18, 4 */
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    rcnode_tun_t w = send_ack(0u, 247u);
    CHECK_EQ(w.n, 18u);
    CHECK(answer(w.tag, 18u, RCNODE_TUN_DONE));
    CHECK(srv_tun_due(&g_t));
    w = send_ack(0u, 247u);
    CHECK_EQ(w.f[0].id, 0x112u);
    /* A STOP at the node before the batch ran: DROPPED, n 0. */
    CHECK(answer(w.tag, 0u, RCNODE_TUN_DROPPED));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_DROPPED);
    CHECK_EQ(g_job.got, 18u);
    CHECK(!srv_tun_due(&g_t));
    CHECK_EQ(srv_tun_build(&g_t, 0u, 1u, 247u, g_now), 0u);
    CHECK_EQ(g_t.writes, 2u);

    /* DROPPED after 3 frames ran: their answers kept. */
    job(9u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    w = send_ack(0u, 247u);
    CHECK(answer(w.tag, 3u, RCNODE_TUN_DROPPED));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_DROPPED);
    CHECK_EQ(g_job.got, 3u);
}

TEST_CASE(closed_refused_no_answer_and_a_nack_end_the_job)
{
    static const uint8_t ends[] = { RCNODE_TUN_CLOSED, RCNODE_TUN_REFUSED,
                                    RCNODE_TUN_NO_ANSWER };
    for (size_t k = 0u; k < sizeof ends; ++k) {
        fresh();
        job(30u);
        CHECK(srv_tun_put(&g_t, &g_job, g_now));
        const rcnode_tun_t w = send_ack(0u, 247u);
        CHECK(answer(w.tag, 2u, ends[k]));
        CHECK(srv_tun_take(&g_t) == &g_job);
        CHECK_EQ(g_job.status, ends[k]);
        CHECK_EQ(g_job.got, 2u);
        CHECK(!srv_tun_due(&g_t));
    }
    /* DONE with 5 of 18: the fifth answer is a NACK, nothing more goes. */
    fresh();
    job(30u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    const rcnode_tun_t w = send_ack(0u, 247u);
    CHECK(answer(w.tag, 5u, RCNODE_TUN_DONE));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_DONE);
    CHECK_EQ(g_job.got, 5u);
    CHECK_EQ(g_t.writes, 1u);
    /* More answers than frames: bad, the write still waits. */
    job(2u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    const rcnode_tun_t w2 = send_ack(0u, 247u);
    CHECK(answer(w2.tag, 3u, RCNODE_TUN_DONE));
    CHECK_EQ(g_t.bad, 1u);
    CHECK_EQ(g_t.state, SRV_TUN_WAITING);
}

TEST_CASE(a_job_of_138_frames_is_7_writes_of_18_and_one_of_12)
{
    fresh();
    job(138u);
    CHECK_EQ(srv_tun_writes_for(138u, 247u), 8u);
    CHECK_EQ(srv_tun_writes_for(138u, 100u), 23u);   /* 6 a write */
    CHECK_EQ(srv_tun_writes_for(138u, 0u), 0u);
    /* The longest a job can take: 7000ms a write. */
    CHECK_EQ(srv_tun_job_ms_max(144u, 247u), 8u * 7000u);
    CHECK_EQ(srv_tun_job_ms_max(144u, 64u), 36u * 7000u);  /* 4 a write */
    CHECK_EQ(srv_tun_job_ms_max(1u, 23u), 0u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    unsigned writes = 0u;
    uint16_t sizes[8] = { 0 };
    while (srv_tun_due(&g_t) && writes < 8u) {
        const rcnode_tun_t w = send_ack(0u, 247u);
        sizes[writes++] = w.n;
        CHECK_EQ(w.f[0].id, 0x100u + (writes - 1u) * 18u);
        g_now += 60u;
        CHECK(answer(w.tag, w.n, RCNODE_TUN_DONE));
    }
    CHECK_EQ(writes, 8u);
    for (unsigned i = 0u; i < 7u; ++i) {
        CHECK_EQ(sizes[i], 18u);
    }
    CHECK_EQ(sizes[7], 12u);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.got, 138u);
    CHECK_EQ(g_job.status, SRV_TUN_DONE);
    /* At an MTU of 23 no frame fits: nothing goes. */
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK_EQ(srv_tun_build(&g_t, 0u, 1u, 23u, g_now), 0u);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_NOT_SENT);
}

TEST_CASE(a_stop_keeps_a_queued_write_back_and_stamps_the_flag)
{
    /* Queued, not sent: NOT SENT at the STOP. */
    fresh();
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    srv_tun_panel(&g_t, true);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_NOT_SENT);
    CHECK_EQ(g_t.writes, 0u);
    /* Put while stopped: NOT SENT at once. */
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_NOT_SENT);
    srv_tun_panel(&g_t, false);
    /* Between two writes of a job: DROPPED, the rest not sent. */
    job(20u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    rcnode_tun_t w = send_ack(0u, 247u);
    CHECK(answer(w.tag, 18u, RCNODE_TUN_DONE));
    srv_tun_panel(&g_t, true);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_DROPPED);
    CHECK_EQ(g_job.got, 18u);
    srv_tun_panel(&g_t, false);
    /* In flight: the node's answer ends it. */
    job(20u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    w = send_ack(0u, 247u);
    srv_tun_panel(&g_t, true);
    CHECK(srv_tun_take(&g_t) == NULL);
    CHECK(answer(w.tag, 18u, RCNODE_TUN_DONE));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_DROPPED);
    srv_tun_panel(&g_t, false);
    /* The flags are the build's: a STOP stamped at the send. */
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    w = send_ack(RCNODE_KA_STOP, 247u);
    CHECK_EQ(w.ka, RCNODE_KA_STOP);
    CHECK_EQ(g_t.wire[1], RCNODE_KA_STOP);
}

TEST_CASE(the_link_end_and_failed_writes)
{
    /* Waiting: LINK END. */
    fresh();
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    (void)send_ack(0u, 247u);
    srv_tun_link(&g_t, false);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_LINK_END);
    /* Due, nothing sent: NOT SENT. */
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    srv_tun_link(&g_t, false);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_NOT_SENT);
    /* Mid-job: LINK END with the answers before. */
    job(20u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    rcnode_tun_t w = send_ack(0u, 247u);
    CHECK(answer(w.tag, 18u, RCNODE_TUN_DONE));
    srv_tun_link(&g_t, false);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_LINK_END);
    CHECK_EQ(g_job.got, 18u);
    /* Writes that fail at the central. */
    static const struct { uint16_t st; uint8_t want; } k[] = {
        { BLEU_STATUS_TIMEOUT, SRV_TUN_TIMEOUT },
        { BLEU_STATUS_LOST, SRV_TUN_LINK_END },
        { 0x113u, SRV_TUN_NONE },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        fresh();
        job(1u);
        CHECK(srv_tun_put(&g_t, &g_job, g_now));
        CHECK(srv_tun_build(&g_t, 0u, 1u, 247u, g_now) > 0u);
        srv_tun_sent(&g_t, g_now);
        srv_tun_written(&g_t, false, k[i].st, g_now);
        CHECK(srv_tun_take(&g_t) == &g_job);
        CHECK_EQ(g_job.status, k[i].want);
    }
    /* The panel's own stack did not send it: due again, the tunnel stays,
     * and the 1000ms the write has been due still hold. */
    static const uint16_t local[] = { 6u, BLEU_STATUS_NOMEM, BLEU_STATUS_BUSY,
                                      0x100u, 0x200u };
    for (size_t i = 0u; i < sizeof local / sizeof local[0]; ++i) {
        fresh();
        job(1u);
        CHECK(srv_tun_put(&g_t, &g_job, g_now));
        CHECK(srv_tun_build(&g_t, 0u, 1u, 247u, g_now) > 0u);
        srv_tun_sent(&g_t, g_now);
        srv_tun_written(&g_t, false, local[i], g_now);
        CHECK(srv_tun_due(&g_t));
        CHECK(srv_tun_usable(&g_t));
        CHECK_EQ(g_t.resends, 1u);
        g_now += 999u;
        CHECK(srv_tun_build(&g_t, 0u, 1u, 247u, g_now) > 0u);
        g_now += 1u;
        CHECK_EQ(srv_tun_build(&g_t, 0u, 1u, 247u, g_now), 0u);
        CHECK(srv_tun_take(&g_t) == &g_job);
        CHECK_EQ(g_job.status, SRV_TUN_NOT_SENT);   /* nothing went */
    }
    /* The ATT errors' edges: 0x101 and 0x1FF are the node's. */
    static const uint16_t att[] = { 0x101u, 0x1FFu };
    for (size_t i = 0u; i < 2u; ++i) {
        fresh();
        job(1u);
        CHECK(srv_tun_put(&g_t, &g_job, g_now));
        CHECK(srv_tun_build(&g_t, 0u, 1u, 247u, g_now) > 0u);
        srv_tun_sent(&g_t, g_now);
        srv_tun_written(&g_t, false, att[i], g_now);
        CHECK(srv_tun_take(&g_t) == &g_job);
        CHECK_EQ(g_job.status, SRV_TUN_NONE);
    }
    fresh();
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK(srv_tun_build(&g_t, 0u, 1u, 247u, g_now) > 0u);
    srv_tun_sent(&g_t, g_now);
    srv_tun_written(&g_t, false, 0x113u, g_now);
    CHECK(srv_tun_take(&g_t) == &g_job);
    /* Refused: no SRV_TUN on this link, again on the next. */
    CHECK(!srv_tun_usable(&g_t));
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_NONE);
    srv_tun_link(&g_t, true);
    CHECK(srv_tun_usable(&g_t));
}

TEST_CASE(a_write_due_that_no_keepalive_takes_ends_at_1000ms)
{
    fresh();
    job(1u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    g_now += 999u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_due(&g_t));
    g_now += 1u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_NOT_SENT);
    /* After a write of it went: TIMEOUT. */
    job(20u);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    const rcnode_tun_t w = send_ack(0u, 247u);
    CHECK(answer(w.tag, 18u, RCNODE_TUN_DONE));
    g_now += 1000u;
    srv_tun_tick(&g_t, g_now);
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_TIMEOUT);
}

TEST_CASE(a_put_is_refused_with_a_job_in_hand_or_a_bad_size)
{
    fresh();
    job(0u);
    CHECK(!srv_tun_put(&g_t, &g_job, g_now));
    job(SRV_TUN_JOB_MAX);
    g_job.n = SRV_TUN_JOB_MAX + 1u;
    CHECK(!srv_tun_put(&g_t, &g_job, g_now));
    job(SRV_TUN_JOB_MAX);
    CHECK(srv_tun_put(&g_t, &g_job, g_now));
    srv_tun_job_t other;
    memset(&other, 0, sizeof other);
    other.n = 1u;
    CHECK(!srv_tun_put(&g_t, &other, g_now));
    srv_tun_link(&g_t, false);
    /* Ended, not taken: still refused. */
    CHECK(!srv_tun_put(&g_t, &other, g_now));
    CHECK(srv_tun_take(&g_t) == &g_job);
    CHECK(srv_tun_put(&g_t, &other, g_now));
    CHECK(!srv_tun_put(NULL, &other, g_now));
    CHECK(!srv_tun_due(NULL));
    CHECK(srv_tun_take(NULL) == NULL);
    CHECK(!srv_tun_usable(NULL));
    srv_tun_tick(NULL, 0u);
    srv_tun_panel(NULL, true);
    srv_tun_link(NULL, false);
    srv_tun_sent(NULL, 0u);
    srv_tun_written(NULL, true, 0u, 0u);
    srv_tun_init(NULL);
}

TEST_CASE(a_243_byte_answer_is_joined_from_7_slices)
{
    rcnode_tans_t a;
    memset(&a, 0, sizeof a);
    a.hdr.type = RCNODE_T_SRV_TANS;
    a.tag = 9u;
    a.n = 18u;
    for (uint8_t i = 0u; i < 18u; ++i) {
        a.f[i].id = 0x300u + i;
        a.f[i].dlc = 8u;
        a.f[i].data[7] = i;
    }
    uint8_t b[RCNODE_TANS_MAX];
    const size_t len = rcnode_enc_tans(&a, b, sizeof b);
    CHECK_EQ(len, 243u);
    srv_asm_t as;
    srv_asm_init(&as);
    const uint8_t *out = NULL;
    size_t n = 0u;
    unsigned slices = 0u;
    bool whole = false;
    for (size_t at = 0u; at < len; at += SRV_WIN_SLICE) {
        const size_t k = len - at < SRV_WIN_SLICE ? len - at : SRV_WIN_SLICE;
        ++slices;
        whole = srv_asm_feed(&as, b + at, k, (uint16_t)at, 4u, &out, &n);
    }
    CHECK_EQ(slices, 7u);
    CHECK(whole);
    CHECK_EQ(n, 243u);
    rcnode_tans_t d;
    CHECK_EQ(rcnode_dec_tans(out, n, &d), RCNODE_OK);
    CHECK_EQ(d.f[17].data[7], 17u);
    /* Two answers: 35 bytes, one slice. */
    a.n = 2u;
    const size_t short_len = rcnode_enc_tans(&a, b, sizeof b);
    CHECK_EQ(short_len, 35u);
    CHECK(srv_asm_feed(&as, b, short_len, 0u, 5u, &out, &n));
    CHECK_EQ(n, 35u);
}

int main(void)
{
    RUN(a_write_answered_at_999ms_is_taken_at_1000ms_times_out);
    RUN(the_clock_wraps_inside_the_answer_limit);
    RUN(tags_run_1_to_255_and_a_stale_tag_is_dropped);
    RUN(busy_goes_again_while_its_first_is_under_1000ms);
    RUN(dropped_is_never_sent_again);
    RUN(closed_refused_no_answer_and_a_nack_end_the_job);
    RUN(a_job_of_138_frames_is_7_writes_of_18_and_one_of_12);
    RUN(a_stop_keeps_a_queued_write_back_and_stamps_the_flag);
    RUN(the_link_end_and_failed_writes);
    RUN(a_write_due_that_no_keepalive_takes_ends_at_1000ms);
    RUN(a_put_is_refused_with_a_job_in_hand_or_a_bad_size);
    RUN(a_243_byte_answer_is_joined_from_7_slices);
    return test_summary("srv_tun");
}
