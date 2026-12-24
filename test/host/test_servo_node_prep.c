/**
 * @file test_servo_node_prep.c
 * @brief servo_node_prep.h against the node's IOmcu (node_iomcu_rig.h) and a
 *        node that takes each request @c far.lat ms after it was asked.
 *
 * The failures this is about: a change before the note is in the flash; a
 * port left with the run's binding, source or set point; one given back
 * with an output on, to another node, or over what a person changed; an
 * output on after an end; an end called proven by a frame from before the
 * OFFs.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_iomcu_rig.h"
#include "servo_node_prep.h"

#define ADDR  "A0:B1:C2:7F:3A:10 P"
#define ADDR2 "A0:B1:C2:7F:3A:11 P"
#define FRAME 20u

/** @brief The node and what the panel keeps. */
static struct {
    uint8_t    src[9];      /**< each channel's source */
    uint16_t   set_mv;      /**< the set point */
    bool       rail;        /**< on */
    uint16_t   ports;       /**< on */
    bool       up;          /**< the link */
    bool       accepted;    /**< its card was held on this link */
    bool       stopped;     /**< the panel's STOP */
    uint32_t   trips;       /**< counted */
    uint32_t   lat;         /**< ms from an ask to the node */
    bool       deaf_on;     /**< takes no ON */
    bool       deaf_mv;     /**< takes no set point */
    bool       deaf_src;    /**< takes no source */
    const char *addr;       /**< the bound node */
    srvn_req_t q[32];       /**< asked, on the way */
    uint32_t   at[32];      /**< when each arrives */
    unsigned   n;           /**< how many */
    uint8_t    flash[SNP_NOTE_MAX]; /**< the note */
    size_t     flash_n;     /**< its bytes */
    bool       full;        /**< the flash takes none */
    bool       job_due;     /**< a write posted */
    rio_bind_job_t job;     /**< it */
    unsigned   jobs;        /**< writes run */
    unsigned   ons;         /**< ONs taken */
    unsigned   bad;         /**< a rule broken */
} far;
static snp_t      pr;
static srv_view_t v;

static void far_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                    uint16_t b)
{
    (void)ctx;
    CHECK(far.n < 32u);
    if ((kind == SRVN_REQ_RAIL || kind == SRVN_REQ_PORT) && on != 0u
        && far.flash_n == 0u) {
        ++far.bad;                      /* an ON without its note */
    }
    if (far.up && far.n < 32u) {
        far.q[far.n] = (srvn_req_t){ .kind = (uint8_t)kind, .on = on,
                                      .a = a, .b = b };
        far.at[far.n++] = nio_now + far.lat;
    }
}

/* cppcheck-suppress constParameterCallback */
static bool far_write(void *ctx, rio_bind_job_t *job)
{
    (void)ctx;
    if (far.job_due) {
        return false;
    }
    far.job = *job;
    far.job_due = true;
    far.bad += far.flash_n == 0u ? 1u : 0u;     /* no note yet */
    return true;
}

static bool far_keep(void *ctx, const uint8_t *note, size_t n)
{
    (void)ctx;
    if (far.full && n != 0u) {
        return false;
    }
    memcpy(far.flash, note != NULL ? note : far.flash, n);
    far.flash_n = n;
    return true;
}

static const snp_io_t k_io = { far_ask, far_write, far_keep, NULL };

/** @brief The node takes what has arrived. */
static void far_take(void)
{
    unsigned left = 0u;
    for (unsigned i = 0u; i < far.n; ++i) {
        const srvn_req_t *q = &far.q[i];
        if ((int32_t)(nio_now - far.at[i]) < 0) {
            far.q[left] = *q;
            far.at[left++] = far.at[i];
            continue;
        }
        switch ((srvn_req_kind_t)q->kind) {
        case SRVN_REQ_RAIL:
            if (q->on == 0u || (!far.deaf_on && far.accepted)) {
                far.rail = q->on != 0u;
                far.ons += q->on;
            }
            break;
        case SRVN_REQ_PORT:
            if (q->on == 0u) {
                far.ports &= (uint16_t)~q->a;
            } else if (far.rail && !far.deaf_on) {
                far.ports |= q->a;
                ++far.ons;
            }
            break;
        case SRVN_REQ_SETMV:
            far.set_mv = far.deaf_mv ? far.set_mv : q->a;
            break;
        case SRVN_REQ_SOURCE:
            for (unsigned c = 0u; c < 9u && !far.deaf_src; ++c) {
                far.src[c] = (q->a & (1u << c)) != 0u ? q->on : far.src[c];
            }
            break;
        default:
            break;
        }
    }
    far.n = left;
}

