/**
 * @file
 * @brief The bench logic analyser's configuration check and capture formats
 *         (protocols/la/la_cfg.c, la_board.c, include/la_fmt.h).
 *
 * Under test: every refusal and its line; a pin the bench holds is
 * watched, not refused; the span of 8 pins passes and 9 do not; a span
 * holding the CAN SPI, the sensor bus or a busy bus is refused, also when
 * that pin is not selected; the raw divider at its limits 6 (25MHz) and
 * 65,535 (2,289Hz) and one step past each; the capacity of each layout;
 * the share before the trigger; the nibble and byte packing of raw
 * samples and the ring view of an edge capture; the carrier's table
 * against the connectors of its role table (outbind_rbmod_roles).
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "la_cfg.h"
#include "la_fmt.h"
#include "out_bind.h"

static la_req_t      r;
static la_plan_t     p;
static la_pinstate_t st;
static char          line[96];

/* A default request on the given pins, the pin state cleared. */
static void on(uint8_t n, uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
    la_req_default(&r);
    r.pin_count = n;
    r.pins[0] = a;
    r.pins[1] = b;
    r.pins[2] = c;
    r.pins[3] = d;
    memset(&st, 0, sizeof(st));
}

/* The check on board @p b, the refusal's line in `line`. */
static la_err_t run(const la_board_t *b)
{
    const la_err_t e = la_cfg_check(b, &r, &st, &p);
    (void)la_cfg_text(&p, line, sizeof(line));
    return e;
}

TEST_CASE(the_defaults_are_edge_mode_first_edge_10_percent_10_s)
{
    on(1, 13, 0, 0, 0);
    CHECK_EQ(r.mode, LA_MODE_EDGE);
    CHECK_EQ(r.trig.kind, LA_TRIG_EDGE);
    CHECK_EQ(r.pre_pct, 10u);
    CHECK_EQ(r.pull, LA_PULL_NONE);
    CHECK_EQ(r.timeout_ms, 10000u);
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK_STR_EQ(line, "ok");
    CHECK_EQ(p.span_base, 13u);
    CHECK_EQ(p.span_width, 1u);
    CHECK_EQ(p.mask, 1u);
    CHECK_EQ(p.stamp_hz, 1000000u);
    /* 408KiB of 5-byte events (LA_BUF_MODULE); the PIO waits for the
     * first edge, so the record starts there and nothing comes before it. */
    CHECK_EQ(p.capacity, 83558u);
    CHECK(!p.ring);
    CHECK_EQ(p.pre, 0u);
    la_req_default(NULL);
}

TEST_CASE(a_pin_the_bench_holds_is_watched_not_refused)
{
    /* GP13 PROG port 1 during a KST session, GP7 the PD mini's TX. */
    on(2, 13, 14, 0, 0);
    st.held = (1ull << 13) | (1ull << 7);
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK_EQ(p.watched, 1ull << 13);
    on(2, 6, 7, 0, 0);
    st.held = (1ull << 6) | (1ull << 7);
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK_EQ(p.watched, (1ull << 6) | (1ull << 7));
    /* The heartbeat, an input the bench holds: on the module's header and
     * on the carrier's J3. */
    on(1, 3, 0, 0, 0);
    st.held = 1ull << 3;
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.watched, 1ull << 3);
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK_EQ(p.watched, 1ull << 3);
    /* A held pin with its input off reads 0 and is refused. */
    on(1, 2, 0, 0, 0);
    st.held  = 1ull << 2;
    st.blind = 1ull << 2;
    CHECK_EQ(run(&la_board_rbmod), LA_E_BLIND);
    CHECK_EQ(p.gpio, 2u);
    CHECK_STR_EQ(line, "gpio 2 reads 0, its input is off");
}

TEST_CASE(a_span_of_8_pins_passes_and_one_of_9_is_refused)
{
    on(2, 13, 20, 0, 0);
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.span_base, 13u);
    CHECK_EQ(p.span_width, 8u);
    CHECK_EQ(p.mask, 0x81u);
    on(2, 13, 21, 0, 0);
    CHECK_EQ(run(&la_board_module), LA_E_SPAN);
    CHECK_STR_EQ(line, "span 13-21 is wider than 8 pins");
    /* The order the pins are given in does not matter. */
    on(4, 22, 18, 19, 15);
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.span_base, 15u);
    CHECK_EQ(p.mask, 0x99u);
}

