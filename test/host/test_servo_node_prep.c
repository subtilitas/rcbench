/**
 * @file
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
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "servo_node_prep_rig.h"
#include "../../shared/ui/servo_node/servo_node_prep_test.h"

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
    in.stopped = false;
    in.halted = true;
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
    /* It stands until a person has seen it. */
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OWED);
    CHECK_EQ(far.keeps, 0u);
    CHECK(pr.bad);
    far.flash_n = n;
    snp_leave(&pr);
    CHECK_EQ(far.flash_n, 0u);
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    CHECK(!pr.bad);
}

/* The rail has to read what the run asked for. */
TEST_CASE(a_rail_at_another_voltage_is_no_rail)
{
    up(0u, 4u, 40u);
    far.rail_is = 8400u;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(!to_ready());
    CHECK_EQ(pr.why, SNP_NO_RAIL);
    CHECK_EQ(far.ports, 0u);
    CHECK(to_idle());
    CHECK(off());
}

/* Off is proven with every OFF taken, and 250ms of it. */
TEST_CASE(off_is_proven_with_every_off_taken_and_250ms_of_it)
{
    up(0u, 4u, 20u);
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    far.on_way_off = true;
    end(SNP_OK);
    run_for(3000u);
    CHECK(off());
    CHECK_EQ(pr.st, SNP_END);
    CHECK(!pr.proven);
    far.on_way_off = false;
    run_for(200u);
    CHECK(!pr.proven);
    run_for(200u);
    CHECK(pr.proven);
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
        const unsigned fault = RND(8u);
        switch (fault) {
        case 0u:                        /* the link */
            far.up = false;
            far.n = 0u;
            far.rail = far.accepted = false;
            far.ports = 0u;
            break;
        case 1u:                        /* STOP here, or there */
            far.stopped = RND(2u) == 0u;
            far.halted = !far.stopped;
            break;
        case 2u: ++far.trips; far.rail = false; far.ports = 0u; break;
        case 3u: nio_refuse = LINK_NACK_BAD_VALUE; break;
        case 4u: far.deaf_on = far.deaf_mv = true; break;
        case 6u:                        /* the IOmcu starts anew */
            far.iomcu_gone = true;
            far.rail = false;
            far.ports = 0u;
            memset(far.src, RCNODE_SSRC_BENCH, sizeof(far.src));
            break;
        case 7u: far.answer = OUTPUTS_NO_LINK; break;
        default: break;
        }
        for (unsigned n = RND(3u); n > 0u; --n) {       /* repeated frames */
            const snp_in_t in = in_now();
            snp_step(&pr, &in);
        }
        run_for(RND(3000u));
        if (fault == 6u) {
            far.iomcu_gone = false;
        }
        end(fault == 0u ? SNP_LINK : SNP_STOPPED);
        run_for(RND(2000u));
        nio_refuse = 0u;
        far.deaf_on = far.deaf_mv = false;
        far.answer = 0u;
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
        const uint16_t stood = far.set_mv;
        const bool own = !pr.owed && far.flash_n != 0u;
        far.up = far.accepted = true;
        far.stopped = far.halted = false;
        run_for(200u);
        for (int i = 0; i < 600 && far.flash_n != 0u; ++i) {
            run_for(100u);
        }
        if (fault == 3u && (stuck || snp_take_say(&pr) == SNP_SAY_STUCK)) {
            continue;                   /* refused three times: left, said */
        }
        const bool mv_ok = far.set_mv == 7400u
                           || (!own && far.set_mv == stood)
                           /* Deaf for more than 3s: left, and said. */
                           || (fault == 4u && far.set_mv == stood
                               && pr.say == (uint8_t)SNP_SAY_MV_LEFT);
        if (!as_before() || !src_back(k, src) || !mv_ok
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
    RUN(a_note_reads_whole_or_not_at_all);
    RUN(a_rail_at_another_voltage_is_no_rail);
    RUN(off_is_proven_with_every_off_taken_and_250ms_of_it);
    RUN(off_is_proven_after_an_on_on_its_way);
    RUN(any_fault_at_any_moment_ends_off_and_as_before);
    return test_summary("servo_node_prep");
}