static void see(void)
{
    memset(&v, 0, sizeof(v));
    v.fresh = v.win_fresh = v.pw_fresh = far.up;
    v.trips = far.trips;
    if (!far.up) {
        return;
    }
    v.f.flags = (uint16_t)((far.rail ? RCNODE_SF_RAIL : 0u)
                           | (far.accepted ? RCNODE_SF_ACCEPTED : 0u));
    v.f.port_on = far.ports;
    v.f.fitted = 0x1FFu;
    v.f.rail_mv = far.rail ? far.set_mv : 0u;
    v.pw.set_mv = far.set_mv;
    v.w.win.flags = RCNODE_SWF_PASS;
    for (unsigned c = 0u; c < 9u; ++c) {
        v.w.win.src |= (uint32_t)far.src[c] << (2u * c);
    }
    for (unsigned i = 0u; i < far.n; ++i) {
        v.off_open = v.off_open || srvn_req_is_off(&far.q[i]);
    }
}

static snp_in_t in_now(void)
{
    see();
    const snp_in_t in = { &v, far.up ? &nio_rio.snap : NULL, far.addr,
                          far.stopped, false, nio_now };
    return in;
}

/** @brief @p ms of it all. */
static void run_for(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += FRAME) {
        nio_run(FRAME);
        far_take();
        if (far.job_due) {
            rio_bind_res_t res;
            far.job_due = false;
            ++far.jobs;
            if (far.rail || far.ports != 0u) {
                ++far.bad;              /* the binding changed with power on */
            }
            nio_cost = 2u * far.lat;
            rio_bind_run(&nio_rio, &far.job, 1000u, 2000u, nio_now, &res);
            snp_written(&pr, &res);
            far_take();
        } else if (far.up) {
            (void)rio_step(&nio_rio, nio_now);
        }
        const snp_in_t in = in_now();
        snp_step(&pr, &in);
    }
}

/** @brief A node as somebody left it: @p port_k on a programming port,
 *         @p slot_k on OUTPUTS, S3's receiver passed through. */
static uint16_t s_slots[LINK_OS_ALL], s_cfg[LINK_CC_ALL];
static uint16_t s_prog[LINK_PG_REGS];

static void remember(void)
{
    memcpy(s_slots, nio.slots, sizeof(s_slots));
    memcpy(s_cfg, nio.cfg, sizeof(s_cfg));
    prog_port_read(&nio.prog, 0u, LINK_PG_REGS, s_prog);
}

static void up(unsigned port_k, uint16_t slot_ks, uint32_t lat)
{
    memset(&far, 0, sizeof(far));
    far.lat = lat;
    far.up = far.accepted = true;
    far.addr = ADDR;
    far.set_mv = 7400u;
    memset(far.src, RCNODE_SSRC_BENCH, sizeof(far.src));
    nio_fresh((uint16_t)OUTBIND_BOARD_RSN9, 0xFFFFF000u);  /* over the wrap */
    if (slot_ks != 0u) {
        CHECK_EQ(nio_bind_servo(slot_ks), OUTPUTS_OK);
    }
    if (port_k != 0u) {
        CHECK_EQ(nio_prog_pin(0u, port_k), 0);
    }
    nio_read_all();
    remember();
    snp_init(&pr, &k_io, NULL, 0u);
}

/** @brief Whether the binding stands as remember() found it. */
static bool as_before(void)
{
    uint16_t now[LINK_PG_REGS];
    prog_port_read(&nio.prog, 0u, LINK_PG_REGS, now);
    now[LINK_PG_FLAGS] = s_prog[LINK_PG_FLAGS];
    return memcmp(s_slots, nio.slots, sizeof(s_slots)) == 0
           && memcmp(s_cfg, nio.cfg, sizeof(s_cfg)) == 0
           && memcmp(s_prog, now, sizeof(now)) == 0;
}

