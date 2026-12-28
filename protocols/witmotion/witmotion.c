/**
 * @file
 * @brief WitMotion serial protocol: byte decoder, frame decoders and command
 *        encoder.
 *
 * See witmotion.h for the frame layout.  Every field is assembled byte by
 * byte; no struct is cast over a buffer.
 *
 * SPDX-License-Identifier: MIT
 */

#include "witmotion.h"

/** @brief Standard gravity, m/s² per g. */
#define WIT_G 9.80665f
/** @brief Full scale of a signed 16-bit word: the divisor of every unit. */
#define WIT_FULL 32768.0f
/** @brief Acceleration range, +-g. */
#define WIT_ACC_G 16.0f
/** @brief Angular rate range, +-°/s. */
#define WIT_GYRO_DPS 2000.0f
/** @brief Angle range, +-°. */
#define WIT_ANGLE_DEG 180.0f
/** @brief Magnetic field, µT per LSB. */
#define WIT_MAG_UT 0.15f
/** @brief Temperature and battery words are hundredths. */
#define WIT_HUNDREDTH 100.0f
/** @brief Highest RATE code. */
#define WIT_RATE_MAX 0x0Bu
/** @brief Highest CALSW mode. */
#define WIT_CAL_MAX 2u

/**
 * @brief Low byte of the sum of the first WIT_FRAME_LEN - 1 bytes.
 * @param b A buffer of at least WIT_FRAME_LEN - 1 bytes.
 * @return The sum modulo 256.
 */
static uint8_t frame_sum(const uint8_t *b)
{
    uint8_t sum = 0u;
    for (unsigned i = 0; i < WIT_FRAME_LEN - 1u; ++i) {
        sum = (uint8_t)(sum + b[i]);
    }
    return sum;
}

void wit_decoder_reset(wit_decoder_t *d)
{
    if (d == NULL) {
        return;
    }
    d->n = 0u;                  /* buf is written before it is read */
    d->frames = 0u;
    d->bad_sum = 0u;
    d->resyncs = 0u;
}

/**
 * @brief Drop a held frame whose sum failed and keep what follows its first
 *        byte from the next 0x55 on.
 * @param d The decoder with WIT_FRAME_LEN bytes held.
 *
 * The first byte (the sync of the dropped frame) counts in bad_sum; each
 * byte skipped before the next 0x55 counts in resyncs.  The bytes from that
 * 0x55 on stay in the buffer, so a frame that began inside the dropped one
 * is not lost.
 */
static void drop_bad_frame(wit_decoder_t *d)
{
    unsigned k = 1u;
    while (k < WIT_FRAME_LEN && d->buf[k] != WIT_SYNC) {
        ++k;
    }
    d->bad_sum++;
    d->resyncs += k - 1u;
    d->n = (uint8_t)(WIT_FRAME_LEN - k);
    for (unsigned i = 0; i < d->n; ++i) {
        d->buf[i] = d->buf[k + i];
    }
}

bool wit_decode_byte(wit_decoder_t *d, uint8_t byte, wit_frame_t *out)
{
    if (d == NULL || out == NULL) {
        return false;
    }
    if (d->n >= WIT_FRAME_LEN) {
        d->n = 0u;                      /* a state the decoder never leaves behind */
    }
    if (d->n == 0u && byte != WIT_SYNC) {
        d->resyncs++;
        return false;
    }
    d->buf[d->n++] = byte;
    if (d->n < WIT_FRAME_LEN) {
        return false;
    }
    if (frame_sum(d->buf) != d->buf[WIT_FRAME_LEN - 1u]) {
        drop_bad_frame(d);
        return false;
    }
    out->type = d->buf[1];
    for (unsigned i = 0; i < 4u; ++i) {
        out->v[i] = (int16_t)(uint16_t)((uint16_t)d->buf[2u + 2u * i]
                      | (uint16_t)((uint16_t)d->buf[3u + 2u * i] << 8));
    }
    d->n = 0u;
    d->frames++;
    return true;
}

/**
 * @brief Check a decoder's arguments.
 * @param f    The frame.
 * @param out  The decoder's result, any type.
 * @param type The type the decoder takes.
 * @return true when both are set and the frame has that type.
 */
static bool takes(const wit_frame_t *f, const void *out, wit_type_t type)
{
    return f != NULL && out != NULL && f->type == (uint8_t)type;
}

/**
 * @brief A signed word scaled to a range.
 * @param w     The word.
 * @param range The value at 32768.
 * @return @p w / 32768 x @p range.
 */
