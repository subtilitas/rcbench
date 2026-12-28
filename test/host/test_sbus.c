/**
 * @file
 * @brief S.BUS, fed the byte streams a receiver and a noisy line produce.
 *
 * The protocol has no checksum and its header byte is an ordinary channel
 * value, so the failures under test are all about framing: locking onto the
 * middle of a frame, staying locked, and reporting sixteen plausible channels
 * that are all wrong.  Nothing downstream can detect plausible-and-wrong.
 *
 * The encoder is held to frames whose bytes come from the published layout,
 * not from this module (channel 1 in data byte 1 and the low three bits of
 * data byte 2, and so on), and to the decoder: a frame it packs decodes to
 * the frame it was given.
 *
 * The characters the transmitter sends are held to the line's definition,
 * written here again bit by bit: 100000 baud, a start bit, 8 data bits least
 * significant first, even parity, 2 stop bits, the whole inverted.  The word
 * of every one of the 256 byte values is checked, with the parity of each
 * counted and not derived from the function under test, and the two frame
 * periods and their rates.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "sbus.h"

/* Build a frame from sixteen channel values. */
static void make(uint8_t *out, const uint16_t *ch, uint8_t flags,
                 uint8_t footer)
{
    memset(out, 0, SBUS_FRAME_BYTES);
    out[0] = SBUS_HEADER;
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        const unsigned bit = c * 11u;
        for (unsigned b = 0; b < 11u; ++b) {
            if (ch[c] & (1u << b)) {
                const unsigned at = bit + b;
                out[1u + at / 8u] |= (uint8_t)(1u << (at % 8u));
            }
        }
    }
    out[23] = flags;
    out[24] = footer;
}

/* Feed a whole frame at realistic byte spacing. Returns how many frames came
 * out, and leaves the last in `out`. */
static int feed(sbus_decoder_t *d, const uint8_t *bytes, size_t n,
                uint32_t *now_us, sbus_frame_t *out)
{
    int got = 0;
    for (size_t i = 0; i < n; ++i) {
        if (sbus_decode_byte(d, bytes[i], *now_us, out)) {
            ++got;
        }
        *now_us += 120;              /* 8E2 at 100 kbaud */
    }
    return got;
}

static void gap(uint32_t *now_us) { *now_us += 5000; }   /* between frames */

TEST_CASE(a_frame_decodes_to_the_channels_that_were_packed)
{
    uint16_t ch[SBUS_CHANNELS];
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        ch[c] = (uint16_t)(c * 131u + 7u);      /* all different, all in range */
    }
    uint8_t frame[SBUS_FRAME_BYTES];
    make(frame, ch, 0, 0);

    sbus_decoder_t d;
    sbus_frame_t f;
    sbus_decoder_reset(&d);
    uint32_t now = 10000;
    gap(&now);
    CHECK_EQ(feed(&d, frame, SBUS_FRAME_BYTES, &now, &f), 1);
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        if (f.channel[c] != ch[c]) {
            T_FAIL("channel %u: got %u, packed %u", c, f.channel[c], ch[c]);
        }
    }
    CHECK_EQ(d.frames, 1);
}

/*
 * Every channel at every bit position, one at a time. Sixteen channels of
 * eleven bits packed end to end across byte boundaries is where a transposed
 * shift hides, and a transposed shift produces a channel that looks entirely
 * reasonable and moves the wrong surface.
 */
TEST_CASE(every_bit_of_every_channel_lands_in_its_own_channel)
{
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        for (unsigned b = 0; b < 11u; ++b) {
            uint16_t ch[SBUS_CHANNELS];
            memset(ch, 0, sizeof(ch));
            ch[c] = (uint16_t)(1u << b);

            uint8_t frame[SBUS_FRAME_BYTES];
            make(frame, ch, 0, 0);
            sbus_decoder_t d;
            sbus_frame_t f;
            sbus_decoder_reset(&d);
            uint32_t now = 0;
            gap(&now);
            if (feed(&d, frame, SBUS_FRAME_BYTES, &now, &f) != 1) {
                T_FAIL("channel %u bit %u did not decode", c, b);
                return;
            }
            for (unsigned k = 0; k < SBUS_CHANNELS; ++k) {
                const uint16_t want = (uint16_t)((k == c) ? 1u << b : 0u);
                if (f.channel[k] != want) {
                    T_FAIL("channel %u bit %u leaked into channel %u (%u)",
                           c, b, k, f.channel[k]);
                    return;
                }
            }
        }
    }
}

TEST_CASE(the_extremes_of_the_range_survive)
{
    uint16_t ch[SBUS_CHANNELS];
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        ch[c] = (c & 1u) ? SBUS_RAW_MAX : SBUS_RAW_MIN;
    }
    uint8_t frame[SBUS_FRAME_BYTES];
    make(frame, ch, 0, 0);
    sbus_decoder_t d;
    sbus_frame_t f;
    sbus_decoder_reset(&d);
    uint32_t now = 0;
    gap(&now);
    CHECK_EQ(feed(&d, frame, SBUS_FRAME_BYTES, &now, &f), 1);
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        CHECK_EQ(f.channel[c], ch[c]);
    }
}

