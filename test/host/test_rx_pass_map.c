/**
 * @file
 * @brief The pass-through on the screens (rx_pass_map.c): the map kept in the
 *         settings and posted to the control task, the pin to bank channel
 *         lookup, the report and what is drawn of it, and the reason lines.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "out_bind.h"
#include "rx_pass_map.h"
#include "settings.h"
#include "settings_file.h"
#include "ui_screen.h"
#include "ui_text.h"

static void fresh(void)
{
    ui_text_set_language(UI_LANG_EN);
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    rxp_ui_feed(NULL);
    rxp_ui_line(NULL, 0u);
    rxp_map_reset();
}

/* The receiver line's newest frame: 16 good channels of @p us on S.BUS. */
static rx_link_feed_t line_of(uint16_t us)
{
    rx_link_feed_t f;

    memset(&f, 0, sizeof(f));
    f.status = (uint8_t)RX_LINK_S_RUN;
    f.have = true;
    f.frame.n = 16u;
    for (unsigned i = 0u; i < 16u; ++i) {
        f.frame.us[i] = us;
    }
    return f;
}

static rx_pass_feed_t live(void)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    return f;
}

TEST_CASE(an_entry_is_kept_in_its_own_setting_and_posted)
{
    uint16_t back[16];

    fresh();
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK_EQ(rxp_map_get(k), 0u);
    }
    CHECK(rxp_map_set(0u, 1u));
    CHECK(rxp_map_set(15u, (uint16_t)(16u | LINK_RP_MAP_REVERSE)));
    CHECK(rxp_map_set(7u, 0x1FFu & 0x10Fu));
    CHECK_EQ(rxp_map_get(0u), 1u);
    CHECK_EQ(rxp_map_get(15u), 0x110u);
    CHECK_EQ(rxp_map_get(7u), 0x10Fu);
    CHECK_EQ(rxp_map_get(8u), 0u);
    CHECK_EQ(settings_get_int(SET_RXP_MAP15), 0x110);
    CHECK_EQ(settings_get_int(SET_RXP_MAP0), 1);
    rx_pass_map_poll(back);
    CHECK_EQ(back[15], 0x110u);
    CHECK_EQ(back[0], 1u);
    CHECK_EQ(back[3], 0u);
}

TEST_CASE(a_change_asks_for_a_save_so_a_restart_keeps_it)
{
    fresh();
    settings_cancel_save();
    CHECK(!settings_save_asked());
    CHECK(rxp_map_set(3u, 4u));
    CHECK(settings_save_asked());
    settings_cancel_save();
    CHECK(!rxp_map_set(3u, 99u));            /* a refused entry asks for nothing */
    CHECK(!settings_save_asked());
}

TEST_CASE(an_armed_bench_takes_no_change_in_the_model_either)
{
    rx_pass_feed_t f = live();

    fresh();
    CHECK(rxp_map_set(3u, 4u));
    f.armed = true;
    rxp_ui_feed(&f);
    CHECK(!rxp_map_set(3u, 5u));
    CHECK(!rxp_map_set(3u, 0u));
    CHECK_EQ(rxp_map_get(3u), 4u);
    f.armed = false;
    rxp_ui_feed(&f);
    CHECK(rxp_map_set(3u, 5u));
    CHECK_EQ(rxp_map_get(3u), 5u);
}

TEST_CASE(an_entry_the_page_would_refuse_is_refused_here_and_changes_nothing)
{
    fresh();
    CHECK(rxp_map_set(2u, 5u));
    CHECK(!rxp_map_set(2u, 17u));                    /* past receiver channel 16 */
    CHECK(!rxp_map_set(2u, LINK_RP_MAP_REVERSE));    /* reverse of nothing */
    CHECK(!rxp_map_set(2u, 0x200u));                 /* a bit past the entry */
    CHECK(!rxp_map_set(16u, 1u));                    /* past the map */
    CHECK_EQ(rxp_map_get(2u), 5u);
    CHECK_EQ(rxp_map_get(16u), 0u);
    CHECK(rxp_map_set(2u, 0u));
    CHECK_EQ(rxp_map_get(2u), 0u);
}