static snp_why_t begin(unsigned k, snp_for_t what, uint16_t mv)
{
    const snp_in_t in = in_now();
    return snp_begin(&pr, &in, k, what, mv);
}

static void end(snp_why_t why)
{
    const snp_in_t in = in_now();
    snp_end(&pr, &in, why);
}

static bool off(void)
{
    return !far.rail && far.ports == 0u;
}

/** @brief To READY, 30s at most. */
static bool to_ready(void)
{
    for (int i = 0; i < 300 && snp_preparing(&pr); ++i) {
        run_for(100u);
    }
    return pr.st == SNP_READY;
}

/** @brief The way back to its end, 40s at most. */
static bool to_idle(void)
{
    for (int i = 0; i < 400 && snp_working(&pr); ++i) {
        run_for(100u);
    }
    return !snp_working(&pr);
}

/* Each way a port can stand before: set up, then as it was. */
TEST_CASE(a_port_is_set_up_and_given_back)
{
    static const struct {
        unsigned port_k;     /* on PROG PORT 1 */
        uint16_t slot_ks;    /* on OUTPUTS */
        uint8_t  src;        /* the source of S3 */
        snp_for_t what;
    } k[] = {
        { 0u, 0u, RCNODE_SSRC_BENCH, SNP_FOR_PORT },
        { 3u, 0u, RCNODE_SSRC_BENCH, SNP_FOR_PORT },
        { 0u, 0u, RCNODE_SSRC_PASS, SNP_FOR_PORT },
        { 5u, 0x00Cu, RCNODE_SSRC_BENCH, SNP_FOR_PORT },
        { 0u, 0x004u, RCNODE_SSRC_BENCH, SNP_FOR_SLOT },
        { 3u, 0x013u, RCNODE_SSRC_BENCH, SNP_FOR_SLOT },
        { 0u, 0u, RCNODE_SSRC_OFF, SNP_FOR_SLOT },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (uint32_t lat = 30u; lat <= 140u; lat += 55u) {
            up(k[i].port_k, k[i].slot_ks, lat);
            far.src[2] = k[i].src;
            CHECK_EQ(begin(3u, k[i].what, 5000u), SNP_OK);
            CHECK(snp_preparing(&pr));
            CHECK(to_ready());
            const bool slot = k[i].what == SNP_FOR_SLOT;
            CHECK_EQ(far.src[2], RCNODE_SSRC_BENCH);
            CHECK_EQ(nio_owners(3u), 1u);
            CHECK_EQ(rio_snap_pport(&nio_rio.snap, nio_gpio(3u))
                         == RIO_NO_PPORT, slot);
            /* TEST switches its rail itself. */
            CHECK_EQ(far.rail, !slot);
            CHECK_EQ(far.ports, slot ? 0u : 4u);
            CHECK_EQ(far.set_mv, slot ? 7400u : 5000u);
            /* The run's own range on the port. */
            const uint16_t us[2] = { 900u, 2100u };
            const uint8_t pp = rio_snap_pport(&nio_rio.snap, nio_gpio(3u));
            if (!slot) {
                far.rail = false;
                CHECK_EQ(nio_prog_put(LINK_PG_REG(pp, LINK_PG_MIN_US), 2u,
                                      us), 0);
                far.rail = true;
            }
            end(SNP_OK);
            CHECK(to_idle());
            CHECK(off());
            CHECK(pr.proven);
            CHECK(as_before());
            CHECK_EQ(far.src[2], k[i].src);
            CHECK_EQ(far.set_mv, 7400u);
            CHECK_EQ(far.flash_n, 0u);
            CHECK_EQ(far.bad, 0u);
            CHECK_EQ(snp_take_say(&pr), SNP_SAY_NONE);
            CHECK(!snp_owed(&pr));
        }
    }
}

