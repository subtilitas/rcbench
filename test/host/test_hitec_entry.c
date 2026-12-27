/**
 * @file
 * @brief The classic Hitec entry in one transaction (4.47): the decoder of both
 *         `+` (hitec_entry_decode(), protocols/hitec/hitec_wire.c) and the
 *         session's entry in one POWER (hitec_session_enter_joint(),
 *         protocols/hitec/hitec_session.c), on the rig of hitec_session_rig.h.
 *
 * Under test:
 *  - the second `+` 125ms after the first and 1ns earlier, 1000ms and 1ns
 *    later, the 258ms of the measured range, a second byte before the first;
 *  - one byte, three bytes, a wrong first or second byte, a bad stop bit on
 *    either, an abort, an overflow, no byte, NULL;
 *  - the entry's two steps: the POWER whose LISTEN takes both `+` in
 *    3,000,000us of waiting, then 0x67;
 *  - every failed decode, a cut, a step that did not run and an abort end
 *    the entry on its one try;
 *  - the refusals of hitec_session_enter_joint(), and an entry after it
 *    that runs with two LISTENs again.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_session_rig.h"

#include "link_pages_hitec.h"

_Static_assert((int)HITEC_DEC_ENTRY == (int)LINK_HITEC_DEC_ENTRY,
               "decoder entry");
_Static_assert(HITEC_SES_C_JOINT_WINDOW_US == 3000000u
                   && HITEC_SES_C_JOINT_WINDOW_US <= HITEC_TIME_MAX_US,
               "the joint window is one the line runs");
_Static_assert(HITEC_C_ENTRY_NEXT_MIN_NS == 125000000u
                   && HITEC_C_ENTRY_NEXT_MAX_NS == 1000000000u,
               "the second `+` 125ms to 1000ms after the first");

static rig_t g;

/* A classic capture of `+` at @p first_ns and @p second_ns after it; a
 * second_ns of 0 leaves the second byte out. */
static hitec_capture_t two(uint32_t first_ns, uint32_t second_ns)
{
    hitec_capture_t c;

    memset(&c, 0, sizeof(c));
    c.family = HITEC_CLASSIC;
    cap_byte(&c, first_ns, HITEC_C_ACK);
    if (second_ns != 0u) {
        cap_byte(&c, first_ns + second_ns, HITEC_C_ACK);
    }
    c.answered = 1;
    return c;
}

static uint8_t dec(const hitec_capture_t *c, hitec_reply_t *out)
{
    return (uint8_t)hitec_entry_decode(c, HITEC_C_ACK, out);
}

/* ---------------------------------------------------------------- decoder */

TEST_CASE(the_second_plus_counts_from_125ms_to_1000ms_after_the_first)
{
    static const struct {
        uint32_t gap_ns;
        uint8_t rx;
        uint16_t ms;
    } k[] = {
        { HITEC_C_ENTRY_NEXT_MIN_NS - 1u, HITEC_RX_ERR_EARLY, 0u },
        { HITEC_C_ENTRY_NEXT_MIN_NS, HITEC_RX_OK, 125u },
        { 250000000u, HITEC_RX_OK, 250u },
        { 258400000u, HITEC_RX_OK, 258u },
        { 267000000u, HITEC_RX_OK, 267u },
        { HITEC_C_ENTRY_NEXT_MAX_NS, HITEC_RX_OK, 1000u },
        { HITEC_C_ENTRY_NEXT_MAX_NS + 1u, HITEC_RX_ERR_LATE, 0u },
    };
    hitec_reply_t rep;

    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        const hitec_capture_t c = two(59000000u, k[i].gap_ns);

        CHECK_EQ(dec(&c, &rep), k[i].rx);
        CHECK_EQ(rep.value, k[i].ms);
        CHECK_EQ(rep.delay_ns, 59000000u);
        CHECK_EQ(rep.n, 2);
    }
}

TEST_CASE(a_second_byte_stamped_before_the_first_is_early)
{
    hitec_capture_t c = two(300000000u, 0u);
    hitec_reply_t rep;

    cap_byte(&c, 100000000u, HITEC_C_ACK);
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_EARLY);
}

