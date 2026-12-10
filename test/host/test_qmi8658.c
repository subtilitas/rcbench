/*
 * The QMI8658's register codec and accelerometer FIFO parse
 * (shared/sense/qmi8658.c), against the register map of the datasheet
 * (QST QMI8658C Rev 0.9: Table 22 register map, Table 26 CTRL2/CTRL5/
 * CTRL7, Table 35 FIFO registers, Section 8.1 FIFO byte order, Table 7
 * sensitivity, Table 21 temperature; QMI8658A Rev A Section 8.4: the
 * FIFO count in words of 2 bytes).
 *
 * The failures this is about: a field shifted into its neighbour's bits,
 * the FIFO's 10-bit count losing its high bits or taking the reserved
 * ones, a sample read high byte first, a sign lost, a part sample taken
 * as a whole one, a write order that enables the FIFO before the
 * accelerometer, the word count read as bytes (half the FIFO read, the
 * next read 3 bytes into a sample), and a misframed batch let through.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "qmi8658.h"

#include <string.h>

TEST_CASE(the_registers_sit_at_table_22s_addresses)
{
    CHECK_EQ(QMI8658_WHO_AM_I, 0x00);
    CHECK_EQ(QMI8658_CTRL1, 0x02);
    CHECK_EQ(QMI8658_CTRL2, 0x03);
    CHECK_EQ(QMI8658_CTRL5, 0x06);
    CHECK_EQ(QMI8658_CTRL7, 0x08);
    CHECK_EQ(QMI8658_CTRL9, 0x0A);
    CHECK_EQ(QMI8658_FIFO_WTM_TH, 0x13);
    CHECK_EQ(QMI8658_FIFO_CTRL, 0x14);
    CHECK_EQ(QMI8658_FIFO_SMPL_CNT, 0x15);
    CHECK_EQ(QMI8658_FIFO_STATUS, 0x16);
    CHECK_EQ(QMI8658_FIFO_DATA, 0x17);
    CHECK_EQ(QMI8658_STATUSINT, 0x2D);
    CHECK_EQ(QMI8658_TEMP_L, 0x33);
    CHECK_EQ(QMI8658_AX_L, 0x35);
    CHECK_EQ(QMI8658_RESET, 0x60);
    CHECK_EQ(QMI8658_ADDR_SA0_LOW, 0x6B);
    CHECK_EQ(QMI8658_CMD_REQ_FIFO, 0x05);
    CHECK(qmi8658_id_ok(0x05u));
    CHECK(!qmi8658_id_ok(0x00u));
    CHECK(!qmi8658_id_ok(0x68u));
    CHECK(!qmi8658_id_ok(0xFFu));
}

TEST_CASE(ctrl2_ctrl5_and_fifo_ctrl_put_each_field_in_its_bits)
{
    /* CTRL2: aFS bits 6-4, aODR bits 3-0, aST bit 7 stays 0. */
    CHECK_EQ(qmi8658_ctrl2(QMI8658_AFS_2G, QMI8658_AODR_250HZ), 0x05);
    CHECK_EQ(qmi8658_ctrl2(QMI8658_AFS_16G, QMI8658_AODR_1000HZ), 0x33);
    CHECK_EQ(qmi8658_ctrl2(QMI8658_AFS_4G, QMI8658_AODR_LP3HZ), 0x1F);
    CHECK_EQ(qmi8658_ctrl2(QMI8658_AFS_8G, QMI8658_AODR_31HZ25), 0x28);
    CHECK_EQ(qmi8658_ctrl2((qmi8658_afs_t)0xFF, (qmi8658_aodr_t)0xFF), 0x7F);
    /* CTRL5: aLPF_MODE bits 2-1, aLPF_EN bit 0; the gyro half 0. */
    CHECK_EQ(qmi8658_ctrl5_acc(QMI8658_LPF_3P63, true), 0x03);
    CHECK_EQ(qmi8658_ctrl5_acc(QMI8658_LPF_13P37, false), 0x06);
    CHECK_EQ(qmi8658_ctrl5_acc(QMI8658_LPF_2P66, true), 0x01);
    CHECK_EQ(qmi8658_ctrl5_acc((qmi8658_lpf_t)0xFF, true), 0x07);
    /* FIFO_CTRL: size bits 3-2, mode bits 1-0, FIFO_rd_mode 0. */
    CHECK_EQ(qmi8658_fifo_ctrl(QMI8658_FIFO_16, QMI8658_FIFO_STREAM), 0x02);
    CHECK_EQ(qmi8658_fifo_ctrl(QMI8658_FIFO_128, QMI8658_FIFO_FIFO), 0x0D);
    CHECK_EQ(qmi8658_fifo_ctrl(QMI8658_FIFO_64, QMI8658_FIFO_BYPASS), 0x08);
    CHECK_EQ(qmi8658_fifo_ctrl((qmi8658_fifo_size_t)0xFF,
                               (qmi8658_fifo_mode_t)0xFF), 0x0F);
}