TEST_CASE(a_span_holding_a_flooding_pin_is_refused)
{
    /* J2 on the carrier: GP1 to GP5 hold the heartbeat, which passes. */
    on(4, 1, 2, 4, 5);
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK_EQ(p.span_width, 5u);
    /* GP7 and GP13 span the CAN SPI on GP8 to GP12. */
    on(2, 7, 13, 0, 0);
    CHECK_EQ(run(&la_board_rbmod), LA_E_SPAN_FLOOD);
    CHECK_EQ(p.gpio, 8u);
    CHECK_STR_EQ(line, "span 7-13 holds gpio 8 on the CAN SPI");
    /* GP15 and GP18 span the carrier's sensor bus. */
    on(2, 15, 18, 0, 0);
    CHECK_EQ(run(&la_board_rbmod), LA_E_SPAN_FLOOD);
    CHECK_STR_EQ(line, "span 15-18 holds gpio 16 on the sensor bus");
    /* On the module the sensor bus is where the panel put it. */
    on(2, 15, 18, 0, 0);
    CHECK_EQ(run(&la_board_module), LA_OK);
    st.busy = 1ull << 17;
    CHECK_EQ(run(&la_board_module), LA_E_SPAN_FLOOD);
    CHECK_STR_EQ(line, "span 15-18 holds gpio 17 on a bus in use");
}

TEST_CASE(each_pin_class_has_its_refusal)
{
    on(1, 26, 0, 0, 0);
    CHECK_EQ(run(&la_board_rbmod), LA_E_ADC);
    CHECK_STR_EQ(line, "gpio 26 is an ADC pin");
    on(1, 24, 0, 0, 0);
    CHECK_EQ(run(&la_board_module), LA_E_ABSENT);
    CHECK_STR_EQ(line, "gpio 24 is not on this board");
    on(1, 30, 0, 0, 0);
    CHECK_EQ(run(&la_board_module), LA_E_ABSENT);
    CHECK_EQ(p.gpio, 30u);
    on(1, 20, 0, 0, 0);
    CHECK_EQ(run(&la_board_rbmod), LA_E_NO_CONN);
    CHECK_STR_EQ(line, "gpio 20 has no connector on this board");
    on(1, 9, 0, 0, 0);
    CHECK_EQ(run(&la_board_module), LA_E_CAN);
    CHECK_STR_EQ(line, "gpio 9 is on the CAN SPI");
    on(1, 16, 0, 0, 0);
    CHECK_EQ(run(&la_board_rbmod), LA_E_SENSOR);
    CHECK_STR_EQ(line, "gpio 16 is on the sensor bus");
    on(1, 16, 0, 0, 0);
    st.busy = 1ull << 16;
    CHECK_EQ(run(&la_board_module), LA_E_BUSY);
    CHECK_STR_EQ(line, "gpio 16 is on a bus in use");
    on(1, 0, 0, 0, 0);
    CHECK_EQ(run(&la_board_rsn), LA_E_NO_RING);
    CHECK_STR_EQ(line, "gpio 0 is outside the pass-through capture");
    on(1, 4, 0, 0, 0);
    CHECK_EQ(run(&la_board_rsn), LA_E_SENSOR);
    on(1, 40, 0, 0, 0);
    CHECK_EQ(run(&la_board_rsn), LA_E_ADC);
}

TEST_CASE(the_pin_list_is_1_to_4_distinct_pins)
{
    on(0, 0, 0, 0, 0);
    CHECK_EQ(run(&la_board_module), LA_E_NO_PINS);
    CHECK_STR_EQ(line, "no pin given");
    on(4, 13, 14, 15, 16);
    r.pin_count = 5;
    CHECK_EQ(run(&la_board_module), LA_E_TOO_MANY);
    CHECK_STR_EQ(line, "more than 4 pins");
    on(3, 13, 14, 13, 0);
    CHECK_EQ(run(&la_board_module), LA_E_DUP);
    CHECK_STR_EQ(line, "gpio 13 is given twice");
    on(4, 13, 14, 15, 16);
    CHECK_EQ(run(&la_board_module), LA_OK);
}

