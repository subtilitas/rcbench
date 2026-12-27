/**
 * @file
 * @brief CRSF (Crossfire, ExpressLRS) on the PWM outputs, link 4.60
 *         (shared/outputs/rx_pass.c on protocols/crsf): frames built by the
 *         encoder go byte by byte through the line's decoder to the pulse of
 *         the bank.
 *
 * Under test: every count to its pulse; 3 channels frames before the first
 * pulse, link reports not among them; a wrong byte at every place of a frame;
 * silence after every byte of a frame, to the ms and over the clock's wrap;
 * frames the decoder held back over a silence; 4Hz to 1000Hz; a line that
 * changes between CRSF and the other buses; STOP; the bench SAFE.
 *
 * SPDX-License-Identifier: MIT
 */
#include "crsf.h"
#include "link_pages_rx.h"

#include "rx_pass_rig.h"

/* One byte at 420000 baud, us. */
#define CHAR_US 24u
/* The bus's silence, ms. */
#define SILENT 250u

/* The pulse on output @p k, us; 0 for none. */
static unsigned pulse(unsigned k)
{
    return outputs_channel_driving(&g_o, (uint8_t)k)
               ? outputs_pulse_us(&g_o, (uint8_t)k) : 0u;
}

/* Passes of the main loop, 1ms apart: rx_port_step() found no byte waiting,
 * then the pass-through and the bank. */
static void pass_ms(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        ++g_ms;
        g_us += 1000u;
        (void)rx_frames_tap(&g_p.mem, NULL, g_ms, 0u);
        rx_pass_step(&g_p, g_line, g_ms);
        outputs_step(&g_o, g_ms);
    }
}

/* A channels frame, every channel at count @p t: 26 bytes. */
static size_t rc_ticks(uint16_t t, uint8_t *out)
{
    uint16_t all[CRSF_CHANNELS];
    uint8_t p[CRSF_RC_PAYLOAD];

    for (unsigned i = 0u; i < CRSF_CHANNELS; ++i) {
        all[i] = t;
    }
    crsf_pack_channels(all, p);
    return crsf_encode(CRSF_TYPE_RC, p, sizeof(p), out, CRSF_FRAME_MAX);
}

static size_t rc_us(uint16_t us, uint8_t *out)
{
    return rc_ticks(crsf_from_us(us), out);
}

static size_t report(uint8_t *out)
{
    static const uint8_t k_p[CRSF_LINK_PAYLOAD] = { 60u, 70u, 98u, 9u };

    return crsf_encode(CRSF_TYPE_LINK_STATS, k_p, sizeof(k_p), out,
                       CRSF_FRAME_MAX);
}

/* A frame of @p us in this pass. */
static void say(uint16_t us)
{
    uint8_t b[CRSF_FRAME_MAX] = { 0u };

    tap_bytes(b, rc_us(us, b), CHAR_US);
}

/* CRSF, outputs 1 to 4 on channels 1 to 4, ENABLE 1, the bank ARMED. */
static void running_at(uint32_t ms)
{
    fresh_at(ms);
    g_bus = (uint8_t)RXBUS_CRSF;
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    arm();
}

static void live_at(uint32_t ms, uint16_t us)
{
    running_at(ms);
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        pass_ms(4u);
        say(us);
    }
    pass_ms(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    CHECK_EQ(pulse(0u), us);
}

TEST_CASE(every_count_is_its_pulse_and_the_ends_clamp)
{
    static const struct { uint16_t t; uint16_t us; } k[] = {
        { 0u, 1000u }, { 172u, 1000u }, { 191u, 1000u }, { 192u, 1000u },
        { 193u, 1001u }, { 992u, 1500u }, { 1791u, 1999u }, { 1792u, 2000u },
        { 1811u, 2000u }, { 2047u, 2000u },
    };
    uint8_t b[CRSF_FRAME_MAX] = { 0u };

    live_at(100000u, 1500u);
    CHECK_EQ(reg(LINK_RP_BUS), (uint16_t)RXBUS_CRSF);
    CHECK_EQ(reg(LINK_RP_NCH), 16u);
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        tap_bytes(b, rc_ticks(k[i].t, b), CHAR_US);
        pass_ms(1u);
        CHECK_EQ(pulse(0u), k[i].us);
        CHECK_EQ(pulse(3u), k[i].us);
    }
    for (unsigned t = 0u; t < 2048u; ++t) {
        /* 1500us + (t - 992) x 5/8us, to the nearest us. */
        const long eighths = 12000L + ((long)t - 992L) * 5L;
        const long us = (eighths + 4L) / 8L;
        const long want = us < 1000L ? 1000L : us > 2000L ? 2000L : us;

        tap_bytes(b, rc_ticks((uint16_t)t, b), CHAR_US);
        pass_ms(1u);
        CHECK_EQ(pulse(1u), (unsigned)want);
    }
    CHECK_EQ(reg(LINK_RP_BAD), 0u);
}