/*
 * The flags are the part that matters most. A receiver in failsafe sends
 * sixteen perfectly well-formed channels that mean nothing, and nothing
 * downstream can tell without this bit.
 */
TEST_CASE(the_flags_come_through_and_failsafe_is_not_just_another_channel)
{
    uint16_t ch[SBUS_CHANNELS];
    memset(ch, 0, sizeof(ch));
    uint8_t frame[SBUS_FRAME_BYTES];
    sbus_decoder_t d;
    sbus_frame_t f;
    uint32_t now = 0;

    const struct { uint8_t flags; bool c17, c18, lost, fs; } cases[] = {
        { 0x00, false, false, false, false },
        { SBUS_FLAG_CH17, true, false, false, false },
        { SBUS_FLAG_CH18, false, true, false, false },
        { SBUS_FLAG_FRAME_LOST, false, false, true, false },
        { SBUS_FLAG_FAILSAFE, false, false, false, true },
        { 0x0F, true, true, true, true },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        make(frame, ch, cases[i].flags, 0);
        sbus_decoder_reset(&d);
        gap(&now);
        if (feed(&d, frame, SBUS_FRAME_BYTES, &now, &f) != 1) {
            T_FAIL("flags 0x%02X did not decode", cases[i].flags);
            continue;
        }
        CHECK_EQ(f.ch17, cases[i].c17);
        CHECK_EQ(f.ch18, cases[i].c18);
        CHECK_EQ(f.frame_lost, cases[i].lost);
        CHECK_EQ(f.failsafe, cases[i].fs);
    }
}

/*
 * 0x0F is an ordinary channel value, so a decoder that frames on the header
 * alone starts mid-frame, and once it has, the next 0x0F it sees is in the
 * same wrong place: it stays wrong while reporting sixteen plausible numbers.
 *
 * The inter-frame gap is what resets it, and this test starts the stream
 * mid-frame to prove the gap and not the header is doing the work.
 */
TEST_CASE(a_stream_joined_mid_frame_resynchronises_on_the_gap)
{
    uint16_t ch[SBUS_CHANNELS];
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        ch[c] = (uint16_t)(1000 + c);
    }
    /* Channel 0 = 0x0F, so the payload contains a false header. */
    ch[0] = SBUS_HEADER;

    uint8_t frame[SBUS_FRAME_BYTES];
    make(frame, ch, 0, 0);
    CHECK_EQ(frame[1], SBUS_HEADER);      /* the trap is present */

    sbus_decoder_t d;
    sbus_frame_t f;
    sbus_decoder_reset(&d);
    uint32_t now = 0;
    gap(&now);

    /*
     * Ten bytes of a frame and then the transmitter stops: a receiver
     * powered off mid-frame, or a cable pulled.  Those ten sit in the buffer
     * looking like the start of a frame.
     */
    feed(&d, frame, 10, &now, &f);

    /* Then silence, and a whole good frame. */
    gap(&now);
    const int got = feed(&d, frame, SBUS_FRAME_BYTES, &now, &f);

    /*
     * Exactly one frame, and it is the right one.  Without the gap resetting
     * the buffer, the ten stale bytes plus the first fifteen of this frame
     * make a twenty-five byte "frame" of nonsense, and the real frame's last
     * ten bytes start the next one, misaligned from then on.
     */
    CHECK_EQ(got, 1);
    CHECK_EQ(d.frames, 1);
    CHECK_EQ(d.drops, 1);                 /* the ten bytes went at once */
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        CHECK_EQ(f.channel[c], ch[c]);
    }

    /* The same stream with the gaps removed does not produce this frame. */
    sbus_decoder_reset(&d);
    uint32_t t = 0;
    feed(&d, frame, 10, &t, &f);
    const int without_gap = feed(&d, frame, SBUS_FRAME_BYTES, &t, &f);
    if (without_gap == 1 && f.channel[1] == ch[1]) {
        T_FAIL("the stream is not actually misaligning; the test proves "
               "nothing about the gap");
    }
}

/*
 * And the reverse: without a gap, a false header inside the payload must not
 * be taken as a frame start. Here the bytes arrive back to back, so only the
 * length and footer can save it.
 */
TEST_CASE(a_false_header_inside_a_payload_is_not_a_frame_start)
{
    uint16_t ch[SBUS_CHANNELS];
    memset(ch, 0, sizeof(ch));
    ch[0] = SBUS_HEADER;
    uint8_t frame[SBUS_FRAME_BYTES];
    make(frame, ch, 0, 0);

    sbus_decoder_t d;
    sbus_frame_t f;
    sbus_decoder_reset(&d);
    uint32_t now = 0;
    gap(&now);

    /* Three frames back to back with no gaps between them at all. */
    int got = 0;
    for (int i = 0; i < 3; ++i) {
        got += feed(&d, frame, SBUS_FRAME_BYTES, &now, &f);
    }
    CHECK_EQ(got, 3);
    CHECK_EQ(d.frames, 3);
    CHECK_EQ(d.bad_footer, 0);
}