TEST_CASE(the_raw_divider_runs_from_6_to_65535)
{
    on(1, 13, 0, 0, 0);
    r.mode = LA_MODE_RAW;
    r.rate_hz = 25000000u;
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.divider, 6u);
    CHECK_EQ(p.rate_hz, 25000000u);
    r.rate_hz = 25000001u;
    CHECK_EQ(run(&la_board_module), LA_E_RATE_HIGH);
    CHECK_STR_EQ(line, "rate is above 25000000Hz");
    /* 2,289Hz rounds to 65,531, 2,288Hz to 65,559. */
    r.rate_hz = 2289u;
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.divider, 65531u);
    CHECK_EQ(p.rate_hz, 2288u); /* 2,288.99Hz, rounded down */
    r.rate_hz = 2288u;
    CHECK_EQ(run(&la_board_module), LA_E_RATE_LOW);
    CHECK_STR_EQ(line, "rate is below 2289Hz");
    r.rate_hz = 0u;
    CHECK_EQ(run(&la_board_module), LA_E_RATE_LOW);
    /* 1MHz is 150 exactly; 7MHz rounds 21.4 to 21, 7.14MHz. */
    r.rate_hz = 1000000u;
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.divider, 150u);
    r.rate_hz = 7000000u;
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.divider, 21u);
    CHECK_EQ(p.rate_hz, 7142857u);
}

TEST_CASE(a_divider_of_exactly_65535_is_taken)
{
    /* A board clock whose lowest rate is exactly 65,535 ticks a sample. */
    la_board_t b = la_board_module;
    b.sys_hz = 65535u * 1000u;
    on(1, 13, 0, 0, 0);
    r.mode = LA_MODE_RAW;
    r.rate_hz = 1000u;
    CHECK_EQ(run(&b), LA_OK);
    CHECK_EQ(p.divider, 65535u);
    r.rate_hz = 999u;
    CHECK_EQ(run(&b), LA_E_RATE_LOW);
    CHECK_EQ(p.limit, 1000u);
}

TEST_CASE(raw_capacity_is_nibbles_up_to_4_pins_and_bytes_above)
{
    on(1, 13, 0, 0, 0);
    r.mode = LA_MODE_RAW;
    r.rate_hz = 1000000u;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK_EQ(p.sample_bits, 4u);
    CHECK_EQ(p.capacity, 835584u);
    on(2, 13, 16, 0, 0);
    r.mode = LA_MODE_RAW;
    r.rate_hz = 1000000u;
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.sample_bits, 4u);
    on(2, 13, 17, 0, 0);
    r.mode = LA_MODE_RAW;
    r.rate_hz = 1000000u;
    CHECK_EQ(run(&la_board_module), LA_OK);
    CHECK_EQ(p.sample_bits, 8u);
    CHECK_EQ(p.capacity, 417792u);
    /* The servo node has no raw program. */
    on(1, 16, 0, 0, 0);
    r.mode = LA_MODE_RAW;
    CHECK_EQ(run(&la_board_rsn), LA_E_RAW_RING);
    CHECK_STR_EQ(line, "raw mode needs a PIO program, this board captures "
                       "edges");
    r.mode = (la_mode_t)7;
    CHECK_EQ(run(&la_board_rsn), LA_E_MODE);
    CHECK_STR_EQ(line, "unknown mode");
}