TEST_CASE(channel_16_reversed_and_the_outputs_own_endpoints)
{
    uint16_t t[CRSF_CHANNELS];
    uint8_t p[CRSF_RC_PAYLOAD];
    uint8_t b[CRSF_FRAME_MAX] = { 0u };

    fresh();
    g_bus = (uint8_t)RXBUS_CRSF;
    CHECK_EQ(set_map(0u, 16u), 0u);
    CHECK_EQ(set_map(1u, (uint16_t)(16u | LINK_RP_MAP_REVERSE)), 0u);
    CHECK_EQ(set_map(2u, 1u), 0u);
    CHECK(outputs_set_endpoints(&g_o, 2u, 1200u, 1700u));
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    for (unsigned i = 0u; i < CRSF_CHANNELS; ++i) {
        t[i] = crsf_from_us((uint16_t)(1010u + 50u * i));
    }
    t[0] = CRSF_TICKS_MAX;
    crsf_pack_channels(t, p);
    CHECK_EQ(crsf_encode(CRSF_TYPE_RC, p, sizeof(p), b, sizeof(b)), 26u);
    for (unsigned i = 0u; i < 3u; ++i) {
        tap_bytes(b, 26u, CHAR_US);
        pass_ms(4u);
    }
    CHECK_EQ(pulse(0u), 1760u);
    CHECK_EQ(pulse(1u), 1240u);
    CHECK_EQ(pulse(2u), 1700u);
    CHECK_EQ(pulse(3u), 1500u);        /* not mapped: the bench's, at rest */
}

