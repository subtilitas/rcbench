/*
 * The QMI8658's register codec and accelerometer FIFO parse
 * (shared/sense/qmi8658.c), against the register map of the datasheet
 * (QST QMI8658C Rev 0.9: Table 22 register map, Table 26 CTRL2/CTRL5/
 * CTRL7, Table 35 FIFO registers, Section 8.1 FIFO byte order, Table 7
 * sensitivity, Table 21 temperature).
 *
 * The failures this is about: a field shifted into its neighbour's bits,
 * the FIFO's 10-bit count losing its high bits or taking the reserved
 * ones, a sample read high byte first, a sign lost, a part sample taken
 * as a whole one, and a write order that enables the FIFO before the
 * accelerometer.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "qmi8658.h"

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

TEST_CASE(fifo_status_takes_four_flags_and_a_10_bit_byte_count)
{
    qmi8658_fifo_status_t s = qmi8658_fifo_status(0xF3u, 0xFFu);
    CHECK(s.full);
    CHECK(s.wtm);
    CHECK(s.overflow);
    CHECK(s.not_empty);
    CHECK_EQ(s.bytes, 1023);
    s = qmi8658_fifo_status(0x10u, 30u);
    CHECK(!s.full);
    CHECK(!s.wtm);
    CHECK(!s.overflow);
    CHECK(s.not_empty);
    CHECK_EQ(s.bytes, 30);
    /* Bits 3-2 are reserved: set, they add nothing to the count. */
    s = qmi8658_fifo_status(0x0Cu, 0x00u);
    CHECK_EQ(s.bytes, 0);
    CHECK(!s.not_empty);
    s = qmi8658_fifo_status(0x41u, 0x20u);
    CHECK(s.wtm);
    CHECK_EQ(s.bytes, 0x120);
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
    /* A count of 30 bytes from FIFO_STATUS is the 5 samples of 20ms. */
    const qmi8658_fifo_status_t st = qmi8658_fifo_status(0x10u, 30u);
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
    RUN(fifo_status_takes_four_flags_and_a_10_bit_byte_count);
    RUN(the_fifo_parse_reads_whole_6_byte_samples_low_byte_first);
    RUN(a_sample_at_either_rail_is_clipped);
    RUN(samples_scale_to_g_by_range_and_temperature_to_degrees);
    return test_summary("qmi8658");
}