TEST_CASE(sensitivity_halves_with_each_range_step_as_table_7)
{
    CHECK_EQ(qmi8658_lsb_per_g(QMI8658_AFS_2G), 16384);
    CHECK_EQ(qmi8658_lsb_per_g(QMI8658_AFS_4G), 8192);
    CHECK_EQ(qmi8658_lsb_per_g(QMI8658_AFS_8G), 4096);
    CHECK_EQ(qmi8658_lsb_per_g(QMI8658_AFS_16G), 2048);
}

TEST_CASE(the_angle_set_up_is_2g_250hz_9hz1_stream_with_the_fifo_last)
{
    qmi8658_acc_cfg_t cfg;
    qmi8658_acc_cfg_default(&cfg);
    qmi8658_acc_cfg_default(NULL);
    qmi8658_wr_t w[8];
    CHECK_EQ(qmi8658_setup_acc(&cfg, w, 8u), QMI8658_SETUP_WRITES);
    const qmi8658_wr_t want[QMI8658_SETUP_WRITES] = {
        {0x02, 0x40},  /* CTRL1: auto increment, little endian */
        {0x03, 0x05},  /* CTRL2: ±2g, 250Hz */
        {0x06, 0x03},  /* CTRL5: LPF mode 01, on: 9.1Hz (Table 11) */
        {0x08, 0x01},  /* CTRL7: accelerometer alone */
        {0x13, 0x05},  /* FIFO_WTM_TH: 5 samples, 20ms */
        {0x14, 0x02},  /* FIFO_CTRL: 16 samples, stream */
    };
    for (size_t i = 0; i < QMI8658_SETUP_WRITES; ++i) {
        CHECK_EQ(w[i].reg, want[i].reg);
        CHECK_EQ(w[i].val, want[i].val);
    }
    CHECK_EQ(qmi8658_setup_acc(&cfg, w, QMI8658_SETUP_WRITES - 1u), 0u);
    CHECK_EQ(qmi8658_setup_acc(NULL, w, 8u), 0u);
    CHECK_EQ(qmi8658_setup_acc(&cfg, NULL, 8u), 0u);
}

TEST_CASE(the_power_down_turns_both_sensors_off_then_the_oscillator)
{
    qmi8658_wr_t w[4];
    CHECK_EQ(qmi8658_power_down(w, 4u), QMI8658_POWER_DOWN_WRITES);
    CHECK_EQ(QMI8658_POWER_DOWN_WRITES, 2u);
    /* CTRL7 first: accelerometer and gyroscope off (Table 31). */
    CHECK_EQ(w[0].reg, 0x08);
    CHECK_EQ(w[0].val, 0x00);
    /* Then CTRL1 bit 0, sensorDisable: the 2MHz oscillator off, the
     * interface's auto increment and little endian kept (Table 26). */
    CHECK_EQ(w[1].reg, 0x02);
    CHECK_EQ(w[1].val, 0x41);
    CHECK_EQ(w[1].val & QMI8658_CTRL1_SENSOR_DISABLE, 0x01);
    CHECK_EQ(qmi8658_power_down(w, QMI8658_POWER_DOWN_WRITES - 1u), 0u);
    CHECK_EQ(qmi8658_power_down(NULL, 4u), 0u);
}