TEST_CASE(a_kept_value_the_page_would_refuse_reads_as_the_bench)
{
    fresh();
    settings_set(SET_RXP_MAP4, 17.0f);
    CHECK_EQ(rxp_map_get(4u), 0u);
    settings_set(SET_RXP_MAP4, 256.0f);              /* reverse alone */
    CHECK_EQ(rxp_map_get(4u), 0u);
}

/** @brief The bench the settings read as armed. */
static bool s_armed;

static bool armed_now(void)
{
    return s_armed;
}

/** @brief The map the control task would be sent, entry @p k. */
static uint16_t published(unsigned k)
{
    uint16_t m[16];

    rx_pass_map_poll(m);
    return m[k];
}

TEST_CASE(a_file_loaded_by_load_settings_is_published_with_the_settings)
{
    static const char text[] =
        "rcbench settings, format 1\nrxp_map2 = 9\nrxp_map5 = 265\nend\n";
    static sf_load_t l;

    fresh();
    rxp_map_publish();
    CHECK_EQ(published(2u), 0u);
    CHECK_EQ(sf_parse(text, sizeof(text) - 1u, &l, NULL), SF_OK);
    CHECK(sf_apply(&l) > 0);
    CHECK_EQ(rxp_map_get(2u), 9u);
    CHECK_EQ(published(2u), 9u);
    CHECK_EQ(published(5u), 265u);              /* channel 9, reversed */
    CHECK_EQ(published(0u), 0u);
}

TEST_CASE(a_discard_after_a_failed_save_publishes_the_entries_it_puts_back)
{
    fresh();
    settings_set(SET_RXP_MAP3, 7.0f);
    CHECK_EQ(published(3u), 7u);
    (void)settings_discard();
    CHECK_EQ(rxp_map_get(3u), 0u);
    CHECK_EQ(published(3u), 0u);
}

TEST_CASE(an_armed_bench_holds_the_map_against_load_discard_and_the_list)
{
    static const char text[] =
        "rcbench settings, format 1\nrxp_map2 = 9\nend\n";
    static sf_load_t l;

    fresh();
    CHECK(rxp_map_set(2u, 4u));
    CHECK(settings_safe_only(SET_RXP_MAP0));
    CHECK(settings_safe_only(SET_RXP_MAP15));
    CHECK(!settings_safe_only(SETTING_COUNT));
    CHECK(!settings_safe_only((setting_id_t)-1));
    CHECK(!settings_safe_only(SET_SERVO_TARGET));
    s_armed = true;
    CHECK_EQ(sf_parse(text, sizeof(text) - 1u, &l, NULL), SF_OK);
    (void)sf_apply(&l);
    CHECK(l.refused_n > 0);                    /* SF_LINE_HELD, as the others */
    CHECK_EQ(rxp_map_get(2u), 4u);
    CHECK_EQ(published(2u), 4u);
    CHECK(!rxp_map_set(2u, 6u));
    settings_set(SET_RXP_MAP2, 6.0f);
    CHECK_EQ(rxp_map_get(2u), 4u);
    (void)settings_discard();                  /* held: left as it is */
    CHECK_EQ(rxp_map_get(2u), 4u);
    CHECK_EQ(published(2u), 4u);
    s_armed = false;
    CHECK(rxp_map_set(2u, 6u));
    CHECK_EQ(published(2u), 6u);
}

TEST_CASE(a_setting_that_is_no_map_entry_posts_nothing)
{
    fresh();
    rxp_map_settings_changed(SET_SERVO_TARGET);
    rxp_map_settings_changed((setting_id_t)((int)SET_RXP_MAP15 + 1));
    CHECK_EQ(published(15u), 0u);
}

TEST_CASE(publish_posts_the_kept_map_to_the_control_task)
{
    uint16_t back[16];

    fresh();
    settings_set(SET_RXP_MAP3, 9.0f);
    rx_pass_map_set(3u, 0u);
    rxp_map_publish();
    rx_pass_map_poll(back);
    CHECK_EQ(back[3], 9u);
}

TEST_CASE(the_revision_moves_with_each_change_of_the_map)
{
    const uint32_t r0 = rxp_map_revision();

    fresh();
    CHECK(rxp_map_set(1u, 2u));
    CHECK(rxp_map_revision() > r0);
    {
        const uint32_t r1 = rxp_map_revision();
        CHECK(!rxp_map_set(1u, 99u));
        CHECK_EQ(rxp_map_revision(), r1);
    }
}