TEST_CASE(a_frame_with_the_wrong_tail_is_refused_and_counted_apart)
{
    uint16_t ch[SBUS_CHANNELS];
    memset(ch, 0, sizeof(ch));
    uint8_t frame[SBUS_FRAME_BYTES];
    sbus_decoder_t d;
    sbus_frame_t f;
    uint32_t now = 0;

    make(frame, ch, 0, 0xFF);            /* no receiver sends this */
    sbus_decoder_reset(&d);
    gap(&now);
    CHECK_EQ(feed(&d, frame, SBUS_FRAME_BYTES, &now, &f), 0);
    CHECK_EQ(d.bad_footer, 1);
    CHECK_EQ(d.frames, 0);

    /* The variants real receivers send are accepted, because refusing them
     * would refuse hardware that works. */
    const uint8_t ok[] = { 0x00, 0x04, 0x14, 0x24, 0x34 };
    for (size_t i = 0; i < sizeof(ok); ++i) {
        make(frame, ch, 0, ok[i]);
        sbus_decoder_reset(&d);
        gap(&now);
        if (feed(&d, frame, SBUS_FRAME_BYTES, &now, &f) != 1) {
            T_FAIL("footer 0x%02X was refused", ok[i]);
        }
    }
}

/* Rubbish before a frame is discarded a byte at a time rather than swallowing
 * the frame behind it. */
TEST_CASE(noise_before_a_frame_does_not_eat_it)
{
    uint16_t ch[SBUS_CHANNELS];
    memset(ch, 0, sizeof(ch));
    ch[3] = 777;
    uint8_t frame[SBUS_FRAME_BYTES];
    make(frame, ch, 0, 0);

    sbus_decoder_t d;
    sbus_frame_t f;
    sbus_decoder_reset(&d);
    uint32_t now = 0;
    gap(&now);

    const uint8_t noise[] = { 0x55, 0xAA, 0x00, 0xFF, 0x12 };
    feed(&d, noise, sizeof(noise), &now, &f);
    CHECK_EQ(feed(&d, frame, SBUS_FRAME_BYTES, &now, &f), 1);
    CHECK_EQ(f.channel[3], 777);
    CHECK(d.drops >= sizeof(noise));
}

/*
 * A byte gap must not be mistaken for a frame gap.  At 100 kbaud 8E2 the bytes
 * of one frame are 120 microseconds apart and frames are at least 4ms apart,
 * so the threshold has to sit between; a threshold below the byte spacing
 * restarts the frame on every byte, which is no framing at all.
 */
TEST_CASE(the_gap_threshold_sits_between_a_byte_and_a_frame)
{
    CHECK(SBUS_GAP_US > 120u * 4u);     /* clear of any plausible byte time */
    CHECK(SBUS_GAP_US < 4000u);         /* under the smallest frame gap */

    /* And a frame whose bytes arrive at the real spacing is not split by it. */
    uint16_t ch[SBUS_CHANNELS];
    memset(ch, 0, sizeof(ch));
    ch[7] = 1234;
    uint8_t frame[SBUS_FRAME_BYTES];
    make(frame, ch, 0, 0);
    sbus_decoder_t d;
    sbus_frame_t f;
    sbus_decoder_reset(&d);
    uint32_t now = 0;
    gap(&now);
    CHECK_EQ(feed(&d, frame, SBUS_FRAME_BYTES, &now, &f), 1);
    CHECK_EQ(f.channel[7], 1234);
}

TEST_CASE(each_scale_hits_the_counts_of_its_table)
{
    /* Counts a transmitter at 988, 1500 and 2012us produced on three
     * receivers, and what each scale makes of them. */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 205u), 988);    /* 988.125 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 1024u), 1500);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 1841u), 2011);  /* 2010.625 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 172u), 988);     /* 987.5, a half up */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 992u), 1500);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 1811u), 2012);   /* 2011.875 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 171u), 988);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 1023u), 1500); /* 1500.3 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 1874u), 2012);
    /* The reference point of each line. */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 1024u), 1500);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 992u), 1500);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 171u), 988);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 1500u), 1024u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FRSKY, 1500u), 992u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK, 988u), 171u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK, 2012u), 1874u);
    /* The default is the one Futaba defined. */
    CHECK_EQ((int)SBUS_SCALE_DEFAULT, (int)SBUS_SCALE_FUTABA);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_DEFAULT, 1024u), 1500);

    /*
     * The clamp is unreachable from the decoder (eleven bits map to
     * 860..2159us, inside it), so it only guards a caller passing a value
     * the decoder never produces.  Tested directly.
     */
    for (int s = 0; s < (int)SBUS_SCALE_COUNT; ++s) {
        CHECK_EQ(sbus_to_us((sbus_scale_t)s, 60000u), 2200);
    }
    /* Monotonic across the whole raw range, and never a pulse that would
     * damage anything even when the receiver sends outside the usual span. */
    for (int s = 0; s < (int)SBUS_SCALE_COUNT; ++s) {
        uint16_t prev = 0;
        for (uint32_t raw = 0; raw <= SBUS_RAW_MAX; ++raw) {
            const uint16_t us = sbus_to_us((sbus_scale_t)s, (uint16_t)raw);
            if (us < 800 || us > 2200) {
                T_FAIL("scale %d raw %u mapped to %u us", s, (unsigned)raw,
                       us);
                return;
            }
            if (raw > 0 && us < prev) {
                T_FAIL("scale %d raw %u went backwards: %u after %u", s,
                       (unsigned)raw, us, prev);
                return;
            }
            prev = us;
        }
    }
}