TEST_CASE(fifo_status_takes_four_flags_and_a_10_bit_word_count)
{
    /* Rev A Section 8.4: bytes = 2 x the 10-bit count. */
    qmi8658_fifo_status_t s = qmi8658_fifo_status(0xF3u, 0xFFu);
    CHECK(s.full);
    CHECK(s.wtm);
    CHECK(s.overflow);
    CHECK(s.not_empty);
    CHECK_EQ(s.words, 1023);
    CHECK_EQ(s.bytes, 2046);
    s = qmi8658_fifo_status(0x10u, 15u);
    CHECK(!s.full);
    CHECK(!s.wtm);
    CHECK(!s.overflow);
    CHECK(s.not_empty);
    CHECK_EQ(s.words, 15);
    CHECK_EQ(s.bytes, 30);
    /* Bits 3-2 are reserved: set, they add nothing to the count. */
    s = qmi8658_fifo_status(0x0Cu, 0x00u);
    CHECK_EQ(s.bytes, 0);
    CHECK(!s.not_empty);
    s = qmi8658_fifo_status(0x41u, 0x20u);
    CHECK(s.wtm);
    CHECK_EQ(s.words, 0x120);
    CHECK_EQ(s.bytes, 0x240);
    /* The 16-sample FIFO full: 96 bytes, 48 words. */
    CHECK_EQ(qmi8658_fifo_status(0x90u, 48u).bytes, 96);
}

TEST_CASE(a_fifo_read_takes_whole_samples_or_none)
{
    CHECK_EQ(qmi8658_fifo_read_len(30u, 96u), 30u);
    CHECK_EQ(qmi8658_fifo_read_len(96u, 96u), 96u);
    CHECK_EQ(qmi8658_fifo_read_len(0u, 96u), 0u);
    /* More than the buffer: whole samples of the buffer; the rest stays
     * in the FIFO and starts on a sample. */
    CHECK_EQ(qmi8658_fifo_read_len(120u, 96u), 96u);
    CHECK_EQ(qmi8658_fifo_read_len(60u, 40u), 36u);
    CHECK_EQ(qmi8658_fifo_read_len(60u, 5u), 0u);
    /* Not whole samples: the framing is in doubt, nothing is read. */
    CHECK_EQ(qmi8658_fifo_read_len(15u, 96u), 0u);
    CHECK_EQ(qmi8658_fifo_read_len(32u, 96u), 0u);
    CHECK_EQ(qmi8658_fifo_read_len(4u, 96u), 0u);
}

/* Appends one sample as Section 8.1 orders it: AX_L AX_H AY_L ... */
static size_t put_sample(uint8_t *b, size_t at, int16_t x, int16_t y,
                         int16_t z)
{
    const int16_t v[3] = {x, y, z};
    for (int a = 0; a < 3; ++a) {
        const uint16_t u = (uint16_t)v[a];
        b[at++] = (uint8_t)(u & 0xFFu);
        b[at++] = (uint8_t)(u >> 8);
    }
    return at;
}