static float scaled(int16_t w, float range)
{
    return (float)w / WIT_FULL * range;
}

bool wit_decode_acc(const wit_frame_t *f, wit_acc_t *out)
{
    if (!takes(f, out, WIT_T_ACC)) {
        return false;
    }
    out->ax = scaled(f->v[0], WIT_ACC_G) * WIT_G;
    out->ay = scaled(f->v[1], WIT_ACC_G) * WIT_G;
    out->az = scaled(f->v[2], WIT_ACC_G) * WIT_G;
    out->temp_c = (float)f->v[3] / WIT_HUNDREDTH;
    return true;
}

bool wit_decode_gyro(const wit_frame_t *f, wit_gyro_t *out)
{
    if (!takes(f, out, WIT_T_GYRO)) {
        return false;
    }
    out->wx = scaled(f->v[0], WIT_GYRO_DPS);
    out->wy = scaled(f->v[1], WIT_GYRO_DPS);
    out->wz = scaled(f->v[2], WIT_GYRO_DPS);
    out->battery_v = (float)(uint16_t)f->v[3] / WIT_HUNDREDTH;
    return true;
}

bool wit_decode_angle(const wit_frame_t *f, wit_angle_t *out)
{
    if (!takes(f, out, WIT_T_ANGLE)) {
        return false;
    }
    out->roll = scaled(f->v[0], WIT_ANGLE_DEG);
    out->pitch = scaled(f->v[1], WIT_ANGLE_DEG);
    out->yaw = scaled(f->v[2], WIT_ANGLE_DEG);
    out->version = (uint16_t)f->v[3];
    return true;
}

bool wit_decode_mag(const wit_frame_t *f, wit_mag_t *out)
{
    if (!takes(f, out, WIT_T_MAG)) {
        return false;
    }
    out->mx = (float)f->v[0] * WIT_MAG_UT;
    out->my = (float)f->v[1] * WIT_MAG_UT;
    out->mz = (float)f->v[2] * WIT_MAG_UT;
    return true;
}

size_t wit_cmd(uint8_t out[WIT_CMD_LEN], uint8_t reg, uint16_t value)
{
    if (out == NULL) {
        return 0u;
    }
    out[0] = 0xFFu;
    out[1] = 0xAAu;
    out[2] = reg;
    out[3] = (uint8_t)(value & 0xFFu);
    out[4] = (uint8_t)(value >> 8);
    return WIT_CMD_LEN;
}

size_t wit_cmd_unlock(uint8_t out[WIT_CMD_LEN])
{
    if (out == NULL) {
        return 0u;
    }
    out[0] = 0xFFu;
    out[1] = 0xAAu;
    out[2] = 0x69u;
    out[3] = 0x88u;
    out[4] = 0xB5u;
    return WIT_CMD_LEN;
}

size_t wit_cmd_save(uint8_t out[WIT_CMD_LEN])
{
    return wit_cmd(out, WIT_REG_SAVE, 0u);
}

size_t wit_cmd_rate(uint8_t out[WIT_CMD_LEN], uint8_t code)
{
    if (code < WIT_RATE_0_2HZ || code > WIT_RATE_MAX) {
        return 0u;
    }
    return wit_cmd(out, WIT_REG_RATE, code);
}

size_t wit_cmd_rsw(uint8_t out[WIT_CMD_LEN], uint16_t mask)
{
    return wit_cmd(out, WIT_REG_RSW, mask);
}

uint16_t wit_rsw_bit(uint8_t type)
{
    if (type < WIT_T_TIME || type > WIT_T_TIME + 15u) {
        return 0u;
    }
    return (uint16_t)(1u << (type - WIT_T_TIME));
}

size_t wit_cmd_calsw(uint8_t out[WIT_CMD_LEN], uint8_t mode)
{
    if (mode > WIT_CAL_MAX) {
        return 0u;
    }
    return wit_cmd(out, WIT_REG_CALSW, mode);
}

size_t wit_cmd_axis6(uint8_t out[WIT_CMD_LEN], bool six)
{
    return wit_cmd(out, WIT_REG_AXIS6, six ? 1u : 0u);
}

uint16_t wit_rate_dhz(uint8_t code)
{
    static const uint16_t k_dhz[WIT_RATE_MAX] = {
        2u, 5u, 10u, 20u, 50u, 100u, 200u, 500u, 1000u, 1250u, 2000u,
    };
    if (code < WIT_RATE_0_2HZ || code > WIT_RATE_MAX) {
        return 0u;
    }
    return k_dhz[code - 1u];
}