TEST_CASE(a_scale_past_the_table_reads_as_the_default_and_names_are_fixed)
{
    CHECK_EQ(sbus_to_us((sbus_scale_t)SBUS_SCALE_COUNT, 1024u), 1500);
    CHECK_EQ(sbus_to_us((sbus_scale_t)99, 205u), 988);
    CHECK_EQ(sbus_from_us((sbus_scale_t)SBUS_SCALE_COUNT, 1500u), 1024u);
    CHECK_EQ(sbus_from_us((sbus_scale_t)99, 988u), 205u);
    CHECK_EQ(strcmp(sbus_scale_name(SBUS_SCALE_FUTABA), "FUTABA"), 0);
    CHECK_EQ(strcmp(sbus_scale_name(SBUS_SCALE_FRSKY), "FRSKY"), 0);
    CHECK_EQ(strcmp(sbus_scale_name(SBUS_SCALE_RADIOLINK), "RADIOLINK"), 0);
    CHECK_EQ(strcmp(sbus_scale_name((sbus_scale_t)SBUS_SCALE_COUNT), "FUTABA"), 0);
}

TEST_CASE(null_arguments_are_refused_rather_than_dereferenced)
{
    sbus_decoder_reset(NULL);
    CHECK_EQ(sbus_decode_byte(NULL, SBUS_HEADER, 0, NULL), false);

    /* A decoder with nowhere to put the answer still frames correctly. */
    uint16_t ch[SBUS_CHANNELS];
    memset(ch, 0, sizeof(ch));
    uint8_t frame[SBUS_FRAME_BYTES];
    make(frame, ch, 0, 0);
    sbus_decoder_t d;
    sbus_decoder_reset(&d);
    uint32_t now = 0;
    gap(&now);
    CHECK_EQ(feed(&d, frame, SBUS_FRAME_BYTES, &now, NULL), 1);
    CHECK_EQ(d.frames, 1);
}

TEST_CASE(the_microsecond_mapping_rounds_a_half_up_in_every_scale)
{
    /* 0.625us a count: 4 counts are 2.5us, so a half falls on every 4th
     * count from the reference, and goes up on both sides of it. */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 992u), 1500);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 993u), 1501);    /* 500.625 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 994u), 1501);    /* 501.25  */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 995u), 1502);    /* 501.875 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 991u), 1499);    /* 499.375 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 990u), 1499);    /* 498.75  */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 989u), 1498);    /* 498.125 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 988u), 1498);    /* 497.5: up */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 996u), 1503);    /* 502.5: up */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 0u), 880);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FRSKY, 2047u), 2159);   /* 2159.375 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 0u), 860);
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 2047u), 2139);  /* 2139.375 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 1023u), 1499);  /* 1499.375 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_FUTABA, 1028u), 1503);  /* 1502.5: up */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 0u), 885);   /* 885.2 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 2047u), 2116); /* 2115.7 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 172u), 989);  /* 988.6 */
    CHECK_EQ(sbus_to_us(SBUS_SCALE_RADIOLINK, 170u), 987);  /* 987.4 */
}

/* ------------------------------------------------------------ the encoder */

/* A frame with every field set from arguments, for the encoder tests. */
static sbus_frame_t frame_of(const uint16_t *ch, uint8_t flags)
{
    sbus_frame_t f;
    memset(&f, 0, sizeof(f));
    memcpy(f.channel, ch, sizeof(f.channel));
    f.ch17       = (flags & SBUS_FLAG_CH17) != 0u;
    f.ch18       = (flags & SBUS_FLAG_CH18) != 0u;
    f.frame_lost = (flags & SBUS_FLAG_FRAME_LOST) != 0u;
    f.failsafe   = (flags & SBUS_FLAG_FAILSAFE) != 0u;
    return f;
}

/* Byte by byte, so a failure names the byte. */
static bool same_bytes(const char *name, const uint8_t *got,
                       const uint8_t *want)
{
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        if (got[i] != want[i]) {
            T_FAIL("%s: byte %u is 0x%02X, want 0x%02X", name, i, got[i],
                   want[i]);
            return false;
        }
    }
    return true;
}

/*
 * Two frames whose bytes come from the published layout, not from this
 * module: the sixteen values shifted into one 176-bit integer written out
 * least significant byte first, and the bytes read back to the same values
 * through the published per-channel expressions (channel 2 is data byte 2
 * shifted down three bits ORed with data byte 3 shifted up five, and so on).
 */