TEST_CASE(the_fifo_parse_reads_whole_6_byte_samples_low_byte_first)
{
    uint8_t b[64];
    size_t n = 0;
    n = put_sample(b, n, 16384, 0, 0);
    n = put_sample(b, n, -16384, 1, -1);
    n = put_sample(b, n, INT16_MIN, INT16_MAX, 0x1234);
    n = put_sample(b, n, 8192, -8192, 14189);
    n = put_sample(b, n, 0, 0, -16384);
    b[n++] = 0xAAu;  /* part of a 6th sample */
    b[n++] = 0x55u;
    CHECK_EQ(n, 32u);
    /* The order on the wire: 16384 = 0x4000 goes 00h, 40h. */
    CHECK_EQ(b[0], 0x00);
    CHECK_EQ(b[1], 0x40);
    qmi8658_raw3_t s[8];
    CHECK_EQ(qmi8658_fifo_parse_acc(b, n, s, 8u), 5u);
    CHECK_EQ(s[0].x, 16384);
    CHECK_EQ(s[0].y, 0);
    CHECK_EQ(s[1].x, -16384);
    CHECK_EQ(s[1].y, 1);
    CHECK_EQ(s[1].z, -1);
    CHECK_EQ(s[2].x, INT16_MIN);
    CHECK_EQ(s[2].y, INT16_MAX);
    CHECK_EQ(s[2].z, 0x1234);
    CHECK_EQ(s[3].z, 14189);
    CHECK_EQ(s[4].z, -16384);
    /* Room for 3: 3 taken.  Under 6 bytes: none.  NULL: none. */
    CHECK_EQ(qmi8658_fifo_parse_acc(b, n, s, 3u), 3u);
    CHECK_EQ(qmi8658_fifo_parse_acc(b, 5u, s, 8u), 0u);
    CHECK_EQ(qmi8658_fifo_parse_acc(NULL, n, s, 8u), 0u);
    CHECK_EQ(qmi8658_fifo_parse_acc(b, n, NULL, 8u), 0u);
    /* A count of 15 words from FIFO_STATUS is the 5 samples of 20ms. */
    const qmi8658_fifo_status_t st = qmi8658_fifo_status(0x10u, 15u);
    CHECK_EQ(qmi8658_fifo_parse_acc(b, st.bytes, s, 8u), 5u);
}

TEST_CASE(a_sample_at_either_rail_is_clipped)
{
    qmi8658_raw3_t s = {0, 0, 16384};
    CHECK(!qmi8658_clipped(&s));
    s.x = INT16_MAX;
    CHECK(qmi8658_clipped(&s));
    s.x = 0;
    s.y = INT16_MIN;
    CHECK(qmi8658_clipped(&s));
    s.y = 0;
    s.z = INT16_MIN;
    CHECK(qmi8658_clipped(&s));
    s.z = INT16_MAX - 1;
    CHECK(!qmi8658_clipped(&s));
    CHECK(!qmi8658_clipped(NULL));
}

/* A model of the part's FIFO: bytes in, bytes out, the count in words. */
typedef struct {
    uint8_t b[1536];
    size_t  len;
} fifo_model_t;

/* The still part: about 0, 0, +1g, a few LSB of noise, @p k samples. */
static void fifo_push_still(fifo_model_t *f, unsigned k, unsigned seed)
{
    for (unsigned i = 0u; i < k; ++i) {
        const int16_t nx = (int16_t)((int)((seed + i * 7u) % 41u) - 20);
        const int16_t ny = (int16_t)((int)((seed + i * 13u) % 37u) - 18);
        f->len = put_sample(f->b, f->len, nx, ny, (int16_t)(16384 + nx));
    }
}

/* FIFO_SMPL_CNT and FIFO_STATUS as the part gives them. */
static qmi8658_fifo_status_t fifo_count(const fifo_model_t *f)
{
    const unsigned words = (unsigned)(f->len / 2u);
    return qmi8658_fifo_status((uint8_t)(0x10u | ((words >> 8) & 3u)),
                               (uint8_t)(words & 0xFFu));
}

/* A FIFO_DATA burst of @p n bytes; what is left moves up. */
static void fifo_pop(fifo_model_t *f, uint8_t *out, size_t n)
{
    memcpy(out, f->b, n);
    memmove(f->b, f->b + n, f->len - n);
    f->len -= n;
}

