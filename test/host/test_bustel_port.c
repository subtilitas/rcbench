/**
 * @file
 * @brief The BUSTEL_CTL and BUSTEL_DATA pages (shared/outputs/bustel_port.c)
 *        against a simulated S.Port sensor: the commands and their refusals,
 *        the poll every 12ms, the search, what a bad or a missing answer
 *        does, and a stop in every state.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_pages_bustel.h"

#include "bustel_rig.h"

static void open_it(void)
{
    CHECK_EQ(rig_cmd(LINK_BT_OP_OPEN, RIG_PORT, 0u, RIG_ID), 0u);
}

TEST_CASE(an_open_polls_every_12ms_and_reads_both_values)
{
    rig_fresh(1000u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
    CHECK_EQ(ctl(LINK_BTC_PORT), 0xFFu);
    CHECK_EQ(ctl(LINK_BTC_PIN), 0xFFu);
    CHECK_EQ(ctl(LINK_BTC_BUS), 0xFFu);
    CHECK_EQ(ctl(LINK_BTC_ID), LINK_BT_NO_ID);
    CHECK_EQ(ctl(LINK_BTC_ERR_PPM), 0u);
    open_it();
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_RUN);
    CHECK_EQ(ctl(LINK_BTC_OP), LINK_BT_OP_OPEN);
    CHECK_EQ(result(), LINK_BT_RESULT_DONE);
    CHECK_EQ(refusal(), LINK_BT_REF_NONE);
    CHECK_EQ(ctl(LINK_BTC_PORT), RIG_PORT);
    CHECK_EQ(ctl(LINK_BTC_PIN), RIG_PIN);
    CHECK_EQ(ctl(LINK_BTC_ID), RIG_ID);
    CHECK_EQ(ctl(LINK_BTC_ERR_PPM), 2u);
    CHECK(rig.mask_at_take);
    CHECK_EQ(rig.form, BTL_57600_8N1_INV);
    CHECK_EQ(bustel_port_pin_mask(&pg), 1u << RIG_PORT);
    CHECK(bustel_port_hold(&pg));
    CHECK_EQ(data(LINK_BTD_FLAGS), 0u);     /* nothing came: unknown, not 0V */
    CHECK_EQ(data(LINK_BTD_V_AGE), 65535u);

    pass();
    CHECK_EQ(rig.sends, 1u);
    CHECK_EQ(rig.last[0], 0x7Eu);
    CHECK_EQ(rig.last[1], 0x53u);
    run(11u);
    CHECK_EQ(rig.sends, 1u);
    pass();
    CHECK_EQ(rig.sends, 2u);
    run(12u);
    CHECK_EQ(data(LINK_BTD_FLAGS), LINK_BTD_F_VOLT | LINK_BTD_F_CURR);
    CHECK_EQ(data(LINK_BTD_VOLT), 2328u);
    CHECK_EQ(data(LINK_BTD_CURR), 3600u);
    CHECK_EQ(data(LINK_BTD_SEQ), 1u);
    CHECK_EQ(data(LINK_BTD_ID), RIG_ID);
    run(976u);
    CHECK_EQ(data(LINK_BTD_IV_MIN), 24u);
    CHECK_EQ(data(LINK_BTD_IV_MEAN), 24u);
    CHECK_EQ(data(LINK_BTD_IV_MAX), 24u);
    CHECK(data(LINK_BTD_IV_N) >= 39u);
    CHECK_EQ(ctl(LINK_BTC_BAD), 0u);
    CHECK_EQ(ctl(LINK_BTC_SILENT), 0u);
    CHECK_EQ(ctl(LINK_BTC_POLLS), rig.sends);
    CHECK_EQ(ctl(LINK_BTC_ANSWERS), rig.sends);
    CHECK_EQ(ctl(LINK_BTC_T_MS), 1001u);
}

TEST_CASE(a_negative_current_keeps_its_sign)
{
    rig_fresh(1000u);
    rig.val[1].value = (uint32_t)-15;
    open_it();
    run(40u);
    CHECK_EQ((int16_t)data(LINK_BTD_CURR), -150);
}