/* A pass-through LIVE and ARMED from RECEIVER on S.BUS that follows the map
 * the panel holds, with the endpoints 1000us and 2000us. */
static rx_pass_feed_t driving(void)
{
    rx_pass_feed_t f = live();

    f.want_on = true;
    f.armed = true;
    f.armed_own = true;
    f.bus = (uint8_t)RXBUS_SBUS;
    f.pulsing = 0xFFFFu;
    for (unsigned k = 0u; k < 16u; ++k) {
        f.map[k] = rxp_map_get(k);
        f.min_us[k] = 1000u;
        f.max_us[k] = 2000u;
    }
    return f;
}

/* driving() with output 1 on receiver channel 8 as the one mapped. */
static rx_pass_feed_t driving_at_8(void)
{
    fresh();
    CHECK(rxp_map_set(1u, 8u));
    return driving();
}

TEST_CASE(the_rows_list_the_mapped_outputs_with_the_pulse_driven)
{
    rxp_row_t rows[16];
    rx_pass_feed_t f;
    rx_link_feed_t line = line_of(1500u);

    fresh();
    CHECK(rxp_map_set(0u, 3u));
    CHECK(rxp_map_set(2u, (uint16_t)(1u | LINK_RP_MAP_REVERSE)));
    CHECK(rxp_map_set(15u, 16u));
    line.frame.us[2] = 1512u;
    line.frame.us[0] = 1200u;
    line.frame.us[15] = 2300u;
    f = driving();
    f.min_us[15] = 500u;
    f.max_us[15] = 2500u;
    rxp_ui_feed(&f);
    rxp_ui_line(&line, 0u);
    CHECK_EQ(rxp_rows(rows), 3u);
    CHECK_EQ(rows[0].out, 0u);
    CHECK_EQ(rows[0].rx, 3u);
    CHECK(!rows[0].reverse);
    CHECK_EQ(rows[0].us, 1512u);
    CHECK_EQ(rows[1].out, 2u);
    CHECK(rows[1].reverse);
    CHECK_EQ(rows[1].us, 1800u);                /* reversed */
    CHECK_EQ(rows[2].us, 2500u);                /* clamped, then scaled */
    CHECK_EQ(rxp_rows(NULL), 0u);
}

/* The control task stands in an exchange a lost link leaves unanswered, and no
 * newer snapshot comes: the width goes at the bus's silence timeout, also over
 * the wrap of the clock, and comes back with the next snapshot. */
TEST_CASE(a_width_goes_once_its_snapshot_is_as_old_as_the_silence_timeout)
{
    static const uint32_t k_at[] = { 5000u, 0xFFFFFFF0u };

    for (unsigned i = 0u; i < 2u; ++i) {
        rxp_row_t rows[16];
        rx_link_feed_t line = line_of(1500u);
        const rx_pass_feed_t f = driving_at_8();

        line.now_ms = k_at[i];
        rxp_ui_feed(&f);
        rxp_ui_line(&line, k_at[i] + 99u);
        CHECK_EQ(rxp_rows(rows), 1u);
        CHECK_EQ(rows[0].us, 1500u);
        rxp_ui_line(&line, k_at[i] + 100u);
        CHECK_EQ(rxp_rows(rows), 1u);
        CHECK_EQ(rows[0].us, 0u);
        CHECK_STR_EQ(rows[0].word, "--");
        line.now_ms = k_at[i] + 1000u;
        rxp_ui_line(&line, k_at[i] + 1000u);
        CHECK_EQ(rxp_rows(rows), 1u);
        CHECK_EQ(rows[0].us, 1500u);
    }
}

/* Each condition of a driven pulse taken away alone: the row names the
 * state or reads --, and shows no width. */
