/**
 * @file test_servo_node_prep_back.c
 * @brief servo_node_prep.h's way back when it does not follow at once, or is
 *        not taken (servo_node_prep_rig.h).
 *
 * The failures this is about: a port given back to another node, with an
 * output on, or over what a person changed; a set point raised that a person
 * lowered; a port that is tried for ever, or given back twice; a source left
 * at PASS-THROUGH that was OFF.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_prog.h"
#include "servo_node_prep_rig.h"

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
        const unsigned jobs = far.jobs, asks = far.asks;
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
        far.ports = 0x100u;             /* a port alone */
        run_for(5000u);
        far.ports = 0u;
        far.armed = true;               /* ARMED with everything off */
        run_for(5000u);
        far.armed = false;
        far.busy = true;                /* a session or a run of its own */
        run_for(5000u);
        far.busy = false;
        far.stopped = true;
        run_for(5000u);
        CHECK_EQ(far.asks, asks);
        CHECK_EQ(far.jobs, jobs);
        CHECK(snp_owed(&pr));
        far.stopped = false;
        run_for(100u);
        CHECK(to_idle());
        CHECK(!snp_owed(&pr));
        CHECK(as_before());
        CHECK_EQ(far.set_mv, 5000u);    /* later it is never raised */
        CHECK_EQ(far.flash_n, 0u);
        CHECK_EQ(snp_take_say(&pr), SNP_SAY_MV_LEFT);
        CHECK_EQ(pr.say_k, 3u);
        CHECK_EQ(pr.say_is, 5000u);
        CHECK_EQ(pr.say_was, 7400u);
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

/* Later nobody knows whose set point stands: it goes down or stays. */
TEST_CASE(an_owed_note_never_raises_the_set_point)
{
    static const struct {
        snp_for_t what;
        uint16_t  was, is, then;
        uint8_t   say;
    } k[] = {
        { SNP_FOR_SLOT, 8400u, 5000u, 5000u, SNP_SAY_MV_LEFT },
        { SNP_FOR_SLOT, 5000u, 8400u, 5000u, SNP_SAY_MV_DOWN },
        { SNP_FOR_SLOT, 7400u, 7400u, 7400u, SNP_SAY_BACK },
        { SNP_FOR_PORT, 8400u, 5000u, 5000u, SNP_SAY_MV_LEFT },
        { SNP_FOR_PORT, 4800u, 5000u, 4800u, SNP_SAY_MV_DOWN },
        { SNP_FOR_PORT, 4800u, 6000u, 6000u, SNP_SAY_MV_LEFT }, /* another's */
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        up(0u, 4u, 40u);
        far.set_mv = k[i].was;
        lost_at_ready(3u, k[i].what);
        far.set_mv = k[i].is;
        far.up = true;
        run_for(100u);
        CHECK(to_idle());
        CHECK_EQ(far.set_mv, k[i].then);
        CHECK_EQ(snp_take_say(&pr), k[i].say);
        if (k[i].say != SNP_SAY_BACK) {
            CHECK_EQ(pr.say_is, k[i].is);
            CHECK_EQ(pr.say_was, k[i].was);
        }
        CHECK(as_before());
        CHECK_EQ(far.flash_n, 0u);
    }
}

/* The run's own end knows its last step, for TEST too; a value a person set
 * after it stands, set while the outputs go off or later. */
TEST_CASE(the_runs_own_end_puts_back_its_own_step)
{
    for (int person = 0; person < 3; ++person) {
        up(0u, 4u, 40u);
        far.set_mv = 8400u;
        CHECK_EQ(begin(3u, SNP_FOR_SLOT, 5000u), SNP_OK);
        CHECK(to_ready());
        far.set_mv = 6000u;             /* a step of TEST */
        run_for(200u);
        end(SNP_OK);
        if (person != 1) {
            for (int i = 0; i < 200 && pr.st != SNP_B_READ; ++i) {
                run_for(FRAME);
            }
            CHECK_EQ(pr.st, SNP_B_READ);
        }
        far.set_mv = person != 0 ? 5000u : far.set_mv;
        CHECK(to_idle());
        CHECK_EQ(far.set_mv, person != 0 ? 5000u : 8400u);
        CHECK_EQ(snp_take_say(&pr), person != 0 ? SNP_SAY_MV_LEFT
                                                : SNP_SAY_NONE);
    }
}

/* A source that a person changed since stands. */
TEST_CASE(a_source_that_was_changed_is_left)
{
    up(0u, 0u, 40u);
    far.src[2] = RCNODE_SSRC_PASS;
    lost_at_ready(3u, SNP_FOR_PORT);
    CHECK_EQ(nio_prog_pin(0u, 0u), 0);
    far.src[2] = RCNODE_SSRC_OFF;
    far.up = true;
    run_for(100u);
    CHECK(to_idle());
    CHECK_EQ(far.src[2], RCNODE_SSRC_OFF);
    CHECK_EQ(far.srcs, 1u);             /* the run's own */
}

/* A person freed the port and bound its pin elsewhere: every register of the
 * note stands as it was, and still nothing is given back. */