TEST_CASE(a_silent_sensor_is_unknown_after_300ms_and_never_0)
{
    rig_fresh(1000u);
    open_it();
    run(26u);               /* both values, the current 1ms ago */
    rig.mute = true;
    const unsigned a_age = data(LINK_BTD_A_AGE);

    run(300u - a_age);
    CHECK_EQ(data(LINK_BTD_A_AGE), 300u);
    CHECK((data(LINK_BTD_FLAGS) & LINK_BTD_F_CURR) != 0u);
    CHECK_EQ(data(LINK_BTD_CURR), 3600u);
    pass();
    CHECK_EQ(data(LINK_BTD_FLAGS) & LINK_BTD_F_CURR, 0u);
    CHECK_EQ(data(LINK_BTD_A_AGE), 65535u);
    CHECK_EQ(data(LINK_BTD_CURR), 0u);
    run(12u);
    CHECK_EQ(data(LINK_BTD_FLAGS), 0u);
    CHECK(ctl(LINK_BTC_SILENT) >= 23u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_RUN);     /* and it goes on asking */
    rig.mute = false;
    run(26u);
    CHECK_EQ(data(LINK_BTD_FLAGS), LINK_BTD_F_VOLT | LINK_BTD_F_CURR);
}

TEST_CASE(a_sensor_without_new_values_answers_and_its_values_age)
{
    rig_fresh(1000u);
    open_it();
    run(26u);
    rig.empty = true;
    run(310u);
    CHECK_EQ(ctl(LINK_BTC_SILENT), 0u);
    CHECK_EQ(ctl(LINK_BTC_BAD), 0u);
    CHECK_EQ(data(LINK_BTD_FLAGS), 0u);
}

TEST_CASE(bad_answers_are_counted_and_give_no_value)
{
    for (unsigned k = 0u; k < 6u; ++k) {
        rig_fresh(1000u);
        rig.flip = k == 0u;
        rig.cut = k == 1u;
        rig.framing = k == 2u;
        rig.noise = k == 3u;        /* a character in front */
        rig.raw = k == 4u ? 40u : 0u;
        rig.mute = k == 5u;
        rig.lost = k == 5u;
        open_it();
        run(1u + 12u * 10u);
        CHECK_EQ(rig.sends, 11u);
        CHECK_EQ(ctl(LINK_BTC_BAD), 10u);
        CHECK_EQ(ctl(LINK_BTC_ANSWERS), 0u);
        CHECK_EQ(ctl(LINK_BTC_SILENT), 0u);
        CHECK_EQ(data(LINK_BTD_FLAGS), 0u);
        CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_RUN);
    }
}

TEST_CASE(the_lowest_data_id_of_a_kind_counts_and_others_are_left_out)
{
    rig_fresh(1000u);
    rig.n_val = 4u;
    rig.val[0] = (sport_value_t){ 0x0211u, 500u };
    rig.val[1] = (sport_value_t){ 0x0210u, 2000u };
    rig.val[2] = (sport_value_t){ 0x0300u, 77u };       /* neither kind */
    rig.val[3] = (sport_value_t){ 0x0200u, 70000u };    /* past the range */
    open_it();
    run(12u);
    CHECK_EQ(data(LINK_BTD_VOLT), 500u);    /* the only one so far */
    run(60u);
    CHECK_EQ(data(LINK_BTD_VOLT), 2000u);
    CHECK_EQ(data(LINK_BTD_FLAGS), LINK_BTD_F_VOLT);
    CHECK_EQ(data(LINK_BTD_SEQ), 0u);       /* no pair */
}