TEST_CASE(a_row_shows_no_width_when_one_condition_of_a_driven_pulse_is_gone)
{
    static const char *const k_word[] = {
        "--", "OFF", "WAIT", "HOLD", "FAILSAFE", "SILENT", "--", "--",
        "SAFE", "--", "--", "--", "--", "--", "--", "--", "--", "--", "--",
        "--", "--", "--", "--"
    };

    for (unsigned c = 0u; c < sizeof(k_word) / sizeof(k_word[0]); ++c) {
        rxp_row_t rows[16];
        rx_pass_feed_t f;
        rx_link_feed_t line = line_of(1500u);
        const rx_pass_feed_t *pf = &f;
        const rx_link_feed_t *pl = &line;

        fresh();
        CHECK(rxp_map_set(1u, 8u));
        f = driving();
        rxp_ui_feed(pf);
        rxp_ui_line(pl, 0u);
        CHECK_EQ(rxp_rows(rows), 1u);
        CHECK_EQ(rows[0].us, 1500u);
        switch (c) {
        case 0u:  f.known = false; break;
        case 1u:  f.enabled = false; break;
        case 2u:  f.state = (uint8_t)LINK_RXP_WAIT; break;
        case 3u:  f.state = (uint8_t)LINK_RXP_HOLD; break;
        case 4u:  f.state = (uint8_t)LINK_RXP_FAILSAFE; break;
        case 5u:  f.state = (uint8_t)LINK_RXP_SILENT; break;
        case 6u:  f.want_on = false; break;         /* an OFF is owed */
        case 7u:  f.pulsing = 0xFFFDu; break;
        case 8u:  f.armed = f.armed_own = false; break;
        case 9u:  f.armed_own = false; break;
        case 10u: f.map_diff = 0x0002u; break;
        case 11u: f.max_us[1] = 0u; break;
        case 12u: f.bus = (uint8_t)RXBUS_SUMD; break;
        case 13u: line.frame.n = 7u; break;
        case 14u: line.status = (uint8_t)RX_LINK_S_STOPPED; break;
        case 15u: line.have = false; break;
        case 16u: line.silent = true; break;
        case 17u: line.bus = (uint8_t)RXBUS_SUMD; break;
        case 18u: line.frame.failsafe = true; break;
        case 19u: line.frame.frame_lost = true; break;
        case 20u: f.scale_old = true; break;    /* it decodes FUTABA */
        case 21u: pl = NULL; break;
        default:  pf = NULL; break;
        }
        rxp_ui_feed(pf);
        rxp_ui_line(pl, 0u);
        CHECK_EQ(rxp_rows(rows), 1u);
        CHECK_EQ(rows[0].us, 0u);
        CHECK_STR_EQ(rows[0].word, k_word[c]);
    }
    /* A difference of the maps at another output changes nothing here. */
    {
        rxp_row_t rows[16];
        rx_link_feed_t line = line_of(1500u);
        rx_pass_feed_t f;

        fresh();
        CHECK(rxp_map_set(1u, 8u));
        f = driving();
        f.map_diff = 0x0001u;
        rxp_ui_feed(&f);
        rxp_ui_line(&line, 0u);
        CHECK_EQ(rxp_rows(rows), 1u);
        CHECK_EQ(rows[0].us, 1500u);
    }
}

TEST_CASE(the_chip_is_active_in_live_and_hold_only)
{
    rx_pass_feed_t f = live();
    static const struct { uint8_t state; bool on; } k[] = {
        { LINK_RXP_OFF, false }, { LINK_RXP_WAIT, false },
        { LINK_RXP_LIVE, true }, { LINK_RXP_HOLD, true },
        { LINK_RXP_FAILSAFE, false }, { LINK_RXP_SILENT, false },
    };

    fresh();
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        f.state = k[i].state;
        rxp_ui_feed(&f);
        CHECK_EQ(rxp_ui_active(), k[i].on);
    }
    f.state = (uint8_t)LINK_RXP_LIVE;
    f.enabled = false;
    rxp_ui_feed(&f);
    CHECK(!rxp_ui_active());
    rxp_ui_feed(NULL);
    CHECK(!rxp_ui_active());
}

TEST_CASE(the_map_is_editable_while_the_bench_is_not_armed)
{
    rx_pass_feed_t f = live();

    fresh();
    CHECK(rxp_ui_editable());
    f.armed = true;
    rxp_ui_feed(&f);
    CHECK(!rxp_ui_editable());
    CHECK_EQ(rxp_ui_state()->armed, true);
}