TEST_CASE(a_pin_bound_elsewhere_is_left)
{
    for (int slot = 0; slot < 2; ++slot) {
        up(0u, 0u, 40u);
        far.src[2] = RCNODE_SSRC_PASS;
        lost_at_ready(3u, SNP_FOR_PORT);
        CHECK_EQ(nio_prog_pin(0u, 0u), 0);
        if (slot != 0) {
            CHECK_EQ(nio_bind_servo(4u), OUTPUTS_OK);
        } else {
            static const uint16_t servo = LINK_PG_FN_SERVO_PWM;
            CHECK_EQ(nio_prog_put(LINK_PG_FUNC(1u), 1u, &servo), 0);
            CHECK_EQ(nio_prog_pin(1u, 3u), 0);
        }
        far.src[2] = RCNODE_SSRC_BENCH;
        far.up = true;
        run_for(100u);
        CHECK(to_idle());
        CHECK_EQ(snp_take_say(&pr), SNP_SAY_CHANGED);
        CHECK_EQ(nio_owners(3u), 1u);
        CHECK_EQ(far.srcs, 1u);
        CHECK_EQ(far.flash_n, 0u);
        CHECK(!snp_owed(&pr));
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    }
}

/* A source or a set point the node refuses: three tries 5s apart, then it is
 * said. */
TEST_CASE(a_value_that_is_refused_is_left_after_three_tries)
{
    for (int mv = 0; mv < 2; ++mv) {
        up(0u, 0u, 40u);
        far.src[2] = mv != 0 ? RCNODE_SSRC_BENCH : RCNODE_SSRC_PASS;
        far.set_mv = 4800u;
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        CHECK(to_ready());
        far.deaf_src = mv == 0;
        far.deaf_mv = mv != 0;
        const unsigned srcs = far.srcs, mvs = far.mvs;
        end(SNP_OK);
        CHECK(to_idle());
        CHECK(snp_owed(&pr));
        const uint32_t from = nio_now;
        for (int i = 0; i < 1000 && far.flash_n != 0u; ++i) {
            run_for(100u);
        }
        CHECK(nio_now - from >= 2u * SNP_AGAIN_MS);
        CHECK_EQ(snp_take_say(&pr), SNP_SAY_STUCK);
        CHECK_EQ(far.srcs - srcs, mv != 0 ? 0u : SNP_TRIES);
        CHECK_EQ(far.mvs - mvs, mv != 0 ? SNP_TRIES : 0u);
        CHECK(off());
    }
}

/* No answer, and a session at the tunnel, are no refusals: the note waits. */
TEST_CASE(a_write_that_never_arrived_is_no_refusal)
{
    static const struct {
        uint8_t result, gate;
    } k[] = {
        { OUTPUTS_NO_LINK, RIO_BIND_SENT },
        { OUTPUTS_REFUSED, RIO_BIND_SESSION },
    };
    for (size_t i = 0u; i < 2u; ++i) {
        up(0u, 4u, 40u);
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        CHECK(to_ready());
        far.answer = k[i].result;
        far.gate = k[i].gate;
        const unsigned jobs = far.jobs;
        const uint32_t from = nio_now;
        end(SNP_OK);
        run_for(60000u);
        CHECK(far.jobs - jobs > SNP_TRIES);
        CHECK(far.jobs - jobs <= (nio_now - from) / SNP_AGAIN_MS + 1u);
        CHECK(snp_owed(&pr) || snp_working(&pr));
        CHECK_EQ(snp_take_say(&pr), SNP_SAY_NONE);
        far.answer = 0u;
        run_for(6000u);
        CHECK(to_idle());
        CHECK(as_before());
        CHECK_EQ(far.flash_n, 0u);
    }
}

/* The node without its IOmcu reads no source at all: that is no answer. */
TEST_CASE(a_source_not_read_is_waited_for)
{
    up(0u, 0u, 40u);
    far.src[2] = RCNODE_SSRC_PASS;
    far.iomcu_gone = true;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_NOT_READ);
    far.iomcu_gone = false;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK_EQ(pr.note.src, RCNODE_SSRC_PASS);
    CHECK(to_ready());
    end(SNP_OK);
    for (int i = 0; i < 2000 && pr.st != SNP_B_SOURCE; ++i) {
        run_for(FRAME);
    }
    CHECK_EQ(pr.st, SNP_B_SOURCE);
    far.src[2] = RCNODE_SSRC_BENCH;     /* its IOmcu starts anew */
    far.n = 0u;
    far.iomcu_gone = true;
    run_for(20000u);
    CHECK(far.flash_n != 0u);
    CHECK_EQ(pr.tries, 0u);
    far.iomcu_gone = false;
    run_for(6000u);
    CHECK(to_idle());
    CHECK_EQ(far.src[2], RCNODE_SSRC_PASS);
    CHECK_EQ(far.flash_n, 0u);
}

/* A port that was OFF ends OFF: the node put it on PASS-THROUGH by itself
 * while the link was gone, or does so 1300ms after the OFF; or a person chose
 * it after freeing the pin, which the notice names. */