TEST_CASE(a_search_asks_28_ids_once_and_then_sends_nothing)
{
    rig_fresh(1000u);
    rig.ids = (1u << 2) | (1u << RIG_ID) | (1u << 27);
    CHECK_EQ(rig_cmd(LINK_BT_OP_SEARCH, RIG_PORT, 0u, 0u), 0u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_SEARCH);
    pass();
    CHECK_EQ(rig.last[1], 0x00u);           /* ID 0 */
    CHECK_EQ(data(LINK_BTD_ID), LINK_BT_NO_ID);
    run(335u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_SEARCH);
    pass();
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_IDLE);
    CHECK_EQ(rig.sends, 28u);
    CHECK_EQ(rig.parks, 1u);
    CHECK_EQ(ctl(LINK_BTC_FOUND_LO), 0x0004u);
    CHECK_EQ(ctl(LINK_BTC_FOUND_HI), 0x0808u);
    CHECK_EQ(ctl(LINK_BTC_ID), LINK_BT_NO_ID);
    CHECK_EQ(data(LINK_BTD_FLAGS), 0u);     /* a search reads no value */
    run(100u);
    CHECK_EQ(rig.sends, 28u);
    /* The port held takes the sensor without giving the pin back. */
    open_it();
    CHECK_EQ(rig.takes, 1u);
    CHECK_EQ(rig.gives, 0u);
    run(30u);
    CHECK_EQ(data(LINK_BTD_VOLT), 2328u);
    CHECK_EQ(ctl(LINK_BTC_FOUND_LO), 0x0004u);      /* the list stays */
    /* And another search starts from nothing. */
    rig.ids = 0u;
    CHECK_EQ(rig_cmd(LINK_BT_OP_SEARCH, RIG_PORT, 0u, 0u), 0u);
    CHECK_EQ(data(LINK_BTD_FLAGS), 0u);
    run(337u);
    CHECK_EQ(ctl(LINK_BTC_FOUND_LO) | ctl(LINK_BTC_FOUND_HI), 0u);
    CHECK_EQ(ctl(LINK_BTC_SILENT), 28u);
}

TEST_CASE(every_refusal_of_an_open)
{
    rig_fresh(1000u);
    CHECK_EQ(rig_cmd(LINK_BT_OP_OPEN, 4u, 0u, RIG_ID), 0u);
    CHECK_EQ(refusal(), LINK_BT_REF_TARGET);
    CHECK_EQ(rig_cmd(LINK_BT_OP_OPEN, RIG_PORT, LINK_BT_BUS_COUNT, RIG_ID), 0u);
    CHECK_EQ(refusal(), LINK_BT_REF_BUS);
    CHECK_EQ(rig_cmd(LINK_BT_OP_OPEN, RIG_PORT, 0u, SPORT_IDS), 0u);
    CHECK_EQ(refusal(), LINK_BT_REF_ID);
    for (unsigned b = 4u; b < 8u; ++b) {
        bustel_port_other(&pg, (uint8_t)(1u << b));
        open_it();
        CHECK_EQ(refusal(), LINK_BT_REF_HELD);
    }
    bustel_port_other(&pg, 1u << RIG_PORT);
    open_it();
    CHECK_EQ(refusal(), LINK_BT_REF_HELD);
    bustel_port_other(&pg, 1u << 3);        /* another port's */
    rig.no_pin = true;
    open_it();
    CHECK_EQ(refusal(), LINK_BT_REF_NO_PIN);
    rig.no_pin = false;
    bustel_port_step(&pg, false, false, now);
    open_it();
    CHECK_EQ(refusal(), LINK_BT_REF_UNSAFE);
    pass();
    CHECK_EQ(rig.takes, 0u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
    CHECK_EQ(ctl(LINK_BTC_OP), LINK_BT_OP_NONE);
    open_it();
    CHECK_EQ(refusal(), LINK_BT_REF_NONE);
    /* Held: another port is refused, and the one held stays. */
    CHECK_EQ(rig_cmd(LINK_BT_OP_OPEN, 2u, 0u, RIG_ID), 0u);
    CHECK_EQ(refusal(), LINK_BT_REF_BUSY);
    CHECK_EQ(ctl(LINK_BTC_PORT), RIG_PORT);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_RUN);
}