TEST_CASE(a_servo_pwm_pin_has_its_bank_channel_and_nothing_else_has)
{
    outbind_t b;
    const uint8_t i0 = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 0);
    const uint8_t i1 = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 1);
    const uint8_t i2 = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 2);
    uint8_t servo = 0u, motor = 0u;

    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, "SERVO PWM") == 0) {
            servo = p;
        } else if (strcmp(outbind_protos()[p].name, "MOTOR PWM") == 0) {
            motor = p;
        }
    }
    CHECK(servo != 0u && motor != 0u);
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, i0));
    CHECK(outbind_toggle(&b, i2));
    outbind_set_proto(&b, motor);
    CHECK(outbind_toggle(&b, i1));
    CHECK_EQ(rxp_cell_channel(&b, i0), 0);
    CHECK_EQ(rxp_cell_channel(&b, i1), -1);          /* a throttle's PWM */
    CHECK_EQ(rxp_cell_channel(&b, i2), 2);           /* after the motor's channel 1 */
    CHECK_EQ(rxp_cell_channel(&b, outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 4)), -1);
    CHECK_EQ(rxp_cell_channel(&b, 200u), -1);
    CHECK_EQ(rxp_cell_channel(NULL, i0), -1);
}

TEST_CASE(a_binding_change_takes_the_entries_of_outputs_it_no_longer_drives_out_of_the_map)
{
    outbind_t b;
    const uint8_t i0 = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 0);
    const uint8_t i2 = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 2);
    uint8_t servo = 0u, motor = 0u;

    fresh();
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, "SERVO PWM") == 0) {
            servo = p;
        } else if (strcmp(outbind_protos()[p].name, "MOTOR PWM") == 0) {
            motor = p;
        }
    }
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, i0));
    CHECK(outbind_toggle(&b, i2));
    outbind_set_proto(&b, motor);
    CHECK(outbind_toggle(&b, outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 1)));
    CHECK(rxp_map_set(0u, 3u));
    CHECK(rxp_map_set(2u, 5u));
    CHECK(rxp_map_set(7u, 9u));                 /* an output nothing drives */
    CHECK_EQ(rxp_map_rekey(&b, true), 1u);
    CHECK_EQ(rxp_map_get(0u), 3u);
    CHECK_EQ(rxp_map_get(2u), 5u);
    CHECK_EQ(rxp_map_get(7u), 0u);              /* taken out, and saved */
    /* The servo pin goes: its entry goes with it. */
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, i0));
    /* The other servo moves up a channel, and its entry with it. */
    CHECK_EQ(rxp_map_rekey(&b, true), 1u);
    CHECK_EQ(rxp_map_get(1u), 5u);
    CHECK_EQ(rxp_map_get(2u), 0u);
    /* No output by number: the binding that named it is gone. */
    CHECK_STR_EQ(ui_router_alert() != NULL ? ui_router_alert() : "",
                 "An output is no servo PWM any more, so its entry left the "
                 "receiver map. Check MAPPING.");
    CHECK_EQ(rxp_map_get(0u), 0u);
    CHECK_EQ(rxp_map_rekey(NULL, true), 0u);
}

TEST_CASE(an_armed_bench_prunes_nothing_and_a_board_unknown_prunes_nothing)
{
    outbind_t b;
    rx_pass_feed_t f = live();

    fresh();
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    CHECK(rxp_map_set(7u, 9u));                 /* an output nothing drives */
    f.armed = true;
    rxp_ui_feed(&f);
    CHECK_EQ(rxp_map_rekey(&b, true), 0u);            /* the map is held */
    CHECK_EQ(rxp_map_get(7u), 9u);
    f.armed = false;
    rxp_ui_feed(&f);                            /* SAFE: it goes now */
    CHECK_EQ(rxp_map_get(7u), 0u);
    CHECK(rxp_map_set(7u, 9u));
    outbind_init(&b);                           /* no board */
    CHECK_EQ(rxp_map_rekey(&b, true), 0u);
    CHECK_EQ(rxp_map_get(7u), 9u);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    CHECK_EQ(rxp_map_rekey(&b, true), 1u);
    CHECK_EQ(rxp_map_get(7u), 0u);
}

/* A COPY S.BUS pin is a PWM pin of the surface role, but it renders no slot
 * without an S.BUS line: a selection that arrives from outside with the copy
 * and no line has no bank channel for it. */