TEST_CASE(three_channels_frames_come_before_a_pulse_and_a_report_is_none)
{
    uint8_t r[CRSF_FRAME_MAX] = { 0u };
    const size_t n = report(r);

    running_at(100000u);
    for (unsigned i = 0u; i < 10u; ++i) {
        tap_bytes(r, n, CHAR_US);
        pass_ms(4u);
    }
    CHECK_EQ(reg(LINK_RP_FRAMES), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
    for (unsigned i = 0u; i < 3u; ++i) {
        CHECK_EQ(pulse(0u), 0u);
        say(1700u);
        tap_bytes(r, n, CHAR_US);
        pass_ms(4u);
    }
    CHECK_EQ(reg(LINK_RP_FRAMES), 3u);
    CHECK_EQ(pulse(0u), 1700u);
}

/* The receiver goes on with its link reports and stops the channels: that is
 * its failsafe, and it is silence. */
TEST_CASE(link_reports_alone_do_not_hold_the_pulse)
{
    uint8_t r[CRSF_FRAME_MAX] = { 0u };
    const size_t n = report(r);
    uint32_t end;

    live_at(100000u, 1700u);
    end = g_p.last_good_ms;
    while (g_ms - end < SILENT - 1u) {
        if (g_ms % 10u == 0u) {
            tap_bytes(r, n, CHAR_US);
        }
        pass_ms(1u);
        CHECK_EQ(pulse(0u), 1700u);
    }
    pass_ms(1u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
    CHECK_EQ(pulse(0u), 0u);
    CHECK_EQ(outputs_armed_roles(&g_o), OUT_ROLE_BIT(OUT_ROLE_SURFACE));
}

/* One bit wrong at every place of a frame: nothing of the frame reaches the
 * output.  A wrong length can hold the frames after it back; they come out as
 * they were sent. */
TEST_CASE(a_wrong_bit_anywhere_gives_no_value_of_its_frame)
{
    for (unsigned at = 0u; at < 26u; ++at) {
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            uint8_t b[CRSF_FRAME_MAX] = { 0u };
            unsigned p = 0u;

            live_at(100000u, 1300u);
            tap_bytes(b, rc_us(1900u, b), 0u);
            pass_ms(1u);
            CHECK_EQ(pulse(0u), 1900u);
            (void)rc_us(1100u, b);
            b[at] ^= (uint8_t)(1u << bit);
            tap_bytes(b, 26u, CHAR_US);
            pass_ms(1u);
            CHECK_EQ(pulse(0u), 1900u);
            if (at >= 2u) {
                CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
                CHECK_EQ(reg(LINK_RP_BAD), 1u);
            }
            for (unsigned i = 0u; i < 4u; ++i) {
                say(1600u);
                pass_ms(1u);
                p = pulse(0u);
                CHECK(p == 1900u || p == 1600u);
            }
            CHECK_EQ(p, 1600u);
            CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
        }
    }
}

TEST_CASE(a_stream_of_wrong_crcs_ends_as_silence_does)
{
    uint8_t b[CRSF_FRAME_MAX] = { 0u };
    uint32_t end;

    live_at(100000u, 1700u);
    end = g_p.last_good_ms;
    (void)rc_us(1100u, b);
    b[25] ^= 0x01u;
    while (g_ms - end < SILENT - 1u) {
        tap_bytes(b, 26u, CHAR_US);
        pass_ms(1u);
        CHECK_EQ(pulse(0u), 1700u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_HOLD);
    }
    tap_bytes(b, 26u, CHAR_US);
    pass_ms(1u);
    CHECK_EQ(pulse(0u), 0u);
    /* And none of them counts toward the way back. */
    say(1500u);
    say(1500u);
    tap_bytes(b, 26u, CHAR_US);
    say(1500u);
    say(1500u);
    pass_ms(1u);
    CHECK_EQ(pulse(0u), 0u);
    say(1500u);
    pass_ms(1u);
    CHECK_EQ(pulse(0u), 1500u);
}

/* A character with a framing error, and a loss the ring reports. */
TEST_CASE(a_framing_error_and_a_loss_drop_the_frame_they_are_in)
{
    for (unsigned at = 0u; at < 26u; ++at) {
        for (unsigned loss = 0u; loss < 2u; ++loss) {
            uint8_t b[CRSF_FRAME_MAX] = { 0u };

            live_at(100000u, 1300u);
            (void)rc_us(1100u, b);
            for (unsigned i = 0u; i < 26u; ++i) {
                if (i == at && loss != 0u) {
                    rx_pass_tap_lost(&g_p);
                }
                tap_byte(b[i], i == at && loss == 0u ? RXU_EV_FRAMING : 0u);
                g_us += CHAR_US;
            }
            pass_ms(1u);
            /* A loss before the first byte leaves the frame whole. */
            CHECK_EQ(pulse(0u), at == 0u && loss != 0u ? 1100u : 1300u);
            CHECK_EQ(reg(LINK_RP_BAD), 1u);
            say(1600u);
            say(1600u);
            pass_ms(1u);
            CHECK_EQ(pulse(0u), 1600u);
        }
    }
}

/* The line stops after every byte of a frame, at once or 3ms later, with the
 * clock wrapping before, in and after the silence: the last value for 249ms,
 * no pulse at 250ms, and 3 whole frames before the next. */
TEST_CASE(silence_after_every_byte_of_a_frame_ends_the_pulse_at_250ms)
{
    static const uint32_t k_ms[] = {
        100000u, 0u - 10u, 0u - 15u, 0u - 140u, 0u - 263u, 0u - 264u, 0u - 700u
    };

    for (unsigned w = 0u; w < sizeof(k_ms) / sizeof(k_ms[0]); ++w) {
        for (unsigned cut = 0u; cut < 26u; ++cut) {
            uint8_t b[CRSF_FRAME_MAX] = { 0u };
            uint32_t end;

            live_at(k_ms[w], 1700u);
            end = g_p.last_good_ms;
            pass_ms(cut % 4u);
            (void)rc_us(1100u, b);
            tap_bytes(b, cut, CHAR_US);
            while (g_ms - end < SILENT - 1u) {
                pass_ms(1u);
                CHECK_EQ(pulse(0u), 1700u);
            }
            pass_ms(1u);
            CHECK_EQ(pulse(0u), 0u);
            CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_SILENT);
            pass_ms(500u);
            CHECK_EQ(pulse(0u), 0u);
            for (unsigned i = 0u; i < 3u; ++i) {
                CHECK_EQ(pulse(0u), 0u);
                say(1200u);
                pass_ms(4u);
            }
            CHECK_EQ(pulse(0u), 1200u);
        }
    }
}