TEST_CASE(no_room_gives_the_pin_back_and_says_so)
{
    rig_fresh(1000u);
    rig.no_room = true;
    open_it();
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
    CHECK_EQ(result(), LINK_BT_RESULT_NO_ROOM);
    CHECK_EQ(refusal(), LINK_BT_REF_NONE);
    CHECK_EQ(rig.gives, 1u);
    CHECK_EQ(bustel_port_pin_mask(&pg), 0u);
    CHECK(!bustel_port_hold(&pg));
    run(30u);
    CHECK_EQ(rig.sends, 0u);
    /* A port that does not take it back holds the page. */
    rig.not_back = true;
    open_it();
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_NOT_BACK);
    CHECK_EQ(result(), LINK_BT_RESULT_NOT_BACK);
    open_it();
    CHECK_EQ(refusal(), LINK_BT_REF_BUSY);
    CHECK_EQ(rig_cmd(LINK_BT_OP_CLOSE, 0u, 0u, 0u), 0u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_NOT_BACK);
    rig.not_back = false;
    CHECK_EQ(rig_cmd(LINK_BT_OP_CLOSE, 0u, 0u, 0u), 0u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
    CHECK_EQ(result(), LINK_BT_RESULT_DONE);
}

TEST_CASE(a_close_forgets_the_sensor)
{
    rig_fresh(1000u);
    CHECK_EQ(rig_cmd(LINK_BT_OP_CLOSE, 0u, 0u, 0u), 0u);
    CHECK_EQ(refusal(), LINK_BT_REF_NOT_OPEN);
    open_it();
    run(30u);
    CHECK_EQ(rig_cmd(LINK_BT_OP_CLOSE, 0u, 0u, 0u), 0u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
    CHECK_EQ(ctl(LINK_BTC_PORT), 0xFFu);
    CHECK_EQ(ctl(LINK_BTC_POLLS), 0u);
    CHECK_EQ(data(LINK_BTD_FLAGS), 0u);
    CHECK_EQ(data(LINK_BTD_SEQ), 0u);
    CHECK_EQ(rig.gives, 1u);
}

/* What ends the polling: a lost heartbeat or a silent link, a stop edge or an
 * update, and the command. */
static void stop_by(unsigned how)
{
    if (how == 2u) {
        CHECK_EQ(rig_cmd(LINK_BT_OP_STOP, 0u, 0u, 0u), 0u);
    } else {
        ++now;
        bustel_port_step(&pg, how != 0u, how == 1u, now);
    }
}

TEST_CASE(a_stop_ends_the_polling_in_the_same_pass)
{
    for (unsigned how = 0u; how < 3u; ++how) {
        for (unsigned at = 0u; at < 13u; ++at) {
            rig_fresh(1000u);
            open_it();
            run(24u + at);
            const unsigned sent = rig.sends;

            stop_by(how);
            CHECK_EQ(rig.parks, 1u);
            CHECK_EQ(rig.sends, sent);
            CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_STOPPED);
            CHECK_EQ(result(), LINK_BT_RESULT_CUT);
            CHECK_EQ(data(LINK_BTD_FLAGS), 0u);
            CHECK_EQ(bustel_port_pin_mask(&pg), 1u << RIG_PORT);
            run(100u);      /* the stop is over: nothing starts by itself */
            CHECK_EQ(rig.sends, sent);
            CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_STOPPED);
            CHECK_EQ(rig_cmd(LINK_BT_OP_RESUME, 0u, 0u, 0u), 0u);
            CHECK_EQ(refusal(), LINK_BT_REF_NONE);
            CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_RUN);
            run(30u);
            CHECK_EQ(data(LINK_BTD_VOLT), 2328u);
            CHECK_EQ(ctl(LINK_BTC_POLLS), rig.sends - sent);
        }
    }
}