TEST_CASE(a_copy_pin_without_an_s_bus_line_has_no_channel)
{
    outbind_t b;
    const uint8_t copy_pin = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 2);

    outbind_set_sbus(true);
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    b.pins[OUTBIND_PROTO_COPY] |= 1u << copy_pin;
    b.copy_ch[copy_pin] = 2u;
    CHECK_EQ(rxp_cell_channel(&b, copy_pin), -1);       /* no line */
    outbind_set_sbus(false);
}

TEST_CASE(a_name_or_a_reason_into_no_room_writes_nothing)
{
    char buf[4] = "abc";
    rx_pass_feed_t f = live();

    fresh();
    rxp_out_name(3u, buf, 0u);
    CHECK_STR_EQ(buf, "abc");
    CHECK(!rxp_reason_text(&f, buf, 0u));
    CHECK(!rxp_reason_text(&f, NULL, 4u));
    CHECK(!rxp_reason_text(NULL, buf, 4u));
    CHECK_STR_EQ(buf, "abc");
}

TEST_CASE(a_pin_of_dshot_or_ppm_has_no_channel_to_map)
{
    outbind_t b;
    const uint8_t i0 = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 0);

    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (outbind_protos()[p].driver != OUT_DRIVER_PWM) {
            outbind_set_proto(&b, p);
            if (outbind_toggle(&b, i0)) {
                CHECK_EQ(rxp_cell_channel(&b, i0), -1);
                (void)outbind_toggle(&b, i0);
            }
        }
    }
}

TEST_CASE(the_names_the_screens_give_an_output_and_a_state)
{
    char n[8];

    rxp_out_name(0u, n, sizeof(n));
    CHECK_STR_EQ(n, "OUT01");
    rxp_out_name(15u, n, sizeof(n));
    CHECK_STR_EQ(n, "OUT16");
    rxp_out_name(0u, NULL, 0u);
    CHECK_STR_EQ(rxp_state_text(LINK_RXP_WAIT), "WAIT");
    CHECK_STR_EQ(rxp_state_text(LINK_RXP_LIVE), "LIVE");
    CHECK_STR_EQ(rxp_state_text(LINK_RXP_HOLD), "HOLD");
    CHECK_STR_EQ(rxp_state_text(LINK_RXP_FAILSAFE), "FAILSAFE");
    CHECK_STR_EQ(rxp_state_text(LINK_RXP_SILENT), "SILENT");
    CHECK_STR_EQ(rxp_state_text(LINK_RXP_OFF), "OFF");
    CHECK_STR_EQ(rxp_state_text(99u), "OFF");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(rxp_state_text(LINK_RXP_WAIT), "WARTEN");
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_reason_line_follows_the_report)
{
    char buf[64];
    rx_pass_feed_t f;

    fresh();
    memset(&f, 0, sizeof(f));
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "NO IOMCU: CHECK THE CAN CABLE");
    f.up = true;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "IOMCU TOO OLD: UPDATE IT (4.55)");
    f.has_page = true;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "TAP TO SEND THE RECEIVER TO PWM");
    f.want_on = true;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "OPENING THE LINE");
    f.want_on = false;
    {
        static const struct { uint8_t r; const char *t; } k[] = {
            { RXP_R_LINE, "LINE NOT OPEN IN 3s: TAP AGAIN" },
            { RXP_R_ARMED, "BENCH ARMED: SAFE FIRST" },
            { RXP_R_REFUSED, "IOMCU TOOK NO BUS: TAP AGAIN" },
            { RXP_R_MAP, "MAP NOT TAKEN: CHECK MAPPING" },
            { RXP_R_CUT, "CUT BY A STOP: TAP AGAIN" },
            { RXP_R_STOP, "STOPPED: TAP TO START AGAIN" },
            { RXP_R_LINK, "IOMCU LOST: CHECK CAN, TAP" },
            { RXP_R_SCALE, "S.BUS SCALE CHANGED: TAP AGAIN" },
            { RXP_R_NONE, "TAP TO SEND THE RECEIVER TO PWM" },
        };
        for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            f.reason = k[i].r;
            CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
            CHECK_STR_EQ(buf, k[i].t);
        }
    }
    /* An IOmcu before 4.56 with a scale other than FUTABA: said while idle
     * and while it runs, in both languages, in the 31 cells of the footer. */
    f.reason = RXP_R_NONE;
    f.scale_old = true;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "FUTABA ONLY: UPDATE THE IOMCU");
    ui_text_set_language(UI_LANG_DE);
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "NUR FUTABA: AKTUALISIERE IOMCU");
    f.reason = RXP_R_SCALE;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "SKALA GEÄNDERT: NEU TIPPEN");
    ui_text_set_language(UI_LANG_EN);
    f.reason = RXP_R_NONE;
    f.enabled = true;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "FUTABA ONLY: UPDATE THE IOMCU");
    f.scale_old = false;
    CHECK(!rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "");
    f.flags = LINK_RP_F_MISSING;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "CHANNEL MISSING: MAP IT AGAIN");
    f.flags = LINK_RP_F_DROPPED;
    CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "AN OUTPUT LEFT: CHECK MAPPING");
    CHECK(!rxp_reason_text(NULL, buf, sizeof(buf)));
    CHECK(!rxp_reason_text(&f, NULL, 0u));
}