TEST_CASE(the_encoder_writes_the_published_layout_byte_for_byte)
{
    /* Every channel at 1024: bit 10 alone, which walks through the bytes. */
    static const uint8_t centre[SBUS_FRAME_BYTES] = {
        0x0F, 0x00, 0x04, 0x20, 0x00, 0x01, 0x08, 0x40, 0x00, 0x02, 0x10,
        0x80, 0x00, 0x04, 0x20, 0x00, 0x01, 0x08, 0x40, 0x00, 0x02, 0x10,
        0x80, 0x00, 0x00,
    };
    /* Both fixed points, both raw limits, a false header (0x0F in channel
     * 9), alternating bits, CH17 and failsafe. */
    static const uint16_t mixed_ch[SBUS_CHANNELS] = {
        172, 992, 1811, 0, 2047, 1, 1024, 1023,
        0x0F, 0x555, 0x2AA, 1500, 300, 1700, 7, 2040,
    };
    static const uint8_t mixed[SBUS_FRAME_BYTES] = {
        0x0F, 0xAC, 0x00, 0xDF, 0xC4, 0x01, 0xF0, 0xFF, 0x00, 0x00, 0xF0,
        0x7F, 0x0F, 0xA8, 0xAA, 0xAA, 0xB8, 0xCB, 0x12, 0x52, 0x1F, 0x00,
        0xFF, 0x09, 0x00,
    };
    uint16_t ch[SBUS_CHANNELS];
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        ch[c] = 1024u;
    }
    uint8_t got[SBUS_FRAME_BYTES];

    sbus_frame_t f = frame_of(ch, 0);
    CHECK(sbus_encode(&f, got));
    same_bytes("all 1024", got, centre);

    f = frame_of(mixed_ch, SBUS_FLAG_CH17 | SBUS_FLAG_FAILSAFE);
    CHECK(sbus_encode(&f, got));
    same_bytes("mixed", got, mixed);

    /* The test's own packer agrees, flags and footer included. */
    uint8_t want[SBUS_FRAME_BYTES];
    make(want, mixed_ch, SBUS_FLAG_CH17 | SBUS_FLAG_FAILSAFE, SBUS_FOOTER);
    same_bytes("mixed against make()", got, want);
}

/*
 * The two ends of the field.  The output is filled with 0xA5 first, so a
 * byte the encoder does not write shows up rather than reading as zero.
 */
TEST_CASE(all_zero_and_all_2047_fill_the_payload_and_nothing_else)
{
    uint16_t ch[SBUS_CHANNELS];
    uint8_t got[SBUS_FRAME_BYTES];
    uint8_t want[SBUS_FRAME_BYTES];

    memset(ch, 0, sizeof(ch));
    sbus_frame_t f = frame_of(ch, 0);
    memset(got, 0xA5, sizeof(got));
    CHECK(sbus_encode(&f, got));
    memset(want, 0x00, sizeof(want));
    want[0] = SBUS_HEADER;
    same_bytes("all zero", got, want);

    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        ch[c] = SBUS_RAW_MAX;
    }
    f = frame_of(ch, 0);
    memset(got, 0xA5, sizeof(got));
    CHECK(sbus_encode(&f, got));
    /* 176 one bits fill the 22 payload bytes exactly. */
    memset(want, 0xFF, sizeof(want));
    want[0]  = SBUS_HEADER;
    want[23] = 0x00;
    want[24] = SBUS_FOOTER;
    same_bytes("all 2047", got, want);
}

/*
 * One flag at a time: its own bit in byte 23, no other byte moved, bits 4
 * to 7 clear, and the decoder reads back that flag alone.
 */
TEST_CASE(each_flag_alone_sets_its_own_bit_and_decodes_alone)
{
    uint16_t ch[SBUS_CHANNELS];
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        ch[c] = (uint16_t)(c * 97u + 300u);
    }
    uint8_t none[SBUS_FRAME_BYTES];
    sbus_frame_t f = frame_of(ch, 0);
    CHECK(sbus_encode(&f, none));
    CHECK_EQ(none[23], 0x00);

    static const uint8_t flags[] = {
        SBUS_FLAG_CH17, SBUS_FLAG_CH18, SBUS_FLAG_FRAME_LOST,
        SBUS_FLAG_FAILSAFE,
    };
    for (size_t i = 0; i < sizeof(flags); ++i) {
        f = frame_of(ch, flags[i]);
        uint8_t got[SBUS_FRAME_BYTES];
        CHECK(sbus_encode(&f, got));
        uint8_t want[SBUS_FRAME_BYTES];
        memcpy(want, none, sizeof(want));
        want[23] = flags[i];
        same_bytes("one flag", got, want);

        sbus_decoder_t d;
        sbus_frame_t back;
        sbus_decoder_reset(&d);
        uint32_t now = 0;
        gap(&now);
        if (feed(&d, got, SBUS_FRAME_BYTES, &now, &back) != 1) {
            T_FAIL("flag 0x%02X: the frame did not decode", flags[i]);
            continue;
        }
        CHECK_EQ(back.ch17, flags[i] == SBUS_FLAG_CH17);
        CHECK_EQ(back.ch18, flags[i] == SBUS_FLAG_CH18);
        CHECK_EQ(back.frame_lost, flags[i] == SBUS_FLAG_FRAME_LOST);
        CHECK_EQ(back.failsafe, flags[i] == SBUS_FLAG_FAILSAFE);
    }

    /* All four together are 0x0F and still leave the upper nibble clear. */
    f = frame_of(ch, 0x0Fu);
    uint8_t all[SBUS_FRAME_BYTES];
    CHECK(sbus_encode(&f, all));
    CHECK_EQ(all[23], 0x0F);
}