TEST_CASE(a_stop_in_the_other_states_and_what_resume_refuses)
{
    for (unsigned how = 0u; how < 3u; ++how) {
        rig_fresh(1000u);
        stop_by(how);                       /* free */
        CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
        CHECK_EQ(rig.parks, 0u);
        CHECK_EQ(rig_cmd(LINK_BT_OP_RESUME, 0u, 0u, 0u), 0u);
        CHECK_EQ(refusal(), LINK_BT_REF_NOT_OPEN);
        pass();
        CHECK_EQ(rig_cmd(LINK_BT_OP_SEARCH, RIG_PORT, 0u, 0u), 0u);
        run(50u);
        stop_by(how);                       /* a search */
        CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_STOPPED);
        CHECK_EQ(ctl(LINK_BTC_ID), LINK_BT_NO_ID);
        pass();
        CHECK_EQ(rig_cmd(LINK_BT_OP_RESUME, 0u, 0u, 0u), 0u);
        CHECK_EQ(refusal(), LINK_BT_REF_NOT_OPEN);
        CHECK_EQ(rig_cmd(LINK_BT_OP_SEARCH, RIG_PORT, 0u, 0u), 0u);
        run(337u);
        stop_by(how);                       /* idle: nothing to end */
        CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_IDLE);
    }
    /* A bench that is not safe, and one somebody else has. */
    rig_fresh(1000u);
    open_it();
    stop_by(0u);
    CHECK_EQ(rig_cmd(LINK_BT_OP_RESUME, 0u, 0u, 0u), 0u);
    CHECK_EQ(refusal(), LINK_BT_REF_UNSAFE);
    pass();
    bustel_port_other(&pg, 0x80u);
    CHECK_EQ(rig_cmd(LINK_BT_OP_RESUME, 0u, 0u, 0u), 0u);
    CHECK_EQ(refusal(), LINK_BT_REF_HELD);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_STOPPED);
}

TEST_CASE(the_frame_of_a_command)
{
    uint16_t in[LINK_BTC_W_COUNT] = { LINK_BT_OP_OPEN, 1u, RIG_PORT,
                                      RIG_ID };
    uint16_t out[LINK_BTC_COUNT];

    rig_fresh(1000u);
    CHECK_EQ(bustel_port_write(NULL, 0u, 4u, in, now), LINK_NACK_BAD_RANGE);
    CHECK_EQ(bustel_port_write(&pg, 0u, 4u, NULL, now), LINK_NACK_BAD_RANGE);
    CHECK_EQ(bustel_port_write(&pg, 1u, 4u, in, now), LINK_NACK_BAD_RANGE);
    CHECK_EQ(bustel_port_write(&pg, 0u, 3u, in, now), LINK_NACK_BAD_RANGE);
    in[LINK_BTC_W_SEQ] = 2u;
    CHECK_EQ(bustel_port_write(&pg, 0u, 4u, in, now), LINK_NACK_BAD_VALUE);
    in[LINK_BTC_W_SEQ] = 1u;
    in[LINK_BTC_W_CMD] = LINK_BT_OP_NONE;
    CHECK_EQ(bustel_port_write(&pg, 0u, 4u, in, now), LINK_NACK_BAD_VALUE);
    in[LINK_BTC_W_CMD] = LINK_BT_OP_COUNT;
    CHECK_EQ(bustel_port_write(&pg, 0u, 4u, in, now), LINK_NACK_BAD_VALUE);
    in[LINK_BTC_W_CMD] = LINK_BT_OP_OPEN;
    CHECK_EQ(bustel_port_write(&pg, 0u, 4u, in, now), 0u);
    CHECK_EQ(bustel_port_write(&pg, 0u, 4u, in, now), 0u);  /* sent again */
    CHECK_EQ(rig.takes, 1u);
    CHECK_EQ(ctl(LINK_BTC_SEQ), 1u);

    /* A read past the end writes nothing. */
    out[0] = 0xEEEEu;
    bustel_port_read(&pg, LINK_BTC_COUNT, 1u, out);
    bustel_port_data(&pg, 1u, LINK_BTD_COUNT, out, now);
    bustel_port_read(NULL, 0u, 1u, out);
    bustel_port_data(NULL, 0u, 1u, out, now);
    CHECK_EQ(out[0], 0xEEEEu);
    bustel_port_read(&pg, 0u, 1u, NULL);
    bustel_port_data(&pg, 0u, 1u, NULL, now);
    bustel_port_read(&pg, 0u, LINK_BTC_COUNT, out);
    CHECK_EQ(out[LINK_BTC_STATE], LINK_BT_RUN);
    CHECK_EQ(out[LINK_BTC_PORT], RIG_PORT);
}

