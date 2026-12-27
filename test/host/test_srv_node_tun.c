/**
 * @file
 * @brief The page tunnel in the servo node controller's write scheduler
 *         (srv_node.c with srv_tun.h), over the scripted node of srv_rig.h: a
 *         SRV_TUN goes in a KEEPALIVE's place, stamped with its flags and clock
 *         at the send, only while the panel passes and the stream runs; the
 *         KEEPALIVE's cadence holds while batches run at a 60ms and a 100ms
 *         write time; a STOP keeps a queued batch back; the link's end mid-
 *         batch.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

static srv_tun_t     g_tun;
static srv_tun_job_t g_job;
static bool          g_answer;     /* the node answers each write at once */
static bool          g_refill;     /* a new job as soon as one ended */
static uint8_t       g_answer_st;  /* the status it answers */
static unsigned      g_ended;      /* jobs ended */
static uint8_t       g_last_st;    /* the last one's status */

#define LOG_MAX 512u
static uint32_t g_ka_ms[LOG_MAX];  /* KEEPALIVE-carrying sends: KA, KAT, TUN */
static unsigned g_kn;
static uint32_t g_tun_ms[LOG_MAX]; /* SRV_TUN sends */
static uint8_t  g_tun_ka[LOG_MAX]; /* their KA flags */
static uint16_t g_tun_clock[LOG_MAX]; /* their clock */
static unsigned g_tn;

static void job(uint16_t n)
{
    memset(&g_job, 0, sizeof g_job);
    g_job.n = n;
    for (uint16_t i = 0u; i < n; ++i) {
        g_job.f[i].id = 0x100u + i;
    }
}

/* One action: logged by its op, then answered as srv_rig.h does; a long
 * write's bytes are the tunnel's. */
static void tact(rig_t *g, const bleu_act_t *a)
{
    if (a->kind == BLEU_ACT_WRITE_EXT) {
        rcnode_tun_t w;
        CHECK_EQ(rcnode_dec_tun(g_tun.wire, g_tun.wire_len, &w), RCNODE_OK);
        if (g_tn < LOG_MAX) {
            g_tun_ms[g_tn] = g->now;
            g_tun_ka[g_tn] = w.ka;
            g_tun_clock[g_tn] = w.ka_ms;
            ++g_tn;
        }
        if (g_kn < LOG_MAX) {
            g_ka_ms[g_kn++] = g->now;
        }
        write(g, a);
        return;
    }
    if ((a->kind == BLEU_ACT_WRITE || a->kind == BLEU_ACT_WRITE_NR)
        && a->len >= 1u
        && (a->data[0] == RCNODE_OP_SRV_KA || a->data[0] == RCNODE_OP_SRV_KAT)
        && g_kn < LOG_MAX) {
        g_ka_ms[g_kn++] = g->now;
    }
    act(g, a);
}

/* srv_rig.h's step() with tact(). */
static void tstep(rig_t *g)
{
    bleu_act_t a;
    if (g->wr_held && (int32_t)(g->now - g->wr_due) >= 0) {
        g->wr_held = false;
        const uint32_t d = g->wr_delay;
        g->wr_delay = 0u;
        write(g, &g->wr_act);
        g->wr_delay = d;
    }
    srv_node_panel(&g->c, g->alive, g->stopped, g->stop_seq);
    srv_node_bonded(&g->c, !g->unbonded && g->c.linked);
    for (int i = 0; i < 64 && srv_node_step(&g->c, g->now, g->armed, &a);
         ++i) {
        tact(g, &a);
    }
}

/* The node's answer to the write in hand. */
static void tans(rig_t *g, uint8_t status)
{
    rcnode_tans_t t;
    memset(&t, 0, sizeof t);
    t.hdr.type = RCNODE_T_SRV_TANS;
    t.tag = g_tun.tag;
    t.status = status;
    t.n = (status == RCNODE_TUN_DONE) ? (uint8_t)g_tun.chunk : 0u;
    uint8_t b[RCNODE_TANS_MAX];
    const size_t n = rcnode_enc_tans(&t, b, sizeof b);
    notify_cut(g, b, n);
}