TEST_CASE(the_count_taken_as_bytes_misframes_the_next_read_and_the_guard_drops_it)
{
    static fifo_model_t f;
    f.len = 0u;
    uint8_t buf[96];
    qmi8658_raw3_t s[16];
    qmi8658_axis_t prev;
    qmi8658_axis_init(&prev);
    unsigned dropped = 0u;
    unsigned misframed = 0u;
    /* The read before the fix: the 10-bit count as bytes.  5 samples a
     * 20ms frame, 15 words; 15 bytes read, 2 samples and 3 bytes taken. */
    for (unsigned frame = 0u; frame < 12u; ++frame) {
        fifo_push_still(&f, 5u, frame * 5u);
        const qmi8658_fifo_status_t st = fifo_count(&f);
        size_t n = st.words < sizeof buf ? st.words : sizeof buf;
        fifo_pop(&f, buf, n);
        const size_t got = qmi8658_fifo_parse_acc(buf, n, s, 16u);
        for (size_t k = 0u; k < got; ++k) {
            const int8_t d = qmi8658_dominant(&s[k]);
            misframed += d != 3 ? 1u : 0u;
        }
        if (got > 0u && qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev)
                        != QMI8658_BATCH_OK) {
            ++dropped;
        }
    }
    /* Reads after the first start 3 bytes into a sample: Z's high byte
     * with X's low byte, the axes off their frame. */
    CHECK(misframed > 0u);
    CHECK(dropped > 0u);
    CHECK(f.len > 0u);   /* the read left half the FIFO behind */

    /* The read after the fix: 2 x words, whole samples only. */
    f.len = 0u;
    qmi8658_axis_init(&prev);
    for (unsigned frame = 0u; frame < 12u; ++frame) {
        fifo_push_still(&f, 4u + frame % 3u, frame * 5u);
        const qmi8658_fifo_status_t st = fifo_count(&f);
        const size_t n = qmi8658_fifo_read_len(st.bytes, sizeof buf);
        CHECK_EQ(n, st.bytes);
        fifo_pop(&f, buf, n);
        const size_t got = qmi8658_fifo_parse_acc(buf, n, s, 16u);
        CHECK_EQ(got, 4u + frame % 3u);
        CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev),
                 QMI8658_BATCH_OK);
        for (size_t k = 0u; k < got; ++k) {
            CHECK_EQ(qmi8658_dominant(&s[k]), 3);
            CHECK(s[k].z > 16000 && s[k].z < 16500);
        }
        CHECK_EQ(f.len, 0u);
    }
}

TEST_CASE(a_full_fifo_read_in_two_parts_stays_on_the_sample_frame)
{
    static fifo_model_t f;
    f.len = 0u;
    fifo_push_still(&f, 16u, 3u);   /* 96 bytes, a 40-byte buffer */
    uint8_t buf[40];
    qmi8658_raw3_t s[16];
    qmi8658_axis_t prev;
    qmi8658_axis_init(&prev);
    while (f.len > 0u) {
        const size_t n = qmi8658_fifo_read_len(fifo_count(&f).bytes,
                                               sizeof buf);
        CHECK_EQ(n % 6u, 0u);
        CHECK(n > 0u);
        fifo_pop(&f, buf, n);
        const size_t got = qmi8658_fifo_parse_acc(buf, n, s, 16u);
        CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev),
                 QMI8658_BATCH_OK);
    }
}