TEST_CASE(the_port_held_keeps_its_pin_and_its_function)
{
    rig_fresh(1000u);
    CHECK(!bustel_port_rebind_refused(&pg, RIG_PORT, 13u, 14u, 0u, 0u));
    open_it();
    CHECK(!bustel_port_rebind_refused(&pg, RIG_PORT, 13u, 13u, 2u, 2u));
    CHECK(bustel_port_rebind_refused(&pg, RIG_PORT, 13u, 14u, 2u, 2u));
    CHECK(bustel_port_rebind_refused(&pg, RIG_PORT, 13u, 13u, 2u, 3u));
    CHECK(!bustel_port_rebind_refused(&pg, 2u, 14u, 15u, 2u, 3u));
    CHECK(!bustel_port_rebind_refused(&pg, 200u, 14u, 15u, 2u, 3u));
    CHECK(!bustel_port_rebind_refused(NULL, RIG_PORT, 13u, 14u, 2u, 2u));
}

TEST_CASE(a_page_without_hooks_stays_free)
{
    bustel_port_t none;
    const uint16_t in[LINK_BTC_W_COUNT] = { LINK_BT_OP_OPEN, 1u, 0u, 0u };
    bustel_port_hw_t hw = k_rig_hw;

    CHECK(!bustel_port_init(NULL, &hw));
    CHECK(!bustel_port_init(&none, NULL));
    CHECK_EQ(bustel_port_write(&none, 0u, 4u, in, 0u), LINK_NACK_BAD_VALUE);
    bustel_port_step(&none, true, false, 5u);
    CHECK_EQ(bustel_port_state(&none), LINK_BT_FREE);
    hw.ports = 0u;
    CHECK(!bustel_port_init(&none, &hw));
    hw = k_rig_hw;
    hw.park = NULL;
    CHECK(!bustel_port_init(&none, &hw));
    bustel_port_step(NULL, true, false, 5u);
    bustel_port_other(NULL, 1u);
    CHECK_EQ(bustel_port_state(NULL), LINK_BT_FREE);
    CHECK_EQ(bustel_port_pin_mask(NULL), 0u);
    CHECK(!bustel_port_hold(NULL));
}

TEST_CASE(the_clock_wraps_under_a_running_sensor)
{
    rig_fresh(0xFFFFFF00u);
    open_it();
    run(1000u);
    CHECK(now < 1000u);
    CHECK_EQ(data(LINK_BTD_FLAGS), LINK_BTD_F_VOLT | LINK_BTD_F_CURR);
    CHECK_EQ(data(LINK_BTD_IV_MAX), 24u);
    CHECK_EQ(ctl(LINK_BTC_SILENT), 0u);
}

TEST_CASE(a_late_pass_polls_once_and_not_in_a_burst)
{
    rig_fresh(1000u);
    open_it();
    pass();
    now += 500u;
    bustel_port_step(&pg, true, false, now);
    CHECK_EQ(rig.sends, 2u);
    run(11u);
    CHECK_EQ(rig.sends, 2u);
    pass();
    CHECK_EQ(rig.sends, 3u);
}

int main(void)
{
    RUN(an_open_polls_every_12ms_and_reads_both_values);
    RUN(a_negative_current_keeps_its_sign);
    RUN(a_silent_sensor_is_unknown_after_300ms_and_never_0);
    RUN(a_sensor_without_new_values_answers_and_its_values_age);
    RUN(bad_answers_are_counted_and_give_no_value);
    RUN(the_lowest_data_id_of_a_kind_counts_and_others_are_left_out);
    RUN(a_search_asks_28_ids_once_and_then_sends_nothing);
    RUN(every_refusal_of_an_open);
    RUN(no_room_gives_the_pin_back_and_says_so);
    RUN(a_close_forgets_the_sensor);
    RUN(a_stop_ends_the_polling_in_the_same_pass);
    RUN(a_stop_in_the_other_states_and_what_resume_refuses);
    RUN(the_frame_of_a_command);
    RUN(the_port_held_keeps_its_pin_and_its_function);
    RUN(a_page_without_hooks_stays_free);
    RUN(the_clock_wraps_under_a_running_sensor);
    RUN(a_late_pass_polls_once_and_not_in_a_burst);
    return test_summary("bustel_port");
}