static void trun(rig_t *g, uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        ++g->now;
        tstep(g);
        if (g->stream_ms != 0u && !g->stream_hold
            && g->c.win_st != SRV_WINS_OWED && g->c.win_st != SRV_WINS_NONE
            && (uint32_t)(g->now - g->stream_last) >= g->stream_ms) {
            send_win(g);
        }
        if (g_answer && g_tun.state == SRV_TUN_WAITING) {
            tans(g, g_answer_st);
        }
        if (srv_tun_take(&g_tun) != NULL) {
            ++g_ended;
            g_last_st = g_job.status;
            if (g_refill) {
                job(18u);
                CHECK(srv_tun_put(&g_tun, &g_job, g->now));
            }
        }
    }
}

/* A node with the stream at 20 packets a second, the tunnel attached. */
static void up_tun(rig_t *g)
{
    rig_init(g);
    g->old_node = false;
    g->stream_ms = 50u;
    srv_tun_init(&g_tun);
    srv_node_tun(&g->c, &g_tun);
    g_answer = true;
    g_refill = false;
    g_answer_st = RCNODE_TUN_DONE;
    g_ended = 0u;
    g_last_st = 0xFFu;
    g_kn = 0u;
    g_tn = 0u;
    trun(g, 300u);
    CHECK_EQ(g->c.win_st, SRV_WINS_ON);
}