/* xorshift32: a fixed sequence, the same on every host. */
static uint32_t next_rand(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

/*
 * Random frames through the encoder and back through the decoder, fed as
 * one stream at the real byte spacing with the inter-frame gap.  Every
 * channel and every flag comes back as given.
 */
TEST_CASE(random_frames_encode_and_decode_back_unchanged)
{
    uint32_t seed = 0x5B05C0DEu;
    sbus_decoder_t d;
    sbus_decoder_reset(&d);
    uint32_t now = 0;

    for (unsigned n = 0; n < 2000u; ++n) {
        uint16_t ch[SBUS_CHANNELS];
        for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
            ch[c] = (uint16_t)(next_rand(&seed) & SBUS_RAW_MAX);
        }
        const sbus_frame_t in = frame_of(ch, (uint8_t)(next_rand(&seed)
                                                       & 0x0Fu));
        uint8_t bytes[SBUS_FRAME_BYTES];
        if (!sbus_encode(&in, bytes)) {
            T_FAIL("frame %u was refused", n);
            return;
        }
        sbus_frame_t out;
        gap(&now);
        if (feed(&d, bytes, SBUS_FRAME_BYTES, &now, &out) != 1) {
            T_FAIL("frame %u did not decode", n);
            return;
        }
        if (memcmp(out.channel, in.channel, sizeof(in.channel)) != 0
            || out.ch17 != in.ch17 || out.ch18 != in.ch18
            || out.frame_lost != in.frame_lost
            || out.failsafe != in.failsafe) {
            T_FAIL("frame %u came back different", n);
            return;
        }
    }
    CHECK_EQ(d.frames, 2000);
    CHECK_EQ(d.bad_footer, 0);
    CHECK_EQ(d.drops, 0);
}

/*
 * A channel above eleven bits refuses the frame, in every channel position,
 * and leaves the output as it was.  2047 is the last value accepted.
 */
TEST_CASE(a_channel_above_2047_refuses_the_frame_and_writes_nothing)
{
    static const uint16_t bad[] = { SBUS_RAW_MAX + 1u, 4095u, 0xFFFFu };
    for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
        for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
            uint16_t ch[SBUS_CHANNELS];
            for (unsigned k = 0; k < SBUS_CHANNELS; ++k) {
                ch[k] = 1000u;
            }
            ch[c] = bad[i];
            const sbus_frame_t f = frame_of(ch, 0x0Fu);
            uint8_t got[SBUS_FRAME_BYTES];
            memset(got, 0xA5, sizeof(got));
            if (sbus_encode(&f, got)) {
                T_FAIL("channel %u = %u was accepted", c, bad[i]);
                return;
            }
            for (unsigned b = 0; b < SBUS_FRAME_BYTES; ++b) {
                if (got[b] != 0xA5u) {
                    T_FAIL("channel %u = %u: byte %u written on refusal", c,
                           bad[i], b);
                    return;
                }
            }
        }
        uint16_t ch[SBUS_CHANNELS];
        memset(ch, 0, sizeof(ch));
        ch[c] = SBUS_RAW_MAX;
        const sbus_frame_t f = frame_of(ch, 0);
        uint8_t got[SBUS_FRAME_BYTES];
        CHECK(sbus_encode(&f, got));
    }

    /* NULL on either side is refused rather than dereferenced. */
    uint16_t ch[SBUS_CHANNELS];
    memset(ch, 0, sizeof(ch));
    const sbus_frame_t f = frame_of(ch, 0);
    uint8_t got[SBUS_FRAME_BYTES];
    CHECK_EQ(sbus_encode(NULL, got), false);
    CHECK_EQ(sbus_encode(&f, NULL), false);
}