TEST_CASE(the_entry_wants_two_plus_bytes_and_nothing_after_them)
{
    hitec_capture_t c;
    hitec_reply_t rep;

    /* A byte too few: the second `+` did not come. */
    c = two(59000000u, 0u);
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_LENGTH);
    CHECK_EQ(rep.value, 0);
    /* A byte too many, after two good ones. */
    c = two(59000000u, 258000000u);
    cap_byte(&c, 59000000u + 258000000u + 600000u, 0x00);
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_LENGTH);
    CHECK_EQ(rep.n, 3);
    /* The first or the second byte not `+`. */
    c = two(59000000u, 258000000u);
    c.byte[0].value = HITEC_C_NAK;
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_ACK);
    c = two(59000000u, 258000000u);
    c.byte[1].value = HITEC_C_NAK;
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_ACK);
    /* A bad stop bit on either. */
    c = two(59000000u, 258000000u);
    c.byte[0].framing = 1;
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_FRAMING);
    c = two(59000000u, 258000000u);
    c.byte[1].framing = 1;
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_FRAMING);
    /* Cut, overflowed, silent. */
    c = two(59000000u, 258000000u);
    c.aborted = 1;
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_ABORTED);
    c = two(59000000u, 258000000u);
    c.overflow = 1;
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_OVERFLOW);
    memset(&c, 0, sizeof(c));
    c.family = HITEC_CLASSIC;
    CHECK_EQ(dec(&c, &rep), HITEC_RX_ERR_SILENT);
    /* NULL. */
    CHECK_EQ(hitec_entry_decode(NULL, HITEC_C_ACK, &rep), HITEC_RX_ERR_ARG);
    CHECK_EQ(hitec_entry_decode(&c, HITEC_C_ACK, NULL), HITEC_RX_ERR_ARG);
}

/* ---------------------------------------------------------------- session */

TEST_CASE(a_joint_entry_is_one_power_for_both_plus_then_0x67)
{
    rig_t *r = &g;
    static const uint8_t script[] = { SC_ENTER_JOINT, SC_END };
    const hitec_ses_step_t *st;

    rig_init(r, HITEC_CLASSIC, HITEC_SES_CLOCK_US, 1000u);
    CHECK_EQ(rig_run(r, script), HITEC_SES_OK);
    CHECK_EQ(r->n, 2);
    st = &r->log[0].st;
    CHECK_EQ(st->kind, HITEC_SES_STEP_POWER);
    CHECK_EQ(st->off_ms, 500);
    CHECK_EQ(st->xfer.kind, HITEC_XFER_LISTEN);
    CHECK_EQ(st->xfer.family, HITEC_CLASSIC);
    CHECK_EQ(st->xfer.window_us, 3000000u);
    CHECK_EQ(st->xfer.max_rx, 2);
    CHECK_EQ(st->xfer.answer, 1);
    CHECK_EQ(st->xfer.answer_byte, HITEC_C_ACK);
    CHECK_EQ(st->more, 0);
    CHECK_EQ(st->decoder, HITEC_DEC_ENTRY);
    CHECK_EQ(st->dec_arg, HITEC_C_ACK);
    /* 67 00 00 99, the classic gap after the POWER's result. */
    st = &r->log[1].st;
    CHECK_EQ(st->kind, HITEC_SES_STEP_XFER);
    CHECK_EQ(st->xfer.tx[0], HITEC_C_FIRST);
    CHECK_EQ(st->decoder, HITEC_DEC_C);
    CHECK(r->log[1].at - (r->log[0].at + r->cost) > 2000u);
    CHECK_EQ(r->s.in_mode, 1);
    CHECK_EQ(r->s.image.version, 0x16);
    CHECK_EQ(r->s.off_ms, 500);
}

TEST_CASE(a_joint_entry_takes_the_second_plus_at_the_limits_only)
{
    rig_t *r = &g;
    static const uint8_t script[] = { SC_ENTER_JOINT, SC_END };
    static const struct {
        uint32_t next_ns;
        uint8_t res;
        uint8_t rx;
    } k[] = {
        { HITEC_C_ENTRY_NEXT_MIN_NS - 1u, HITEC_SES_ERR_ENTRY,
          HITEC_RX_ERR_EARLY },
        { HITEC_C_ENTRY_NEXT_MIN_NS, HITEC_SES_OK, HITEC_RX_OK },
        { HITEC_C_ENTRY_NEXT_MAX_NS, HITEC_SES_OK, HITEC_RX_OK },
        { HITEC_C_ENTRY_NEXT_MAX_NS + 1u, HITEC_SES_ERR_ENTRY,
          HITEC_RX_ERR_LATE },
    };

    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        rig_init(r, HITEC_CLASSIC, HITEC_SES_CLOCK_MS, 0xFFFFFFF0u);
        r->next_ns = k[i].next_ns;
        CHECK_EQ(rig_run(r, script), k[i].res);
        CHECK_EQ(r->s.last_rx, k[i].rx);
        /* One try: the servo sends its `+` once per power-up. */
        CHECK_EQ(r->n, k[i].res == HITEC_SES_OK ? 2u : 1u);
        CHECK_EQ(r->s.in_mode, k[i].res == HITEC_SES_OK ? 1u : 0u);
    }
}

