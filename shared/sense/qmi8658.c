/**
 * @file
 * @brief The QMI8658 register codec and the accelerometer FIFO's parse.
 *
 * See qmi8658.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "qmi8658.h"

void qmi8658_acc_cfg_default(qmi8658_acc_cfg_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->fs = QMI8658_AFS_2G;
    cfg->odr = QMI8658_AODR_250HZ;
    cfg->lpf = QMI8658_LPF_3P63;
    cfg->lpf_on = true;
    cfg->fifo_size = QMI8658_FIFO_16;
    cfg->wtm = 5u;
}

bool qmi8658_id_ok(uint8_t id)
{
    return id == QMI8658_WHO_AM_I_VAL;
}

uint8_t qmi8658_ctrl2(qmi8658_afs_t fs, qmi8658_aodr_t odr)
{
    /* Table 26 CTRL2: aST bit 7 (0), aFS bits 6-4, aODR bits 3-0. */
    return (uint8_t)((((unsigned)fs & 0x7u) << 4) | ((unsigned)odr & 0xFu));
}

uint8_t qmi8658_ctrl5_acc(qmi8658_lpf_t mode, bool on)
{
    /* Table 26 CTRL5: aLPF_MODE bits 2-1, aLPF_EN bit 0. */
    return (uint8_t)((((unsigned)mode & 0x3u) << 1) |
                     (on ? QMI8658_CTRL5_ALPF_EN : 0u));
}

uint8_t qmi8658_fifo_ctrl(qmi8658_fifo_size_t size, qmi8658_fifo_mode_t mode)
{
    /* Table 35 FIFO_CTRL: size bits 3-2, mode bits 1-0. */
    return (uint8_t)((((unsigned)size & 0x3u) << 2) | ((unsigned)mode & 0x3u));
}

int32_t qmi8658_lsb_per_g(qmi8658_afs_t fs)
{
    return QMI8658_LSB_PER_G_2 >> ((unsigned)fs & 0x3u);
}

size_t qmi8658_setup_acc(const qmi8658_acc_cfg_t *cfg, qmi8658_wr_t *out,
                         size_t max)
{
    if (cfg == NULL || out == NULL || max < QMI8658_SETUP_WRITES) {
        return 0u;
    }
    out[0] = (qmi8658_wr_t){QMI8658_CTRL1, QMI8658_CTRL1_ADDR_AI};
    out[1] = (qmi8658_wr_t){QMI8658_CTRL2, qmi8658_ctrl2(cfg->fs, cfg->odr)};
    out[2] = (qmi8658_wr_t){QMI8658_CTRL5,
                            qmi8658_ctrl5_acc(cfg->lpf, cfg->lpf_on)};
    out[3] = (qmi8658_wr_t){QMI8658_CTRL7, QMI8658_CTRL7_AEN};
    out[4] = (qmi8658_wr_t){QMI8658_FIFO_WTM_TH, cfg->wtm};
    out[5] = (qmi8658_wr_t){QMI8658_FIFO_CTRL,
                            qmi8658_fifo_ctrl(cfg->fifo_size,
                                              QMI8658_FIFO_STREAM)};
    return QMI8658_SETUP_WRITES;
}

size_t qmi8658_power_down(qmi8658_wr_t *out, size_t max)
{
    if (out == NULL || max < QMI8658_POWER_DOWN_WRITES) {
        return 0u;
    }
    out[0] = (qmi8658_wr_t){QMI8658_CTRL7, 0u};
    out[1] = (qmi8658_wr_t){QMI8658_CTRL1, QMI8658_CTRL1_ADDR_AI
                                           | QMI8658_CTRL1_SENSOR_DISABLE};
    return QMI8658_POWER_DOWN_WRITES;
}

qmi8658_fifo_status_t qmi8658_fifo_status(uint8_t status, uint8_t cnt_lsb)
{
    qmi8658_fifo_status_t s;
    s.full = (status & QMI8658_FIFO_FULL) != 0u;
    s.wtm = (status & QMI8658_FIFO_WTM) != 0u;
    s.overflow = (status & QMI8658_FIFO_OVFLOW) != 0u;
    s.not_empty = (status & QMI8658_FIFO_NOT_EMPTY) != 0u;
    s.bytes = (uint16_t)((((unsigned)status & 0x3u) << 8) | cnt_lsb);
    return s;
}

/**
 * @brief Two bytes, low first, as a signed 16-bit value.
 *
 * @param p The low byte; the high byte follows.
 * @return The value.
 */
static int16_t le16s(const uint8_t *p)
{
    return (int16_t)(uint16_t)((unsigned)p[0] | ((unsigned)p[1] << 8));
}

size_t qmi8658_fifo_parse_acc(const uint8_t *buf, size_t len,
                              qmi8658_raw3_t *out, size_t max)
{
    if (buf == NULL || out == NULL) {
        return 0u;
    }
    size_t n = len / QMI8658_ACC_FRAME;
    if (n > max) {
        n = max;
    }
    for (size_t i = 0; i < n; ++i) {
        const uint8_t *p = buf + i * QMI8658_ACC_FRAME;
        out[i].x = le16s(p);
        out[i].y = le16s(p + 2);
        out[i].z = le16s(p + 4);
    }
    return n;
}

/**
 * @brief Is one axis at full scale?
 *
 * @param v The axis.
 * @return true at -32768 or 32767.
 */
static bool at_rail(int16_t v)
{
    return v == INT16_MIN || v == INT16_MAX;
}

bool qmi8658_clipped(const qmi8658_raw3_t *s)
{
    return s != NULL && (at_rail(s->x) || at_rail(s->y) || at_rail(s->z));
}

void qmi8658_acc_g(const qmi8658_raw3_t *s, qmi8658_afs_t fs, float g[3])
{
    const float k = 1.0f / (float)qmi8658_lsb_per_g(fs);
    g[0] = (float)s->x * k;
    g[1] = (float)s->y * k;
    g[2] = (float)s->z * k;
}

float qmi8658_temp_c(uint8_t lo, uint8_t hi)
{
    const uint8_t b[2] = {lo, hi};
    return (float)le16s(b) / (float)QMI8658_TEMP_LSB_PER_C;
}