/* A length byte that lies makes the decoder wait for up to 64 bytes and hold
 * two whole frames meanwhile.  The line goes silent there and comes back:
 * the frames from before the silence are not two of the 3. */
TEST_CASE(frames_held_back_over_a_silence_do_not_count_after_it)
{
    static const uint32_t k_ms[] = { 100000u, 0u - 200u };
    static const unsigned k_gap[] = { SILENT, 10000u };

    for (unsigned w = 0u; w < 2u; ++w) {
        for (unsigned g = 0u; g < 2u; ++g) {
            /* The bytes that follow the two frames before the line stops. */
            for (unsigned more = 0u; more < 10u; ++more) {
                static const uint8_t k_lie[2] = { CRSF_SYNC, CRSF_LEN_MAX };
                static const uint8_t b[CRSF_FRAME_MAX] = { 0u };

                live_at(k_ms[w], 1700u);
                tap_bytes(k_lie, 2u, CHAR_US);
                say(1100u);
                say(1100u);
                tap_bytes(b, more, CHAR_US);
                pass_ms(k_gap[g]);
                CHECK_EQ(pulse(0u), 0u);
                for (unsigned i = 0u; i < 3u; ++i) {
                    CHECK_EQ(pulse(0u), 0u);
                    say(1200u);
                    pass_ms(4u);
                }
                CHECK_EQ(pulse(0u), 1200u);
                /* The two held ones went out on the idle line. */
                CHECK_EQ(reg(LINK_RP_FRAMES), 8u);
            }
        }
    }
}

/* The length byte of a frame has bit 5 flipped (24 to 56), the frame after it
 * is held, 5 bytes more and the line dies.  The held frame goes out when the
 * line is idle, with its own time: noise 230ms later moves nothing and does
 * not lengthen the pulse. */
TEST_CASE(a_held_frame_goes_out_on_the_idle_line_with_its_own_time)
{
    static const uint32_t k_ms[] = { 100000u, 0u - 30u, 0u - 200u };

    for (unsigned w = 0u; w < 3u; ++w) {
        uint8_t b[CRSF_FRAME_MAX] = { 0u };
        uint32_t end;

        live_at(k_ms[w], 1700u);
        (void)rc_us(1300u, b);
        b[1] ^= 0x20u;
        tap_bytes(b, 26u, CHAR_US);
        pass_ms(1u);
        say(1100u);
        end = g_ms;
        tap_bytes(b, 5u, CHAR_US);
        pass_ms(RX_FRAMES_IDLE_MS - 1u);
        CHECK_EQ(pulse(0u), 1700u);
        pass_ms(1u);
        CHECK_EQ(pulse(0u), 1100u);
        CHECK_EQ(reg(LINK_RP_AGE_MS), g_ms - end);
        while (g_ms - end < SILENT - 1u) {
            if (g_ms - end == 230u) {
                tap_byte(0x55u, 0u);
            }
            pass_ms(1u);
            CHECK_EQ(pulse(0u), 1100u);
            CHECK_EQ(reg(LINK_RP_AGE_MS), g_ms - end);
        }
        pass_ms(1u);
        CHECK_EQ(pulse(0u), 0u);
    }
}

/* The same frames let out by the bytes of a trickle, one every 9ms: they count
 * from their own time, and silence is judged by it. */
TEST_CASE(a_frame_a_later_byte_lets_out_is_as_old_as_its_last_byte)
{
    static const uint8_t k_lie[2] = { CRSF_SYNC, CRSF_LEN_MAX };
    uint32_t end;

    live_at(100000u, 1700u);
    tap_bytes(k_lie, 2u, CHAR_US);
    say(1100u);
    say(1200u);
    end = g_ms;
    for (unsigned i = 0u; i < 10u; ++i) {
        pass_ms(RX_FRAMES_IDLE_MS - 1u);
        CHECK_EQ(pulse(0u), 1700u);
        tap_byte(0x55u, 0u);
    }
    CHECK_EQ(reg(LINK_RP_FRAMES), 4u);
    CHECK_EQ(g_p.last_good_ms, end);
    pass_ms(1u);
    CHECK_EQ(pulse(0u), 1100u);
    tap_byte(0x55u, 0u);
    pass_ms(1u);
    CHECK_EQ(pulse(0u), 1200u);
    CHECK_EQ(g_p.last_good_ms, end);
    pass_ms(SILENT - (g_ms - end));
    CHECK_EQ(pulse(0u), 0u);
}