TEST_CASE(the_guard_drops_turned_split_and_gyro_samples)
{
    uint8_t b[96];
    size_t n = 0u;
    for (int k = 0; k < 8; ++k) {
        n = put_sample(b, n, (int16_t)(5 * k - 20), (int16_t)(12 - 3 * k),
                       16384);
    }
    qmi8658_raw3_t s[16];
    qmi8658_axis_t prev;
    qmi8658_axis_init(&prev);
    /* Whole samples: Z up, passed; the batch's axis is kept. */
    size_t got = qmi8658_fifo_parse_acc(b, 30u, s, 16u);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_OK);
    CHECK_EQ(prev.axis, 3);
    /* 2 bytes in: Z reads as Y; 4 bytes in: Z reads as X.  |g| is 1g.
     * The axis held stays Z. */
    got = qmi8658_fifo_parse_acc(b + 2, 30u, s, 16u);
    CHECK_EQ(qmi8658_dominant(&s[0]), 2);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_AXIS);
    CHECK_EQ(prev.axis, 3);
    got = qmi8658_fifo_parse_acc(b + 4, 30u, s, 16u);
    CHECK_EQ(qmi8658_dominant(&s[0]), 1);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_AXIS);
    CHECK_EQ(prev.axis, 3);
    /* Alternating 2 and 4 bytes in never agree 3 times: all held back. */
    for (int k = 0; k < 6; ++k) {
        got = qmi8658_fifo_parse_acc(b + ((k & 1) ? 4 : 2), 30u, s, 16u);
        CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev),
                 QMI8658_BATCH_AXIS);
    }
    CHECK_EQ(prev.axis, 3);
    /* 3 bytes in: high bytes paired with low bytes; |g| leaves the band. */
    qmi8658_axis_init(&prev);
    prev.axis = 3;
    got = qmi8658_fifo_parse_acc(b + 3, 30u, s, 16u);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_MAG);
    CHECK_EQ(prev.axis, 3);   /* bad magnitudes name no axis */
    /* A gyroscope frame at rest (about 0) among the samples. */
    s[0] = (qmi8658_raw3_t){0, 0, 16384};
    s[1] = (qmi8658_raw3_t){3, -2, 1};
    CHECK_EQ(qmi8658_batch_check(s, 2u, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_MAG);
    /* The band's edges: 0.5g and 1.5g pass, just outside fails. */
    s[0] = (qmi8658_raw3_t){8192, 0, 0};
    s[1] = (qmi8658_raw3_t){24576, 0, 0};
    qmi8658_axis_init(&prev);
    CHECK_EQ(qmi8658_batch_check(s, 2u, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_OK);
    s[1] = (qmi8658_raw3_t){24577, 0, 0};
    CHECK_EQ(qmi8658_batch_check(s, 2u, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_MAG);
    s[1] = (qmi8658_raw3_t){8191, 0, 0};
    CHECK_EQ(qmi8658_batch_check(s, 2u, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_MAG);
    /* At ±16g 1g is 2048 LSB. */
    s[0] = (qmi8658_raw3_t){0, -2048, 0};
    qmi8658_axis_init(&prev);
    CHECK_EQ(qmi8658_batch_check(s, 1u, QMI8658_AFS_16G, &prev),
             QMI8658_BATCH_OK);
    CHECK_EQ(prev.axis, -2);
    /* The sign counts: Z up then Z down in one batch. */
    s[0] = (qmi8658_raw3_t){0, 0, 16384};
    s[1] = (qmi8658_raw3_t){0, 0, -16384};
    qmi8658_axis_init(&prev);
    CHECK_EQ(qmi8658_batch_check(s, 2u, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_AXIS);
    CHECK_EQ(qmi8658_batch_check(s, 0u, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_EMPTY);
    CHECK_EQ(qmi8658_batch_check(NULL, 2u, QMI8658_AFS_2G, &prev),
             QMI8658_BATCH_EMPTY);
    CHECK_EQ(qmi8658_dominant(NULL), 0);
    s[0] = (qmi8658_raw3_t){100, -100, 0};   /* a tie: the lower axis */
    CHECK_EQ(qmi8658_dominant(&s[0]), 1);
}

TEST_CASE(a_steady_turned_read_is_held_back_for_2_batches_a_real_turn_settles)
{
    uint8_t b[96];
    size_t n = 0u;
    for (int k = 0; k < 8; ++k) {
        n = put_sample(b, n, (int16_t)(3 * k), (int16_t)(-2 * k), 16384);
    }
    qmi8658_raw3_t s[16];
    qmi8658_axis_t t;
    qmi8658_axis_init(&t);
    size_t got = qmi8658_fifo_parse_acc(b, 30u, s, 16u);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &t),
             QMI8658_BATCH_OK);
    /* A steady 2-byte offset: batches 1 and 2 held back, the 3rd in a row
     * on Y settles, as a turn to the Y face does. */
    got = qmi8658_fifo_parse_acc(b + 2, 30u, s, 16u);
    for (unsigned k = 1u; k < QMI8658_AXIS_SETTLE; ++k) {
        CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &t),
                 QMI8658_BATCH_AXIS);
        CHECK_EQ(t.axis, 3);
        CHECK_EQ(t.agree, k);
    }
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &t),
             QMI8658_BATCH_OK);
    CHECK_EQ(t.axis, 2);
    CHECK_EQ(t.agree, 0u);
    /* One stray batch on the old axis, then the new again: the count
     * starts over, the axis held stays. */
    got = qmi8658_fifo_parse_acc(b, 30u, s, 16u);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &t),
             QMI8658_BATCH_AXIS);
    got = qmi8658_fifo_parse_acc(b + 2, 30u, s, 16u);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &t),
             QMI8658_BATCH_OK);
    CHECK_EQ(t.agree, 0u);
    /* A batch mixed in itself breaks a new axis's run. */
    got = qmi8658_fifo_parse_acc(b, 30u, s, 16u);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &t),
             QMI8658_BATCH_AXIS);
    CHECK_EQ(t.agree, 1u);
    s[1] = (qmi8658_raw3_t){16384, 0, 0};
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, &t),
             QMI8658_BATCH_AXIS);
    CHECK_EQ(t.agree, 0u);
    CHECK_EQ(t.axis, 2);
    /* NULL state: the batch alone. */
    got = qmi8658_fifo_parse_acc(b + 4, 30u, s, 16u);
    CHECK_EQ(qmi8658_batch_check(s, got, QMI8658_AFS_2G, NULL),
             QMI8658_BATCH_OK);
    qmi8658_axis_init(NULL);
}