TEST_CASE(a_cpu_trigger_runs_a_ring_with_its_share_before)
{
    on(1, 13, 0, 0, 0);
    r.trig.kind = LA_TRIG_UART;
    r.trig.gpio = 13;
    r.trig.baud = 19200u;
    r.trig.len = 2;
    r.trig.pattern[0] = 0x55;
    r.trig.pattern[1] = 0xAA;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK(p.ring);
    CHECK_EQ(p.capacity, 8192u);
    CHECK_EQ(p.pre, 819u);
    r.pre_pct = 90;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    CHECK_EQ(p.pre, 7372u);
    r.pre_pct = 91;
    CHECK_EQ(run(&la_board_rbmod), LA_E_PRE);
    CHECK_STR_EQ(line, "pre is above 90%");
    /* A buffer under 40,960 bytes gets the largest ring that fits. */
    la_board_t b = la_board_rbmod;
    b.buf_bytes = 40959u;
    r.pre_pct = 50;
    CHECK_EQ(run(&b), LA_OK);
    CHECK_EQ(p.capacity, 4096u);
    CHECK_EQ(p.pre, 2048u);
    b.buf_bytes = 4u;
    CHECK_EQ(run(&b), LA_E_BUF);
    CHECK_STR_EQ(line, "the buffer holds no capture");
    /* The servo node: 4,096 events of 8 bytes, any trigger a ring;
     * a start at once keeps nothing before it. */
    on(2, 16, 33, 0, 0);
    CHECK_EQ(run(&la_board_rsn), LA_OK);
    CHECK(p.ring);
    CHECK_EQ(p.capacity, 4096u);
    CHECK_EQ(p.span_base, 16u);
    CHECK_EQ(p.span_width, 18u);
    CHECK_EQ(p.mask, 0x20001u);
    CHECK_EQ(p.pre, 409u);
    r.trig.kind = LA_TRIG_NONE;
    CHECK_EQ(run(&la_board_rsn), LA_OK);
    CHECK_EQ(p.pre, 0u);
}

TEST_CASE(each_trigger_refusal_names_the_trigger_pin)
{
    on(2, 13, 14, 0, 0);
    r.trig.kind = LA_TRIG_LEVEL;
    r.trig.gpio = 15;
    CHECK_EQ(run(&la_board_rbmod), LA_E_TRIG_PIN);
    CHECK_STR_EQ(line, "trigger gpio 15 is not a selected pin");
    r.trig.gpio = 14;
    r.trig.level = 2;
    CHECK_EQ(run(&la_board_rbmod), LA_E_TRIG_LEVEL);
    CHECK_STR_EQ(line, "trigger gpio 14 has a level other than 0 and 1");
    r.trig.level = 1;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    r.trig.kind = (la_trig_kind_t)9;
    CHECK_EQ(run(&la_board_rbmod), LA_E_TRIG_KIND);
    CHECK_STR_EQ(line, "unknown trigger");

    r.trig.kind = LA_TRIG_UART;
    r.trig.gpio = 15;
    CHECK_EQ(run(&la_board_rbmod), LA_E_TRIG_PIN);
    r.trig.gpio = 13;
    r.trig.baud = 19200u;
    r.trig.len = 1;
    r.mode = LA_MODE_RAW;
    r.rate_hz = 1000000u;
    CHECK_EQ(run(&la_board_rbmod), LA_E_UART_RAW);
    CHECK_STR_EQ(line, "trigger gpio 13 has a UART trigger, which needs edge "
                       "mode");
    r.mode = LA_MODE_EDGE;
    r.trig.baud = 299u;
    CHECK_EQ(run(&la_board_rbmod), LA_E_BAUD_LOW);
    CHECK_STR_EQ(line, "baud is below 300");
    r.trig.baud = 300u;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    /* 1us stamps: a bit of 4 ticks at least, 250,000 baud. */
    r.trig.baud = 250000u;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    r.trig.baud = 250001u;
    CHECK_EQ(run(&la_board_rbmod), LA_E_BAUD_HIGH);
    CHECK_STR_EQ(line, "baud is above 250000");
    r.trig.baud = 19200u;
    r.trig.len = 0;
    CHECK_EQ(run(&la_board_rbmod), LA_E_PATTERN);
    CHECK_STR_EQ(line, "the pattern holds 1 to 8 bytes");
    r.trig.len = 9;
    CHECK_EQ(run(&la_board_rbmod), LA_E_PATTERN);
    r.trig.len = 8;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
}