TEST_CASE(microseconds_to_raw_rounds_a_half_up_in_every_scale)
{
    /* 1.6 counts a us in FUTABA and FRSKY: a half at 1.5 counts past the
     * reference, 1us apart. */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 1500u), 1024u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 1501u), 1026u);   /* 1025.6 */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 1502u), 1027u);   /* 1027.2 */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 1499u), 1022u);   /* 1022.4 */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 1000u), 224u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 2000u), 1824u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FRSKY, 1500u), 992u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FRSKY, 1000u), 192u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FRSKY, 988u), 173u);      /* 172.8 */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FRSKY, 2012u), 1811u);    /* 1811.2 */
    /* Counts a us: 1.6 on the two 0.625us lines, 1.663 on the radiolink
     * line. */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK, 1500u), 1023u); /* 1023.0 */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK, 1501u), 1024u); /* 1024.1 */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK, 1499u), 1021u); /* 1020.8 */
    /* The ends of the raw field and the clamp past them. */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 860u), 0u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 859u), 0u);       /* -1.6, clamped */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 0u), 0u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 2139u), 2046u);   /* 2046.4 */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 2140u), 2047u);   /* 2048.0, clamped */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 0xFFFFu), 2047u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FRSKY, 0xFFFFu), 2047u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK, 0xFFFFu), 2047u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK, 0u), 0u);
}

/*
 * Every pulse width a uint16_t holds.  From 895us to 2144us the decoder's
 * mapping gives back the pulse the encoder's mapping was given; outside
 * that the raw value is clamped to 0 or 2047, the ends of the field.
 * The other way, raw to us to raw, lands within one count.
 */
TEST_CASE(microseconds_round_trip_over_the_whole_raw_range)
{
    for (int s = 0; s < (int)SBUS_SCALE_COUNT; ++s) {
        const sbus_scale_t sc = (sbus_scale_t)s;
        /* The pulses of count 0 and of count 2047. */
        const uint16_t lo = sbus_to_us(sc, 0u);
        const uint16_t hi = sbus_to_us(sc, SBUS_RAW_MAX);

        for (uint32_t us = 0; us <= 0xFFFFu; ++us) {
            const uint16_t raw = sbus_from_us(sc, (uint16_t)us);
            const uint16_t back = sbus_to_us(sc, raw);
            uint16_t want = (uint16_t)us;
            if (us < lo) {
                want = lo;
            } else if (us > hi) {
                want = hi;
            }
            if (raw > SBUS_RAW_MAX || back != want) {
                T_FAIL("scale %d: %u us -> raw %u -> %u us, want %u", s,
                       (unsigned)us, raw, back, want);
                return;
            }
            if (us > 0u && raw < sbus_from_us(sc, (uint16_t)(us - 1u))) {
                T_FAIL("scale %d: %u us went backwards", s, (unsigned)us);
                return;
            }
        }
        for (uint32_t raw = 0; raw <= SBUS_RAW_MAX; ++raw) {
            const uint16_t us = sbus_to_us(sc, (uint16_t)raw);
            const int again = (int)sbus_from_us(sc, us);
            if (again - (int)raw > 1 || (int)raw - again > 1) {
                T_FAIL("scale %d: raw %u -> %u us -> raw %d", s,
                       (unsigned)raw, us, again);
                return;
            }
        }
    }
    /* The reference points survive that direction exactly. */
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA,
                          sbus_to_us(SBUS_SCALE_FUTABA, 1024u)), 1024u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FRSKY,
                          sbus_to_us(SBUS_SCALE_FRSKY, 992u)), 992u);
    CHECK_EQ(sbus_from_us(SBUS_SCALE_RADIOLINK,
                          sbus_to_us(SBUS_SCALE_RADIOLINK, 171u)), 171u);
}

/* One character's pad levels, first bit first, from the definition: the
 * UART's levels (start 0, data least significant bit first, even parity,
 * two stop bits 1), then inverted for the pad. */
static void pad_levels(uint8_t byte, bool *bit)
{
    unsigned ones = 0u;
    bit[0] = false;
    for (unsigned b = 0; b < 8u; ++b) {
        bit[1u + b] = ((byte >> b) & 1u) != 0u;
        ones += bit[1u + b] ? 1u : 0u;
    }
    bit[9] = (ones % 2u) != 0u;     /* the total of ones is even */
    bit[10] = true;
    bit[11] = true;
    for (unsigned i = 0; i < 12u; ++i) {
        bit[i] = !bit[i];
    }
}

TEST_CASE(a_character_is_twelve_bits_with_even_parity_inverted_for_the_pad)
{
    for (unsigned v = 0; v < 256u; ++v) {
        bool want[12];
        pad_levels((uint8_t)v, want);
        const uint32_t w = sbus_char_word((uint8_t)v);
        CHECK_EQ(w >> 12, 0u);                       /* nothing above 12 bits */
        for (unsigned i = 0; i < 12u; ++i) {
            if (((w >> i) & 1u) != (want[i] ? 1u : 0u)) {
                T_FAIL("byte 0x%02X bit %u", v, i);
                return;
            }
        }
        /* Start high, both stop bits low on the pad. */
        CHECK_EQ(w & 1u, 1u);
        CHECK_EQ((w >> 10) & 3u, 0u);
    }
}