TEST_CASE(samples_scale_to_g_by_range_and_temperature_to_degrees)
{
    float g[3];
    const qmi8658_raw3_t one = {16384, -16384, 8192};
    qmi8658_acc_g(&one, QMI8658_AFS_2G, g);
    CHECK_FEQ(g[0], 1.0f);
    CHECK_FEQ(g[1], -1.0f);
    CHECK_FEQ(g[2], 0.5f);
    const qmi8658_raw3_t f16 = {2048, -4096, 0};
    qmi8658_acc_g(&f16, QMI8658_AFS_16G, g);
    CHECK_FEQ(g[0], 1.0f);
    CHECK_FEQ(g[1], -2.0f);
    CHECK_FEQ(g[2], 0.0f);
    /* 256 LSB/°C, two's complement, low byte first. */
    CHECK_FEQ(qmi8658_temp_c(0x00u, 0x19u), 25.0f);
    CHECK_FEQ(qmi8658_temp_c(0x80u, 0xFFu), -0.5f);
    CHECK_FEQ(qmi8658_temp_c(0x40u, 0x00u), 0.25f);
    CHECK_FEQ(qmi8658_temp_c(0x00u, 0xD8u), -40.0f);
}

int main(void)
{
    RUN(the_registers_sit_at_table_22s_addresses);
    RUN(ctrl2_ctrl5_and_fifo_ctrl_put_each_field_in_its_bits);
    RUN(sensitivity_halves_with_each_range_step_as_table_7);
    RUN(the_angle_set_up_is_2g_250hz_9hz1_stream_with_the_fifo_last);
    RUN(the_power_down_turns_both_sensors_off_then_the_oscillator);
    RUN(fifo_status_takes_four_flags_and_a_10_bit_word_count);
    RUN(a_fifo_read_takes_whole_samples_or_none);
    RUN(the_fifo_parse_reads_whole_6_byte_samples_low_byte_first);
    RUN(the_count_taken_as_bytes_misframes_the_next_read_and_the_guard_drops_it);
    RUN(a_full_fifo_read_in_two_parts_stays_on_the_sample_frame);
    RUN(the_guard_drops_turned_split_and_gyro_samples);
    RUN(a_steady_turned_read_is_held_back_for_2_batches_a_real_turn_settles);
    RUN(a_sample_at_either_rail_is_clipped);
    RUN(samples_scale_to_g_by_range_and_temperature_to_degrees);
    return test_summary("qmi8658");
}