TEST_CASE(a_joint_entry_ends_on_its_one_try)
{
    rig_t *r = &g;
    static const uint8_t script[] = { SC_ENTER_JOINT, SC_END };
    static const struct {
        uint8_t run, rx, res;
    } k[] = {
        { HITEC_SES_RAN, HITEC_RX_ERR_SILENT, HITEC_SES_ERR_NO_SERVO },
        { HITEC_SES_RAN, HITEC_RX_ERR_LENGTH, HITEC_SES_ERR_ENTRY },
        { HITEC_SES_RAN, HITEC_RX_ERR_ACK, HITEC_SES_ERR_ENTRY },
        { HITEC_SES_RAN, HITEC_RX_ERR_ARG, HITEC_SES_ERR_STEP },
        { HITEC_SES_RAN, HITEC_RX_ERR_ABORTED, HITEC_SES_ERR_CUT },
        { HITEC_SES_CUT, HITEC_RX_OK, HITEC_SES_ERR_CUT },
        { HITEC_SES_FAILED, HITEC_RX_OK, HITEC_SES_ERR_LINK },
    };

    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        rig_init(r, HITEC_CLASSIC, HITEC_SES_CLOCK_US, 1000u);
        rig_force(r, 0u, k[i].run, k[i].rx);
        CHECK_EQ(rig_run(r, script), k[i].res);
        CHECK_EQ(r->n, 1u);
        CHECK_EQ(r->s.in_mode, 0);
    }
}

TEST_CASE(an_abort_during_the_joint_power_ends_the_entry)
{
    hitec_session_t s;
    hitec_ses_step_t st;

    CHECK(hitec_session_init(&s, HITEC_CLASSIC, HITEC_SES_CLOCK_MS));
    CHECK_EQ(hitec_session_enter_joint(&s, 500), HITEC_SES_BUSY);
    CHECK_EQ(hitec_session_next(&s, 0, &st), HITEC_SES_STEP_POWER);
    CHECK(hitec_session_abort(&s));
    CHECK_EQ(give_ok(&s, 9u, 258u), HITEC_SES_ERR_ABORTED);
    CHECK_EQ(s.in_mode, 0);
}

TEST_CASE(the_joint_entry_is_refused_where_it_does_not_fit)
{
    hitec_session_t s;
    hitec_ses_step_t st;

    CHECK_EQ(hitec_session_enter_joint(NULL, 500), HITEC_SES_ERR_ARG);
    CHECK(hitec_session_init(&s, HITEC_D, HITEC_SES_CLOCK_MS));
    CHECK_EQ(hitec_session_enter_joint(&s, 0), HITEC_SES_ERR_ARG);
    CHECK_EQ(hitec_session_result(&s), HITEC_SES_OK);
    CHECK(hitec_session_init(&s, HITEC_CLASSIC, HITEC_SES_CLOCK_MS));
    CHECK_EQ(hitec_session_enter_joint(&s, HITEC_SES_OFF_MS_MAX + 1u),
             HITEC_SES_ERR_ARG);
    CHECK_EQ(s.joint, 0);
    CHECK_EQ(hitec_session_enter_joint(&s, HITEC_SES_OFF_MS_MAX),
             HITEC_SES_BUSY);
    CHECK_EQ(hitec_session_enter_joint(&s, 500), HITEC_SES_ERR_BUSY);
    CHECK_EQ(hitec_session_next(&s, 0, &st), HITEC_SES_STEP_POWER);
    CHECK_EQ(st.off_ms, HITEC_SES_OFF_MS_MAX);
    CHECK_EQ(st.decoder, HITEC_DEC_ENTRY);
    /* An entry after it, in the session of an IOmcu below 4.47: the two
     * LISTENs again. */
    CHECK_EQ(give(&s, 9u, HITEC_SES_RAN, HITEC_RX_ERR_SILENT, 0),
             HITEC_SES_ERR_NO_SERVO);
    CHECK_EQ(hitec_session_enter(&s, true, 500), HITEC_SES_BUSY);
    CHECK_EQ(s.joint, 0);
    CHECK_EQ(hitec_session_next(&s, 0x7FFFFFFFu, &st), HITEC_SES_STEP_POWER);
    CHECK_EQ(st.decoder, HITEC_DEC_LISTEN);
    CHECK_EQ(st.xfer.max_rx, 1);
    CHECK_EQ(st.xfer.window_us, HITEC_SES_C_ENTRY_WINDOW_US);
}

int main(void)
{
    RUN(the_second_plus_counts_from_125ms_to_1000ms_after_the_first);
    RUN(a_second_byte_stamped_before_the_first_is_early);
    RUN(the_entry_wants_two_plus_bytes_and_nothing_after_them);
    RUN(a_joint_entry_is_one_power_for_both_plus_then_0x67);
    RUN(a_joint_entry_takes_the_second_plus_at_the_limits_only);
    RUN(a_joint_entry_ends_on_its_one_try);
    RUN(an_abort_during_the_joint_power_ends_the_entry);
    RUN(the_joint_entry_is_refused_where_it_does_not_fit);
    return test_summary("hitec_entry");
}