TEST_CASE(a_batch_goes_as_the_keepalive_with_its_flags_and_clock)
{
    static rig_t g;
    up_tun(&g);
    const unsigned kas = g.c.kas;
    job(3u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    trun(&g, 60u);
    CHECK_EQ(g_tn, 1u);
    CHECK_EQ(g_tun_ka[0], 0u);
    CHECK_EQ(g_tun_clock[0], (uint16_t)g_tun_ms[0]);
    CHECK_EQ(g_ended, 1u);
    CHECK_EQ(g_last_st, SRV_TUN_DONE);
    CHECK_EQ(g_job.got, 3u);
    /* The SRV_TUN counted as the KEEPALIVE it stood for. */
    CHECK(g.c.kas > kas);
    CHECK(g.c.t_ka == g_tun_ms[0] || g.c.t_ka > g_tun_ms[0]);
    CHECK_EQ(g.c.wr_failed, 0u);
}

TEST_CASE(the_stop_flag_is_stamped_and_a_queued_batch_stays_back)
{
    static rig_t g;
    up_tun(&g);
    /* A batch queued, then the STOP latches before a KEEPALIVE is due. */
    g_answer = false;
    job(2u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    g.stopped = true;
    const unsigned tn = g_tn;
    trun(&g, 300u);
    CHECK_EQ(g_tn, tn);                       /* not sent */
    CHECK_EQ(g_ended, 1u);
    CHECK_EQ(g_last_st, SRV_TUN_NOT_SENT);
    CHECK(g.c.ka_stops >= 4u);                /* the KEEPALIVEs say STOP */
    /* While stopped a batch ends at once. */
    job(1u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    CHECK(srv_tun_take(&g_tun) == &g_job);
    CHECK_EQ(g_job.status, SRV_TUN_NOT_SENT);
    /* A SRV_TUN built while the panel stands stopped carries the flag:
     * the stamp is the KEEPALIVE's of that send. */
    g.stopped = false;
    trun(&g, 60u);
    g_answer = true;
    job(1u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    trun(&g, 60u);
    CHECK_EQ(g_tn, tn + 1u);
    CHECK_EQ(g_tun_ka[tn], 0u);
    rcnode_tun_t w;
    srv_tun_init(&g_tun);
    job(1u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    const uint16_t len = srv_tun_build(&g_tun, RCNODE_KA_STOP, 7u, 247u, g.now);
    CHECK_EQ(rcnode_dec_tun(g_tun.wire, len, &w), RCNODE_OK);
    CHECK_EQ(w.ka, RCNODE_KA_STOP);
}

TEST_CASE(a_control_stall_of_101ms_sends_no_batch)
{
    static rig_t g;
    up_tun(&g);
    job(1u);
    g.alive = false;          /* the last pass is 101ms old */
    const unsigned tn = g_tn;
    const unsigned kn = g_kn;
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    trun(&g, 101u);
    CHECK_EQ(g_tn, tn);
    CHECK_EQ(g_kn, kn);
    g.alive = true;           /* the pass comes again */
    trun(&g, 60u);
    CHECK_EQ(g_tn, tn + 1u);
    CHECK_EQ(g_last_st, SRV_TUN_DONE);
    /* A stall of 1000ms ends a queued batch unsent. */
    job(1u);
    g.alive = false;
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    trun(&g, 1000u);
    CHECK_EQ(g_last_st, SRV_TUN_NOT_SENT);
    CHECK_EQ(g_tn, tn + 1u);
}

/* Batches back to back for 3s at a write time of @p delay: every gap
 * between two KEEPALIVE-carrying writes under 150ms. */
static void cadence(uint32_t delay)
{
    static rig_t g;
    up_tun(&g);
    g.wr_delay = delay;
    g_refill = true;
    g_kn = 0u;
    g_tn = 0u;
    job(18u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    trun(&g, 3000u);
    CHECK(g_tn >= 10u);
    uint32_t worst = 0u;
    for (unsigned i = 1u; i < g_kn; ++i) {
        const uint32_t gap = g_ka_ms[i] - g_ka_ms[i - 1u];
        worst = gap > worst ? gap : worst;
    }
    CHECK(g_kn >= 3000u / (delay + 50u));
    CHECK(worst < 150u);
    CHECK_EQ(g.c.wr_failed, 0u);
}

TEST_CASE(keepalive_gaps_stay_under_150ms_with_batches_at_60ms_writes)
{
    cadence(60u);
}

TEST_CASE(keepalive_gaps_stay_under_150ms_with_batches_at_100ms_writes)
{
    cadence(100u);
}

TEST_CASE(the_link_lost_mid_batch_ends_it)
{
    static rig_t g;
    up_tun(&g);
    g_answer = false;
    job(30u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    trun(&g, 60u);
    CHECK_EQ(g_tun.state, SRV_TUN_WAITING);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    feed(&g, &e);
    trun(&g, 5u);
    CHECK_EQ(g_last_st, SRV_TUN_LINK_END);
    CHECK_EQ(g_ended, 1u);
}

TEST_CASE(a_node_without_the_stream_gets_no_batch)
{
    static rig_t g;
    rig_up(&g);               /* old_node: no stream, KA only */
    srv_tun_init(&g_tun);
    srv_node_tun(&g.c, &g_tun);
    g_answer = true;
    g_refill = false;
    g_ended = 0u;
    g_tn = 0u;
    job(1u);
    CHECK(srv_tun_put(&g_tun, &g_job, g.now));
    trun(&g, 999u);
    CHECK_EQ(g_tn, 0u);
    CHECK_EQ(g_ended, 0u);
    trun(&g, 1u);
    CHECK_EQ(g_ended, 1u);
    CHECK_EQ(g_last_st, SRV_TUN_NOT_SENT);
    srv_node_tun(NULL, &g_tun);
}

int main(void)
{
    RUN(a_batch_goes_as_the_keepalive_with_its_flags_and_clock);
    RUN(the_stop_flag_is_stamped_and_a_queued_batch_stays_back);
    RUN(a_control_stall_of_101ms_sends_no_batch);
    RUN(keepalive_gaps_stay_under_150ms_with_batches_at_60ms_writes);
    RUN(keepalive_gaps_stay_under_150ms_with_batches_at_100ms_writes);
    RUN(the_link_lost_mid_batch_ends_it);
    RUN(a_node_without_the_stream_gets_no_batch);
    return test_summary("srv_node_tun");
}