/* Four ports in use: one is borrowed and goes back to its own pin. */
TEST_CASE(a_borrowed_port_goes_back_to_its_pin)
{
    up(1u, 0u, 40u);
    static const uint16_t servo = LINK_PG_FN_SERVO_PWM;
    for (unsigned q = 1u; q < LINK_PG_PORTS_MAX; ++q) {
        CHECK_EQ(nio_prog_put(LINK_PG_FUNC(q), 1u, &servo), 0);
        CHECK_EQ(nio_prog_pin((uint8_t)q, q + 1u), 0);
    }
    nio_read_all();
    remember();
    CHECK_EQ(begin(9u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    CHECK_EQ(nio_owners(9u), 1u);
    CHECK_EQ(far.ports, 256u);
    end(SNP_OK);
    CHECK(to_idle());
    CHECK(as_before());
}

/* What is no servo's is never moved, and nothing is asked for it. */
TEST_CASE(a_pin_that_is_no_servos_is_refused)
{
    static const uint16_t dshot = LINK_PG_FN_DSHOT300;
    up(0u, 0u, 40u);
    CHECK_EQ(nio_prog_put(LINK_PG_FUNC(0u), 1u, &dshot), 0);
    CHECK_EQ(nio_prog_pin(0u, 3u), 0);
    nio_read_all();
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_THROTTLE);
    CHECK_EQ(begin(3u, SNP_FOR_SLOT, 5000u), SNP_THROTTLE);

    up(0u, 4u, 40u);
    rio_snap_t *s = &nio_rio.snap;
    unsigned slot = 0u;
    while (s->out[slot * LINK_OS_STRIDE + LINK_OS_PIN] != nio_gpio(3u)) {
        ++slot;
    }
    uint16_t *r = &s->out[slot * LINK_OS_STRIDE];
    const unsigned ch = LINK_OS_FIRST(r[LINK_OS_RANGE]);
    s->cfg[ch * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_THROTTLE);
    CHECK_EQ(begin(3u, SNP_FOR_SLOT, 5000u), SNP_THROTTLE);
    s->cfg[ch * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(ch, 2u);
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OTHER_DRV);
    r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(ch, 1u);
    static const uint16_t k_drv[] = { LINK_DRIVER_PPM, LINK_DRIVER_SBUS,
                                      LINK_DRIVER_DSHOT,
                                      LINK_DRIVER_DSHOT_BIDIR };
    for (int i = 0; i < 4; ++i) {
        r[LINK_OS_DRIVER] = k_drv[i];
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u),
                 i < 2 ? SNP_OTHER_DRV : SNP_THROTTLE);
        CHECK_EQ(begin(3u, SNP_FOR_SLOT, 5000u),
                 i < 2 ? SNP_OTHER_DRV : SNP_THROTTLE);
    }
    r[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    snp_in_t in = in_now();
    v.pw.bec = 4u;
    CHECK_EQ(snp_begin(&pr, &in, 3u, SNP_FOR_PORT, 5000u), SNP_FED);
    CHECK_EQ(snp_plan(&in, 4u, SNP_FOR_PORT, 5000u, NULL), SNP_OK);
    v.pw.bec = 0u;
    s->id[LINK_ID_HARDWARE] = 3u;
    CHECK_EQ(snp_plan(&in, 3u, SNP_FOR_PORT, 5000u, NULL), SNP_BOARD);
    s->id[LINK_ID_HARDWARE] = OUTBIND_BOARD_RSN9;
    CHECK_EQ(snp_plan(&in, 0u, SNP_FOR_PORT, 5000u, NULL), SNP_NOT_READ);
    CHECK_EQ(snp_plan(&in, 10u, SNP_FOR_PORT, 5000u, NULL), SNP_NOT_READ);
    in.now_ms += RIO_SNAP_STALE_MS + 100u;
    CHECK_EQ(snp_plan(&in, 3u, SNP_FOR_PORT, 5000u, NULL), SNP_NOT_READ);
    in = in_now();
    in.stopped = true;
    CHECK_EQ(snp_begin(&pr, &in, 3u, SNP_FOR_PORT, 5000u), SNP_STOPPED);
    CHECK(!snp_working(&pr));
    CHECK_EQ(far.n, 0u);
    CHECK_EQ(far.flash_n, 0u);
    CHECK_EQ(far.jobs, 0u);
}