/* The main loop looked at the line 3ms after its last byte and comes back 6ms
 * later, with a new frame waiting: what is held is dropped before the frame's
 * first byte, and the frame drives the output in that pass. */
TEST_CASE(what_is_held_goes_before_the_first_byte_after_an_idle_line)
{
    static const uint8_t k_lie[2] = { CRSF_SYNC, CRSF_LEN_MAX };

    live_at(100000u, 1700u);
    tap_bytes(k_lie, 2u, CHAR_US);
    pass_ms(3u);
    CHECK_EQ(g_p.mem.crsf.dec.len, 2u);
    g_ms += 6u;
    g_us += 6000u;
    say(1200u);
    rx_pass_step(&g_p, g_line, g_ms);
    outputs_step(&g_o, g_ms);
    CHECK_EQ(pulse(0u), 1200u);
    CHECK_EQ(reg(LINK_RP_BAD), 0u);
}

/* A false header and 2 whole frames 100ms after the last one, then a quiet
 * line and one frame: silence is counted from the held frames' own end, and
 * past it one frame does not start the outputs. */
TEST_CASE(one_frame_after_held_ones_and_a_silence_starts_nothing)
{
    static const uint8_t k_lie[2] = { CRSF_SYNC, CRSF_LEN_MAX };

    for (unsigned quiet = SILENT - 10u; quiet <= SILENT + 10u; ++quiet) {
        live_at(100000u, 1700u);
        pass_ms(100u);
        tap_bytes(k_lie, 2u, CHAR_US);
        say(1100u);
        say(1100u);
        pass_ms(quiet);
        CHECK_EQ(pulse(0u), quiet < SILENT ? 1100u : 0u);
        say(1200u);
        pass_ms(1u);
        CHECK_EQ(pulse(0u), quiet < SILENT ? 1200u : 0u);
    }
}

/* The same with a byte of noise every 200ms, less than the silence. */
TEST_CASE(noise_does_not_lengthen_the_pulse_of_held_frames)
{
    static const uint8_t k_lie[2] = { CRSF_SYNC, CRSF_LEN_MAX };

    live_at(100000u, 1700u);
    tap_bytes(k_lie, 2u, CHAR_US);
    say(1100u);
    say(1100u);
    for (unsigned i = 0u; i < 40u; ++i) {
        pass_ms(200u);
        tap_byte(0x55u, 0u);
        CHECK_EQ(pulse(0u), i == 0u ? 1100u : 0u);
    }
    CHECK_EQ(reg(LINK_RP_FRAMES), 5u);
}

/* 1000Hz to 5Hz.  At 4Hz, the slowest rate of the specification, each frame
 * is the bus's silence after the one before: no pulse ever. */
TEST_CASE(frames_of_5hz_to_1000hz_are_followed_and_4hz_gives_no_pulse)
{
    static const unsigned k_ms[] = { 1u, 2u, 4u, 7u, 20u, 40u, 200u, 249u, 250u };

    for (unsigned r = 0u; r < sizeof(k_ms) / sizeof(k_ms[0]); ++r) {
        running_at(100000u);
        for (unsigned i = 0u; i < 100u; ++i) {
            const uint16_t us = (uint16_t)(1000u + (i * 37u) % 1000u);

            say(us);
            pass_ms(1u);
            CHECK_EQ(pulse(0u), i >= 2u && k_ms[r] < SILENT ? us : 0u);
            pass_ms(k_ms[r] - 1u);
        }
        CHECK_EQ(reg(LINK_RP_FRAMES), 100u);
        CHECK_EQ(reg(LINK_RP_BAD), 0u);
    }
}