TEST_CASE(the_pull_and_the_timeout_have_their_ranges)
{
    on(1, 13, 0, 0, 0);
    r.pull = LA_PULL_DOWN;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    r.pull = LA_PULL_UP;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    r.pull = (la_pull_t)3;
    CHECK_EQ(run(&la_board_rbmod), LA_E_PULL);
    CHECK_STR_EQ(line, "unknown pull");
    r.pull = LA_PULL_NONE;
    r.timeout_ms = 0u;
    CHECK_EQ(run(&la_board_rbmod), LA_E_TIMEOUT);
    CHECK_STR_EQ(line, "timeout is outside 1 to 600000ms");
    r.timeout_ms = 600001u;
    CHECK_EQ(run(&la_board_rbmod), LA_E_TIMEOUT);
    r.timeout_ms = 600000u;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
    r.timeout_ms = 1u;
    CHECK_EQ(run(&la_board_rbmod), LA_OK);
}

TEST_CASE(a_missing_argument_is_refused)
{
    on(1, 13, 0, 0, 0);
    CHECK_EQ(la_cfg_check(&la_board_rbmod, &r, NULL, &p), LA_OK);
    CHECK_EQ(la_cfg_check(NULL, &r, NULL, &p), LA_E_ARG);
    (void)la_cfg_text(&p, line, sizeof(line));
    CHECK_STR_EQ(line, "no request");
    CHECK_EQ(la_cfg_check(&la_board_rbmod, NULL, NULL, &p), LA_E_ARG);
    CHECK_EQ(la_cfg_check(&la_board_rbmod, &r, NULL, NULL), LA_E_ARG);
    CHECK_EQ(la_cfg_text(NULL, line, sizeof(line)), 0);
    CHECK_EQ(la_cfg_text(&p, NULL, 8u), 0);
    /* A short buffer is cut and terminated. */
    CHECK_EQ(la_cfg_text(&p, line, 4u), 10);
    CHECK_STR_EQ(line, "no ");
}

TEST_CASE(raw_samples_pack_as_nibbles_and_bytes)
{
    uint8_t buf[4];
    memset(buf, 0xEE, sizeof(buf));
    la_raw_put(buf, 4u, 0u, 0x1u);
    la_raw_put(buf, 4u, 1u, 0x2u);
    la_raw_put(buf, 4u, 2u, 0xFu);
    la_raw_put(buf, 4u, 3u, 0x13u); /* the high nibble is dropped */
    CHECK_EQ(buf[0], 0x21u);
    CHECK_EQ(buf[1], 0x3Fu);
    CHECK_EQ(buf[2], 0xEEu);
    CHECK_EQ(la_raw_get(buf, 4u, 0u), 0x1u);
    CHECK_EQ(la_raw_get(buf, 4u, 1u), 0x2u);
    CHECK_EQ(la_raw_get(buf, 4u, 2u), 0xFu);
    CHECK_EQ(la_raw_get(buf, 4u, 3u), 0x3u);
    la_raw_put(buf, 8u, 2u, 0xA5u);
    CHECK_EQ(la_raw_get(buf, 8u, 2u), 0xA5u);
    CHECK_EQ(la_raw_bits(0u), 0u);
    CHECK_EQ(la_raw_bits(4u), 4u);
    CHECK_EQ(la_raw_bits(5u), 8u);
    CHECK_EQ(la_raw_bits(9u), 0u);
    CHECK_EQ(la_raw_capacity(100u, 9u), 0u);
    CHECK_EQ(la_raw_capacity(0x80000000u, 1u), 0xFFFFFFFFu);
}