TEST_CASE(a_port_that_was_off_ends_off)
{
    for (int how = 0; how < 3; ++how) {
        up(0u, 0u, 40u);
        far.src[2] = RCNODE_SSRC_OFF;
        CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
        CHECK(to_ready());
        if (how == 2) {
            far.up = far.rail = false;
            far.ports = 0u;
            far.n = 0u;
            end(SNP_LINK);
            run_for(200u);
            CHECK_EQ(nio_prog_pin(0u, 0u), 0);
            far.src[2] = RCNODE_SSRC_PASS;
            far.up = true;
            run_for(100u);
        } else {
            end(SNP_OK);
            for (int i = 0; i < 2000 && pr.st != SNP_B_SOURCE; ++i) {
                run_for(FRAME);
            }
            CHECK_EQ(pr.st, SNP_B_SOURCE);
        }
        if (how == 0) {
            far.up = false;
            far.n = 0u;
            run_for(300u);
            CHECK_EQ(far.src[2], RCNODE_SSRC_PASS);
            far.up = true;
            run_for(100u);
        } else if (how == 1) {
            for (int i = 0; i < 100 && far.src[2] != RCNODE_SSRC_OFF; ++i) {
                run_for(FRAME);
            }
            const uint32_t from = nio_now;
            while (nio_now - from < 1300u) {
                run_for(FRAME);
            }
            CHECK_EQ(pr.st, SNP_B_SOURCE);          /* it still stands */
            far.src[2] = RCNODE_SSRC_PASS;
        }
        CHECK(to_idle());
        CHECK_EQ(far.src[2], RCNODE_SSRC_OFF);
        CHECK_EQ(far.flash_n, 0u);
        CHECK_EQ(snp_take_say(&pr), how == 1 ? SNP_SAY_BACK
                                             : SNP_SAY_MV_LEFT);
        CHECK(pr.say_off);
        CHECK_EQ(pr.say_k, 3u);
        CHECK(how == 2 || as_before());
    }
}

/* A person leaves the port while the panel tries it once more: nothing of it
 * comes back. */
TEST_CASE(a_port_left_while_it_goes_back_stays_left)
{
    for (uint32_t at = 0u; at < 1200u; at += 100u) {
        up(0u, 4u, 60u);
        lost_at_ready(3u, SNP_FOR_PORT);
        far.up = true;
        run_for(20u);
        CHECK(snp_working(&pr));
        CHECK(snp_owed(&pr));               /* it is said all the while */
        CHECK(!snp_returns(&pr));
        run_for(at);
        if (!snp_owed(&pr)) {
            continue;                       /* it was back before */
        }
        snp_leave(&pr);
        CHECK(!snp_owed(&pr));
        CHECK(to_idle());
        run_for(6000u);
        CHECK(!snp_working(&pr));
        CHECK_EQ(far.flash_n, 0u);
        CHECK_EQ(far.mvs, 1u);              /* the run's own */
    }
}

/* A flash that does not erase: the note is marked, tried again, and never
 * given back a second time. */
TEST_CASE(a_note_given_back_is_not_given_back_twice)
{
    up(0u, 4u, 40u);
    far.set_mv = 4800u;
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
    far.no_erase = true;
    end(SNP_OK);
    CHECK(to_idle());
    CHECK(as_before());
    CHECK(far.flash_n != 0u);
    uint8_t b[SNP_NOTE_MAX];
    memcpy(b, far.flash, sizeof(b));
    snp_init(&pr, &k_io, b, far.flash_n);
    CHECK(!snp_owed(&pr));
    CHECK(!pr.bad);
    const unsigned jobs = far.jobs, asks = far.asks, keeps = far.keeps;
    const uint32_t from = nio_now;
    far.set_mv = 5000u;                 /* a person's, by chance the run's */
    run_for(20000u);
    CHECK_EQ(far.set_mv, 5000u);
    CHECK_EQ(far.jobs, jobs);
    CHECK_EQ(far.asks, asks);
    CHECK(far.keeps - keeps <= (nio_now - from) / SNP_AGAIN_MS + 1u);
    far.no_erase = false;
    run_for(6000u);
    CHECK_EQ(far.flash_n, 0u);
    /* And with one that is still there the next run goes. */
    CHECK_EQ(begin(3u, SNP_FOR_PORT, 5000u), SNP_OK);
    CHECK(to_ready());
}

int main(void)
{
    RUN(a_lost_link_owes_the_way_back);
    RUN(what_a_person_changed_is_left);
    RUN(a_way_back_that_is_refused_is_said);
    RUN(a_person_leaves_it_as_it_is);
    RUN(an_owed_note_never_raises_the_set_point);
    RUN(the_runs_own_end_puts_back_its_own_step);
    RUN(a_source_that_was_changed_is_left);
    RUN(a_pin_bound_elsewhere_is_left);
    RUN(a_value_that_is_refused_is_left_after_three_tries);
    RUN(a_write_that_never_arrived_is_no_refusal);
    RUN(a_source_not_read_is_waited_for);
    RUN(a_port_that_was_off_ends_off);
    RUN(a_port_left_while_it_goes_back_stays_left);
    RUN(a_note_given_back_is_not_given_back_twice);
    return test_summary("servo_node_prep_back");
}