/* A step the node does not take ends it: off, and back as it was. */
TEST_CASE(a_step_not_taken_ends_it)
{
    for (int i = 0; i < 6; ++i) {
        up(0u, 4u, 80u);
        far.src[2] = i == 1 ? RCNODE_SSRC_PASS : RCNODE_SSRC_BENCH;
        static const snp_why_t k_why[] = {
            SNP_NO_NOTE, SNP_NO_SOURCE, SNP_REFUSED, SNP_NO_VOLT,
            SNP_NO_RAIL, SNP_STOPPED };
        far.full = i == 0;
        far.deaf_src = i == 1;
        nio_refuse = i == 2 ? LINK_NACK_BAD_VALUE : 0u;
        far.deaf_mv = i == 3;
        far.deaf_on = i == 4;
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        if (i == 5) {
            run_for(1000u);
            end(SNP_STOPPED);
        }
        CHECK(!to_ready());
        CHECK_EQ(pr.why, k_why[i]);
        nio_refuse = 0u;
        CHECK(to_idle());
        CHECK(off());
        CHECK(i == 5 || far.ons == 0u);
        CHECK(as_before());
        CHECK_EQ(far.set_mv, 7400u);
        CHECK_EQ(far.flash_n, 0u);
        CHECK_EQ(far.bad, 0u);
    }
}

/* What was on when the hold ended goes off before anything is changed. */
TEST_CASE(what_was_on_goes_off_first)
{
    up(0u, 0u, 100u);
    far.rail = true;
    far.ports = 0x081u;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    CHECK_EQ(far.ports, 4u);
    CHECK_EQ(far.bad, 0u);
    end(SNP_OK);
    CHECK(to_idle());
    CHECK(off());                       /* and stays off */
}

/* The link gone at READY: the note stays, and goes back once the same node
 * is linked, accepted, SAFE and off; the panel restarted meanwhile or not. */
TEST_CASE(a_lost_link_owes_the_way_back)
{
    for (int restart = 0; restart < 2; ++restart) {
        up(0u, 4u, 60u);
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        CHECK(to_ready());
        far.up = false;
        far.n = 0u;
        far.rail = false;               /* the node without its panel */
        far.ports = 0u;
        end(SNP_LINK);
        run_for(200u);
        CHECK(!snp_working(&pr));
        CHECK(!pr.proven);
        CHECK(snp_owed(&pr));
        CHECK(!as_before());
        if (restart != 0) {
            uint8_t b[SNP_NOTE_MAX];
            memcpy(b, far.flash, sizeof(b));
            snp_init(&pr, &k_io, b, far.flash_n);
            CHECK(snp_owed(&pr));
        }
        CHECK_EQ(begin(4u, SNP_FOR_PORT, 5000u), SNP_OWED);
        const unsigned jobs = far.jobs;
        far.up = true;
        far.accepted = false;
        far.addr = ADDR2;
        run_for(5000u);
        far.accepted = true;            /* another node */
        run_for(5000u);
        far.addr = ADDR;
        far.accepted = false;           /* the same, its card not held */
        run_for(5000u);
        far.accepted = true;
        far.rail = true;                /* a person's rail is on */
        run_for(5000u);
        far.rail = false;
        far.stopped = true;
        run_for(5000u);
        CHECK_EQ(far.jobs, jobs);
        CHECK(snp_owed(&pr));
        far.stopped = false;
        run_for(100u);
        CHECK(to_idle());
        CHECK(!snp_owed(&pr));
        CHECK(as_before());
        CHECK_EQ(far.set_mv, 7400u);
        CHECK_EQ(far.flash_n, 0u);
        CHECK_EQ(snp_take_say(&pr), SNP_SAY_BACK);
        CHECK_EQ(snp_take_say(&pr), SNP_SAY_NONE);
    }
}