TEST_CASE(servo_is_refused_for_the_first_fed_output_of_the_outputs_target)
{
    rx_pass_feed_t f = live();

    fresh();
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(rxp_servo_refusal() == NULL);
    f.fed = 0x8002u;
    rxp_ui_feed(&f);
    CHECK_STR_EQ(rxp_servo_refusal(),
                 "OUT02 is driven by the receiver pass-through. Switch it off first.");
    ui_text_set_language(UI_LANG_DE);
    CHECK(strstr(rxp_servo_refusal(), "OUT02") != NULL);
    ui_text_set_language(UI_LANG_EN);
    f.enabled = false;
    rxp_ui_feed(&f);
    CHECK(rxp_servo_refusal() == NULL);
    /* The module's belief that outputs may be fed holds SERVO shut while the
     * last read says nothing is: an ENABLE 1 acknowledged and not read back. */
    f.fed_may = 0x0003u;
    rxp_ui_feed(&f);
    CHECK_STR_EQ(rxp_servo_refusal(), TR(RXP_SERVO_UNCONFIRMED));
    f.fed_may = 0u;
    rxp_ui_feed(&f);
    CHECK(rxp_servo_refusal() == NULL);
}

int main(void)
{
    settings_init();
    settings_set_armed(armed_now);
    settings_set_observer(rxp_map_settings_changed);
    RUN(an_entry_is_kept_in_its_own_setting_and_posted);
    RUN(a_change_asks_for_a_save_so_a_restart_keeps_it);
    RUN(an_armed_bench_takes_no_change_in_the_model_either);
    RUN(an_entry_the_page_would_refuse_is_refused_here_and_changes_nothing);
    RUN(a_kept_value_the_page_would_refuse_reads_as_the_bench);
    RUN(a_file_loaded_by_load_settings_is_published_with_the_settings);
    RUN(a_discard_after_a_failed_save_publishes_the_entries_it_puts_back);
    RUN(an_armed_bench_holds_the_map_against_load_discard_and_the_list);
    RUN(a_setting_that_is_no_map_entry_posts_nothing);
    RUN(publish_posts_the_kept_map_to_the_control_task);
    RUN(the_revision_moves_with_each_change_of_the_map);
    RUN(the_rows_list_the_mapped_outputs_with_the_pulse_driven);
    RUN(a_width_goes_once_its_snapshot_is_as_old_as_the_silence_timeout);
    RUN(a_row_shows_no_width_when_one_condition_of_a_driven_pulse_is_gone);
    RUN(the_chip_is_active_in_live_and_hold_only);
    RUN(the_map_is_editable_while_the_bench_is_not_armed);
    RUN(a_servo_pwm_pin_has_its_bank_channel_and_nothing_else_has);
    RUN(a_binding_change_takes_the_entries_of_outputs_it_no_longer_drives_out_of_the_map);
    RUN(a_pin_of_dshot_or_ppm_has_no_channel_to_map);
    RUN(an_armed_bench_prunes_nothing_and_a_board_unknown_prunes_nothing);
    RUN(a_copy_pin_without_an_s_bus_line_has_no_channel);
    RUN(a_name_or_a_reason_into_no_room_writes_nothing);
    RUN(the_names_the_screens_give_an_output_and_a_state);
    RUN(the_reason_line_follows_the_report);
    RUN(servo_is_refused_for_the_first_fed_output_of_the_outputs_target);
    return test_summary("rx_pass_map");
}