TEST_CASE(the_words_for_the_limit_bytes_are_the_ones_written_down)
{
    /* 0x00: no ones, parity 0.  UART 0 00000000 0 11, so the pad is
     * 1 11111111 1 00 and the word 0x3FF. */
    CHECK_EQ(sbus_char_word(0x00u), 0x3FFu);
    /* 0xFF: eight ones, parity 0.  UART 0 11111111 0 11, pad 1 00000000 1 00. */
    CHECK_EQ(sbus_char_word(0xFFu), 0x201u);
    /* 0x0F, the header: four ones, parity 0.  UART 0 11110000 0 11, pad
     * 1 00001111 1 00. */
    CHECK_EQ(sbus_char_word(SBUS_HEADER), 0x3E1u);
    /* 0x01: one one, parity 1.  UART 0 10000000 1 11, pad 1 01111111 0 00. */
    CHECK_EQ(sbus_char_word(0x01u), 0x1FDu);
    /* 0x80: one one, parity 1.  UART 0 00000001 1 11, pad 1 11111110 0 00. */
    CHECK_EQ(sbus_char_word(0x80u), 0x0FFu);
}

TEST_CASE(a_frame_is_25_words_and_a_null_frame_is_refused)
{
    uint8_t bytes[SBUS_FRAME_BYTES];
    uint32_t words[SBUS_FRAME_BYTES];
    uint32_t keep[SBUS_FRAME_BYTES];
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        bytes[i] = (uint8_t)(i * 37u + 5u);
        words[i] = 0xDEADBEEFu;
        keep[i] = 0xDEADBEEFu;
    }
    CHECK(sbus_frame_words(bytes, words));
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        CHECK_EQ(words[i], sbus_char_word(bytes[i]));
    }
    CHECK(!sbus_frame_words(NULL, words));
    CHECK(!sbus_frame_words(bytes, NULL));
    memcpy(words, keep, sizeof(words));
    CHECK(!sbus_frame_words(NULL, words));
    CHECK(memcmp(words, keep, sizeof(words)) == 0);
}

TEST_CASE(the_line_timing_constants_agree_with_each_other)
{
    /* 100000 baud: 10us a bit, 12 bits 120us, 25 characters 3000us. */
    CHECK_EQ(1000000u / SBUS_BAUD, 10u);
    CHECK_EQ(SBUS_CHAR_BITS * (1000000u / SBUS_BAUD), SBUS_CHAR_US);
    CHECK_EQ(SBUS_FRAME_US, 3000u);
    /* A frame fits both periods with room before the next one is due. */
    CHECK(SBUS_FRAME_US < SBUS_PERIOD_FAST_US / 2u);
    /* The rate registers are the periods as frames a second, rounded. */
    CHECK_EQ((1000000u + SBUS_PERIOD_US / 2u) / SBUS_PERIOD_US, SBUS_RATE_HZ);
    CHECK_EQ((1000000u + SBUS_PERIOD_FAST_US / 2u) / SBUS_PERIOD_FAST_US,
             SBUS_RATE_FAST_HZ);
}

TEST_CASE(only_the_two_rates_stand_for_a_period)
{
    CHECK_EQ(sbus_period_us(71u), 14000u);
    CHECK_EQ(sbus_period_us(143u), 7000u);
    const uint16_t bad[] = { 0u, 1u, 50u, 70u, 72u, 100u, 142u, 144u, 560u,
                             1000u, 0x8000u, 0xFFFFu };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(sbus_period_us(bad[i]), 0u);
    }
}

int main(void)
{
    RUN(a_frame_decodes_to_the_channels_that_were_packed);
    RUN(every_bit_of_every_channel_lands_in_its_own_channel);
    RUN(the_extremes_of_the_range_survive);
    RUN(the_flags_come_through_and_failsafe_is_not_just_another_channel);
    RUN(a_stream_joined_mid_frame_resynchronises_on_the_gap);
    RUN(a_false_header_inside_a_payload_is_not_a_frame_start);
    RUN(a_frame_with_the_wrong_tail_is_refused_and_counted_apart);
    RUN(noise_before_a_frame_does_not_eat_it);
    RUN(the_gap_threshold_sits_between_a_byte_and_a_frame);
    RUN(each_scale_hits_the_counts_of_its_table);
    RUN(a_scale_past_the_table_reads_as_the_default_and_names_are_fixed);
    RUN(the_microsecond_mapping_rounds_a_half_up_in_every_scale);
    RUN(null_arguments_are_refused_rather_than_dereferenced);
    RUN(the_encoder_writes_the_published_layout_byte_for_byte);
    RUN(all_zero_and_all_2047_fill_the_payload_and_nothing_else);
    RUN(each_flag_alone_sets_its_own_bit_and_decodes_alone);
    RUN(random_frames_encode_and_decode_back_unchanged);
    RUN(a_channel_above_2047_refuses_the_frame_and_writes_nothing);
    RUN(microseconds_to_raw_rounds_a_half_up_in_every_scale);
    RUN(microseconds_round_trip_over_the_whole_raw_range);
    RUN(a_character_is_twelve_bits_with_even_parity_inverted_for_the_pad);
    RUN(the_words_for_the_limit_bytes_are_the_ones_written_down);
    RUN(a_frame_is_25_words_and_a_null_frame_is_refused);
    RUN(the_line_timing_constants_agree_with_each_other);
    RUN(only_the_two_rates_stand_for_a_period);
    return test_summary("sbus");
}