/* A person changed the port meanwhile: nothing is given back. */
TEST_CASE(what_a_person_changed_is_left)
{
    up(0u, 4u, 40u);
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    far.up = far.rail = false;
    far.ports = 0u;
    end(SNP_LINK);
    run_for(200u);
    CHECK_EQ(nio_prog_pin(0u, 7u), 0);  /* PROG PORT 1 to S7 */
    far.up = true;
    const unsigned jobs = far.jobs;
    run_for(200u);
    CHECK(to_idle());
    CHECK_EQ(far.jobs, jobs);
    CHECK_EQ(nio_owners(7u), 1u);
    CHECK_EQ(snp_take_say(&pr), SNP_SAY_CHANGED);
    CHECK_EQ(far.flash_n, 0u);
    CHECK(!snp_owed(&pr));
}

/* The IOmcu refuses the way back: three times, then it is said. */
TEST_CASE(a_way_back_that_is_refused_is_said)
{
    up(0u, 4u, 40u);
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    nio_refuse = LINK_NACK_BAD_VALUE;
    end(SNP_OK);
    run_for(40000u);
    CHECK_EQ(far.jobs, 1u + SNP_TRIES);
    CHECK_EQ(snp_take_say(&pr), SNP_SAY_STUCK);
    CHECK_EQ(far.flash_n, 0u);
    CHECK(off());
    nio_refuse = 0u;
}

/* A person leaves the port as it is. */
TEST_CASE(a_person_leaves_it_as_it_is)
{
    up(0u, 0u, 40u);
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    snp_leave(&pr);                      /* not while it works */
    CHECK(to_ready());
    far.up = far.rail = false;
    far.ports = 0u;
    end(SNP_LINK);
    run_for(200u);
    CHECK(snp_owed(&pr));
    snp_leave(&pr);
    CHECK(!snp_owed(&pr));
    CHECK_EQ(far.flash_n, 0u);
}

/* The note through its bytes; every byte changed and every length cut is
 * refused, and one that does not read is never given back. */
TEST_CASE(a_note_reads_whole_or_not_at_all)
{
    up(5u, 0x00Cu, 40u);
    snp_note_t a, b;
    const snp_in_t in = in_now();
    CHECK_EQ(snp_plan(&in, 3u, SNP_FOR_PORT, 5000u, &a), SNP_OK);
    CHECK(a.n >= 3u);
    uint8_t buf[SNP_NOTE_MAX];
    const size_t n = snp_note_put(&a, buf);
    CHECK(n <= SNP_NOTE_MAX);
    CHECK(snp_note_get(buf, n, &b));
    CHECK_STR_EQ(a.addr, b.addr);
    CHECK_EQ(memcmp(&a.was, &b.was, sizeof(a.was)), 0);
    CHECK_EQ(a.mv_was, b.mv_was);
    CHECK_EQ(a.loose, b.loose);
    CHECK_EQ(a.src, b.src);
    for (size_t i = 0u; i < n; ++i) {
        buf[i] ^= 0x21u;
        CHECK(!snp_note_get(buf, n, &b));
        CHECK(!snp_note_get(buf, i, &b));
        buf[i] ^= 0x21u;
    }
    buf[7] ^= 1u;
    snp_init(&pr, &k_io, buf, n);
    CHECK(pr.bad);
    CHECK(!snp_owed(&pr));
    run_for(3000u);
    CHECK_EQ(far.jobs, 0u);
    CHECK(as_before());
    /* The next one takes its place. */
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    CHECK(!pr.bad);
}

/* An ON on its way as the end comes: off is proven after it, not before. */
TEST_CASE(off_is_proven_after_an_on_on_its_way)
{
    for (uint32_t after = 0u; after < 400u; after += FRAME) {
        up(3u, 0u, 140u);
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        for (int i = 0; i < 2000 && pr.st != SNP_RAIL; ++i) {
            run_for(FRAME);
        }
        CHECK_EQ(pr.st, SNP_RAIL);
        run_for(after);
        end(SNP_STOPPED);
        for (int i = 0; i < 400 && !pr.proven; ++i) {
            run_for(FRAME);
        }
        CHECK(pr.proven);
        const unsigned ons = far.ons;
        CHECK(off());
        run_for(1000u);
        CHECK(off());
        CHECK_EQ(far.ons, ons);
    }
}