TEST_CASE(the_edge_layout_puts_stamps_first_and_reads_a_ring)
{
    static uint32_t words[10]; /* 40 bytes: 8 events of 5 bytes */
    const uint32_t cap = la_edge_capacity(sizeof(words), LA_EVENT_BYTES);
    CHECK_EQ(cap, 8u);
    CHECK_EQ(la_edge_capacity(64u, LA_EVENT_BYTES_WIDE), 8u);
    CHECK_EQ(la_edge_capacity(64u, 0u), 0u);
    uint32_t *stamps = la_edge_stamps(words);
    uint8_t  *states = la_edge_states(words, cap);
    CHECK((void *)states == (void *)&words[8]);
    for (uint32_t i = 0u; i < cap; i++) {
        stamps[i] = 100u + i;
        states[i] = (uint8_t)i;
    }
    /* A ring whose oldest event is in slot 6: event 2 is in slot 0. */
    la_edges_t e = { stamps, states, NULL, cap, 6u, 8u };
    uint32_t s = 0u;
    uint32_t t = 0u;
    CHECK(la_edges_at(&e, 0u, &s, &t));
    CHECK_EQ(s, 6u);
    CHECK_EQ(t, 106u);
    CHECK(la_edges_at(&e, 2u, &s, &t));
    CHECK_EQ(s, 0u);
    CHECK_EQ(t, 100u);
    CHECK(!la_edges_at(&e, 8u, &s, &t));
    CHECK(!la_edges_at(NULL, 0u, &s, &t));
    /* The wide layout's 32-bit states. */
    const uint32_t wide[2] = { 0x20001u, 0u };
    const la_edges_t w = { stamps, NULL, wide, 2u, 0u, 2u };
    CHECK(la_edges_at(&w, 0u, &s, &t));
    CHECK_EQ(s, 0x20001u);
    const la_edges_t none = { stamps, NULL, NULL, 2u, 0u, 2u };
    CHECK(!la_edges_at(&none, 0u, &s, &t));
}

/* The GPIOs on a connector of the carrier, from its role table. */
static uint64_t rbmod_connected(const outbind_roles_t *ro)
{
    uint64_t m = 0u;
    for (uint8_t c = 0u; c < ro->conn_count; c++) {
        for (uint8_t k = 0u; k < ro->conns[c].count; k++) {
            m |= 1ull << ro->conns[c].gpio[k];
        }
    }
    for (uint8_t c = 0u; c < ro->other_count; c++) {
        if (ro->others[c].name[0] == '\0') {
            continue;
        }
        for (uint8_t k = 0u; k < 2u; k++) {
            if (ro->others[c].gpio[k] != OUTBIND_NO_GPIO) {
                m |= 1ull << ro->others[c].gpio[k];
            }
        }
    }
    return m;
}

TEST_CASE(the_carrier_table_follows_its_connectors)
{
    /* A pin on a connector is selectable, the sensor bus excepted; a pin
     * on none is not. */
    const outbind_roles_t *ro = outbind_roles(OUTBIND_BOARD_RBMOD);
    CHECK(ro != NULL);
    if (ro == NULL) {
        return;
    }
    const uint64_t conn = rbmod_connected(ro);
    CHECK((conn >> 3) & 1u);
    for (uint8_t g = 0u; g < la_board_rbmod.gpio_count; g++) {
        const uint8_t c = la_board_rbmod.cls[g];
        if (g == ro->sda || g == ro->scl) {
            CHECK_EQ(c, LA_PIN_SENSOR);
        } else if ((conn >> g) & 1u) {
            if (c != LA_PIN_FREE) {
                T_FAIL("gpio %u is on a connector, class %u", g, c);
            }
        } else if (c == LA_PIN_FREE) {
            T_FAIL("gpio %u is on no connector and selectable", g);
        }
    }
}

int main(void)
{
    RUN(the_defaults_are_edge_mode_first_edge_10_percent_10_s);
    RUN(a_pin_the_bench_holds_is_watched_not_refused);
    RUN(a_span_of_8_pins_passes_and_one_of_9_is_refused);
    RUN(a_span_holding_a_flooding_pin_is_refused);
    RUN(each_pin_class_has_its_refusal);
    RUN(the_pin_list_is_1_to_4_distinct_pins);
    RUN(the_raw_divider_runs_from_6_to_65535);
    RUN(a_divider_of_exactly_65535_is_taken);
    RUN(raw_capacity_is_nibbles_up_to_4_pins_and_bytes_above);
    RUN(a_cpu_trigger_runs_a_ring_with_its_share_before);
    RUN(each_trigger_refusal_names_the_trigger_pin);
    RUN(the_pull_and_the_timeout_have_their_ranges);
    RUN(a_missing_argument_is_refused);
    RUN(raw_samples_pack_as_nibbles_and_bytes);
    RUN(the_edge_layout_puts_stamps_first_and_reads_a_ring);
    RUN(the_carrier_table_follows_its_connectors);
    return test_summary("la_cfg");
}