TEST_CASE(the_bench_safe_gives_no_pulse_and_enable_and_map_wait_for_safe)
{
    fresh();
    g_bus = (uint8_t)RXBUS_CRSF;
    map_1_to_4();
    CHECK_EQ(set_enable(3u), LINK_NACK_BAD_VALUE);      /* no S.BUS scale */
    arm();
    CHECK_EQ(set_enable(1u), LINK_NACK_BUSY);
    outputs_arm_roles(&g_o, 0u, g_ms);
    CHECK_EQ(set_enable(1u), 0u);
    for (unsigned i = 0u; i < 5u; ++i) {
        say(1700u);
        pass_ms(4u);
        CHECK_EQ(pulse(0u), 0u);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
    arm();
    pass_ms(1u);
    CHECK_EQ(pulse(0u), 1700u);
    CHECK_EQ(set_map(0u, 5u), LINK_NACK_BUSY);
    outputs_arm_roles(&g_o, 0u, g_ms);
    pass_ms(1u);
    CHECK_EQ(pulse(0u), 0u);
}

/* The line parks after every byte of a frame: rest in that pass, and nothing
 * the receiver sends moves the output again without ENABLE 1. */
TEST_CASE(a_stop_after_every_byte_ends_it_until_a_new_on)
{
    for (unsigned at = 0u; at < 26u; ++at) {
        uint8_t b[CRSF_FRAME_MAX] = { 0u };

        live_at(100000u, 1700u);
        (void)rc_us(1900u, b);
        tap_bytes(b, at, CHAR_US);
        g_line = false;
        pass_ms(1u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
        CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
        CHECK_EQ(reg(LINK_RP_FLAGS), LINK_RP_F_CUT);
        CHECK_EQ(outputs_command(&g_o, 0u), g_o.channel[0].rest);
        g_line = true;
        for (unsigned i = 0u; i < 10u; ++i) {
            say(1900u);
            pass_ms(4u);
            CHECK_EQ(outputs_command(&g_o, 0u), g_o.channel[0].rest);
        }
        CHECK_EQ(reg(LINK_RP_FRAMES), 3u);
    }
}

/* ON on S.BUS and SUMD, OFF, ON on CRSF and back: the 3 frames start again,
 * and no frame of the bus before feeds anything. */
TEST_CASE(another_bus_before_or_after_starts_from_nothing)
{
    static const uint8_t k_other[] = { (uint8_t)RXBUS_SBUS, (uint8_t)RXBUS_SUMD };

    for (unsigned o = 0u; o < 2u; ++o) {
        uint16_t us[16];

        all_us(us, 1800u);
        fresh();
        map_1_to_4();
        for (unsigned lap = 0u; lap < 4u; ++lap) {
            const bool crsf = lap % 2u != 0u;

            g_bus = crsf ? (uint8_t)RXBUS_CRSF : k_other[o];
            CHECK_EQ(set_enable(1u), 0u);
            arm();
            CHECK_EQ(reg(LINK_RP_BUS), g_bus);
            for (unsigned i = 0u; i < 3u; ++i) {
                CHECK_EQ(pulse(0u), 0u);
                if (crsf) {
                    say(1300u);
                    pass_ms(4u);
                } else if (k_other[o] == (uint8_t)RXBUS_SBUS) {
                    sbus_frame(us, false, false);
                } else {
                    sumd_frame(us, 8u, false);
                }
            }
            CHECK_EQ(pulse(0u), crsf ? 1300u : 1800u);
            CHECK_EQ(set_enable(0u), 0u);
            CHECK_EQ(outputs_command(&g_o, 0u), g_o.channel[0].rest);
            outputs_arm_roles(&g_o, 0u, g_ms);
        }
    }
}

int main(void)
{
    RUN(every_count_is_its_pulse_and_the_ends_clamp);
    RUN(channel_16_reversed_and_the_outputs_own_endpoints);
    RUN(three_channels_frames_come_before_a_pulse_and_a_report_is_none);
    RUN(link_reports_alone_do_not_hold_the_pulse);
    RUN(a_wrong_bit_anywhere_gives_no_value_of_its_frame);
    RUN(a_stream_of_wrong_crcs_ends_as_silence_does);
    RUN(a_framing_error_and_a_loss_drop_the_frame_they_are_in);
    RUN(silence_after_every_byte_of_a_frame_ends_the_pulse_at_250ms);
    RUN(frames_held_back_over_a_silence_do_not_count_after_it);
    RUN(a_held_frame_goes_out_on_the_idle_line_with_its_own_time);
    RUN(a_frame_a_later_byte_lets_out_is_as_old_as_its_last_byte);
    RUN(what_is_held_goes_before_the_first_byte_after_an_idle_line);
    RUN(one_frame_after_held_ones_and_a_silence_starts_nothing);
    RUN(noise_does_not_lengthen_the_pulse_of_held_frames);
    RUN(frames_of_5hz_to_1000hz_are_followed_and_4hz_gives_no_pulse);
    RUN(the_bench_safe_gives_no_pulse_and_enable_and_map_wait_for_safe);
    RUN(a_stop_after_every_byte_ends_it_until_a_new_on);
    RUN(another_bus_before_or_after_starts_from_nothing);
    return test_summary("rx_pass_crsf");
}