/* Any port, any state before, any fault at any moment, link times 30 to
 * 140ms, the panel restarted or not: in the end everything is off and the
 * port as it was. */
TEST_CASE(any_fault_at_any_moment_ends_off_and_as_before)
{
    uint32_t r = 77u;
    for (int walk = 0; walk < 400; ++walk) {
#define RND(n) (r = r * 1103515245u + 12345u, (r >> 16) % (n))
        const unsigned port_k = RND(10u);
        uint16_t slots = (uint16_t)(RND(512u) & RND(512u));
        slots = (uint16_t)(slots
                           & ~(port_k != 0u ? 1u << (port_k - 1u) : 0u));
        const unsigned k = 1u + RND(9u);
        up(port_k, slots, 30u + RND(111u));
        far.src[k - 1u] = (uint8_t)(slots == 0u && port_k != k
                                        ? RND(3u) : RCNODE_SSRC_BENCH);
        const uint8_t src = far.src[k - 1u];
        far.rail = RND(4u) == 0u;
        far.ports = (uint16_t)(far.rail ? RND(512u) : 0u);
        const snp_for_t what = RND(4u) == 0u ? SNP_FOR_SLOT : SNP_FOR_PORT;
        const snp_why_t w = begin(k, what, 5000u);
        CHECK_EQ(w, SNP_OK);
        run_for(RND(9000u));
        const unsigned fault = RND(6u);
        switch (fault) {
        case 0u:                        /* the link */
            far.up = false;
            far.n = 0u;
            far.rail = far.accepted = false;
            far.ports = 0u;
            break;
        case 1u: far.stopped = true; break;
        case 2u: ++far.trips; far.rail = false; far.ports = 0u; break;
        case 3u: nio_refuse = LINK_NACK_BAD_VALUE; break;
        case 4u: far.deaf_on = far.deaf_mv = true; break;
        default: break;
        }
        run_for(RND(3000u));
        end(fault == 0u ? SNP_LINK : SNP_STOPPED);
        run_for(RND(2000u));
        nio_refuse = 0u;
        far.deaf_on = far.deaf_mv = false;
        run_for(1500u);
        if (!off()) {
            T_FAIL("walk %d fault %u: on after its end", walk, fault);
        }
        const bool stuck = snp_take_say(&pr) == SNP_SAY_STUCK;
        if (RND(3u) == 0u && !far.job_due && !pr.posted) {
            uint8_t b[SNP_NOTE_MAX];
            memcpy(b, far.flash, sizeof(b));
            snp_init(&pr, &k_io, b, far.flash_n);
        }
        far.up = far.accepted = true;
        far.stopped = false;
        run_for(200u);
        for (int i = 0; i < 600 && far.flash_n != 0u; ++i) {
            run_for(100u);
        }
        if (fault == 3u && (stuck || snp_take_say(&pr) == SNP_SAY_STUCK)) {
            continue;                   /* refused three times: left, said */
        }
        if (!as_before() || far.src[k - 1u] != src || far.set_mv != 7400u
            || far.flash_n != 0u || far.bad != 0u || !off()) {
            T_FAIL("walk %d fault %u S%u: before %d src %u mv %u note %u "
                   "bad %u st %u say %u", walk, fault, k, as_before(),
                   far.src[k - 1u], far.set_mv, (unsigned)far.flash_n,
                   far.bad, pr.st, pr.say);
            return;
        }
    }
#undef RND
}

int main(void)
{
    RUN(a_port_is_set_up_and_given_back);
    RUN(a_borrowed_port_goes_back_to_its_pin);
    RUN(a_pin_that_is_no_servos_is_refused);
    RUN(a_step_not_taken_ends_it);
    RUN(what_was_on_goes_off_first);
    RUN(a_lost_link_owes_the_way_back);
    RUN(what_a_person_changed_is_left);
    RUN(a_way_back_that_is_refused_is_said);
    RUN(a_person_leaves_it_as_it_is);
    RUN(a_note_reads_whole_or_not_at_all);
    RUN(off_is_proven_after_an_on_on_its_way);
    RUN(any_fault_at_any_moment_ends_off_and_as_before);
    return test_summary("servo_node_prep");
}
