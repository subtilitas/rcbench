/**
 * @file
 * @brief The QST QMI8658 6-axis IMU (inertial measurement unit): its
 * register codec and the accelerometer FIFO's frame parse.
 *
 * Written from the datasheet as Waveshare serves it
 * (files.waveshare.com/wiki/common/QMI8658A.pdf: QST QMI8658C Rev 0.9,
 * 2022-01-10).  Sections and tables below are that document's.
 *
 * Address (Section 1.6): SA0 to GND gives 0x6B, SA0 to VDDIO 0x6A.  The
 * Waveshare ESP32-S3-Touch-LCD-1.85 ties SA0 to GND: 0x6B.
 *
 * Registers (Section 4.1, Table 22): WHO_AM_I 00h reads 05h (Table 25).
 * CTRL1 to CTRL9 02h to 0Ah, the FIFO's registers 13h to 17h, STATUSINT
 * 2Dh, STATUS0 2Eh, the temperature 33h-34h and the acceleration 35h-3Ah
 * (each low byte first, two's complement, Table 29), RESET 60h (write B0h,
 * Table 31).
 *
 * Accelerometer (Section 5.4, Table 26 CTRL2): aFS in bits 6-4 (±2g to
 * ±16g), aODR in bits 3-0; 16,384 LSB/g at ±2g, halving with each range
 * step (Table 7).  The low-pass filter is CTRL5 bits 2-0 (aLPF_MODE,
 * aLPF_EN); at 250Hz accelerometer-only ODR (output data rate) mode 01
 * gives 9.1Hz bandwidth (Table 11).  CTRL7 bit 0 (aEN) runs it.
 *
 * FIFO (Sections 5.5 and 8, Tables 27 and 35): FIFO_CTRL holds the mode
 * (bits 1-0: 00 bypass, 01 FIFO, 10 stream), the size (bits 3-2: 16, 32,
 * 64 or 128 samples per sensor) and FIFO_rd_mode (bit 7).  FIFO_STATUS
 * holds full, watermark, overflow and not-empty in bits 7-4, and the two
 * high bits of the sample count in bits 1-0; FIFO_SMPL_CNT holds the low 8.
 * The count is in words of 2 bytes: the QMI8658A datasheet Rev A
 * (files.waveshare.com/upload/5/5f/QMI8658A_Datasheet_Rev_A.pdf, Section
 * 8.4) gives bytes = 2 x count, and the FIFO's 1536 bytes need the factor
 * in a 10-bit count.  Table 35 of the C sheet says bytes; a read of that
 * many bytes takes half the FIFO and leaves a part sample behind, so the
 * next read starts 3 bytes into a sample.  A read (Rev A Section 8.8):
 * FIFO_SMPL_CNT and FIFO_STATUS first, CTRL9 = 05h (CTRL_CMD_REQ_FIFO),
 * wait for STATUSINT bit 7 (CmdDone), CTRL9 = 00h (the acknowledgement),
 * read FIFO_DATA for the counted bytes, then write FIFO_CTRL with
 * FIFO_rd_mode 0.  CTRL9 = 04h (CTRL_CMD_RST_FIFO, Section 5.10.6.2)
 * empties the FIFO.  Section 8.1 of the C sheet names the command 0Dh;
 * Table 33 and Section 5.9.5 give 05h, and this code takes 05h: on the
 * QMI8658A 0Dh is CTRL_CMD_CONFIGURE_PEDOMETER (Rev A Table 28).  With the
 * accelerometer alone enabled one sample is 6 bytes: AX_L AX_H AY_L AY_H
 * AZ_L AZ_H (Section 8.1).
 *
 * Temperature (Section 3.8, Table 21): 16 bits, 256 LSB/°C.
 *
 * This code writes nothing by itself: qmi8658_setup_acc() lists the writes
 * and the caller sends them.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define QMI8658_ADDR_SA0_LOW  0x6Bu  /**< SA0 to GND (the 1.85 board) */
#define QMI8658_ADDR_SA0_HIGH 0x6Au  /**< SA0 to VDDIO */
#define QMI8658_WHO_AM_I_VAL  0x05u  /**< WHO_AM_I's value, Table 25 */
#define QMI8658_RESET_VAL     0xB0u  /**< the soft reset, Table 31 */

/** @brief Registers, Table 22. */
enum {
    QMI8658_WHO_AM_I    = 0x00,  /**< device identifier, reads 05h */
    QMI8658_REVISION_ID = 0x01,  /**< device revision */
    QMI8658_CTRL1       = 0x02,  /**< serial interface and sensor enable */
    QMI8658_CTRL2       = 0x03,  /**< accelerometer range and ODR */
    QMI8658_CTRL3       = 0x04,  /**< gyroscope range and ODR */
    QMI8658_CTRL5       = 0x06,  /**< low-pass filters */
    QMI8658_CTRL7       = 0x08,  /**< sensor enables */
    QMI8658_CTRL8       = 0x09,  /**< motion detection control */
    QMI8658_CTRL9       = 0x0A,  /**< host commands */
    QMI8658_FIFO_WTM_TH = 0x13,  /**< watermark, in ODRs */
    QMI8658_FIFO_CTRL   = 0x14,  /**< FIFO mode, size, read mode */
    QMI8658_FIFO_SMPL_CNT = 0x15, /**< sample count, low 8 bits */
    QMI8658_FIFO_STATUS = 0x16,  /**< FIFO flags, count's high 2 bits */
    QMI8658_FIFO_DATA   = 0x17,  /**< FIFO output */
    QMI8658_STATUSINT   = 0x2D,  /**< CmdDone in bit 7 */
    QMI8658_STATUS0     = 0x2E,  /**< data available */
    QMI8658_TEMP_L      = 0x33,  /**< temperature, low byte */
    QMI8658_AX_L        = 0x35,  /**< acceleration X, low byte */
    QMI8658_RESET       = 0x60,  /**< soft reset */
};

/** @name CTRL1 bits (Table 26) */
/**@{*/
#define QMI8658_CTRL1_ADDR_AI 0x40u  /**< register address auto increment */
#define QMI8658_CTRL1_BE      0x20u  /**< big endian reads (set at reset) */
#define QMI8658_CTRL1_SENSOR_DISABLE 0x01u /**< the 2MHz oscillator off */
/**@}*/

/** @name CTRL5 bits (Table 26) */
/**@{*/
#define QMI8658_CTRL5_ALPF_EN 0x01u  /**< accelerometer low-pass filter on */
/**@}*/

/** @name CTRL7 bits (Table 26) */
/**@{*/
#define QMI8658_CTRL7_AEN 0x01u  /**< accelerometer on */
#define QMI8658_CTRL7_GEN 0x02u  /**< gyroscope on */
/**@}*/

/** @name FIFO_CTRL and FIFO_STATUS bits (Table 35) */
/**@{*/
#define QMI8658_FIFO_RD_MODE   0x80u  /**< FIFO_CTRL: read via FIFO_DATA */
#define QMI8658_FIFO_FULL      0x80u  /**< FIFO_STATUS: full */
#define QMI8658_FIFO_WTM       0x40u  /**< FIFO_STATUS: watermark hit */
#define QMI8658_FIFO_OVFLOW    0x20u  /**< FIFO_STATUS: overflow happened */
#define QMI8658_FIFO_NOT_EMPTY 0x10u  /**< FIFO_STATUS: not empty */
/**@}*/

#define QMI8658_STATUSINT_CMDDONE 0x80u  /**< CTRL9 command done */
#define QMI8658_CMD_RST_FIFO      0x04u  /**< CTRL9: reset the FIFO, Table 33 */
#define QMI8658_CMD_REQ_FIFO      0x05u  /**< CTRL9: request FIFO data */

#define QMI8658_ACC_FRAME   6u     /**< bytes per accelerometer-only sample */
#define QMI8658_LSB_PER_G_2 16384  /**< LSB/g at ±2g, Table 7 */
#define QMI8658_TEMP_LSB_PER_C 256 /**< LSB/°C, Table 21 */

/** @brief Accelerometer full scale, CTRL2 aFS (Table 26). */
typedef enum {
    QMI8658_AFS_2G  = 0,  /**< ±2g, 16,384 LSB/g */
    QMI8658_AFS_4G  = 1,  /**< ±4g, 8,192 LSB/g */
    QMI8658_AFS_8G  = 2,  /**< ±8g, 4,096 LSB/g */
    QMI8658_AFS_16G = 3,  /**< ±16g, 2,048 LSB/g */
} qmi8658_afs_t;

/** @brief Accelerometer-only ODR, CTRL2 aODR (Table 26). */
typedef enum {
    QMI8658_AODR_1000HZ  = 0x3,  /**< 1000Hz, high resolution */
    QMI8658_AODR_500HZ   = 0x4,  /**< 500Hz */
    QMI8658_AODR_250HZ   = 0x5,  /**< 250Hz */
    QMI8658_AODR_125HZ   = 0x6,  /**< 125Hz */
    QMI8658_AODR_62HZ5   = 0x7,  /**< 62.5Hz */
    QMI8658_AODR_31HZ25  = 0x8,  /**< 31.25Hz */
    QMI8658_AODR_LP128HZ = 0xC,  /**< 128Hz, low power */
    QMI8658_AODR_LP21HZ  = 0xD,  /**< 21Hz, low power */
    QMI8658_AODR_LP11HZ  = 0xE,  /**< 11Hz, low power */
    QMI8658_AODR_LP3HZ   = 0xF,  /**< 3Hz, low power */
} qmi8658_aodr_t;

/** @brief Low-pass filter bandwidth, CTRL5 aLPF_MODE (Table 26). */
typedef enum {
    QMI8658_LPF_2P66 = 0,  /**< 2.66% of ODR */
    QMI8658_LPF_3P63 = 1,  /**< 3.63% of ODR: 9.1Hz at 250Hz */
    QMI8658_LPF_5P39 = 2,  /**< 5.39% of ODR */
    QMI8658_LPF_13P37 = 3, /**< 13.37% of ODR */
} qmi8658_lpf_t;

/** @brief FIFO mode, FIFO_CTRL bits 1-0 (Table 35). */
typedef enum {
    QMI8658_FIFO_BYPASS = 0,  /**< FIFO off */
    QMI8658_FIFO_FIFO   = 1,  /**< fills, stops when full */
    QMI8658_FIFO_STREAM = 2,  /**< circular: the oldest goes when full */
} qmi8658_fifo_mode_t;

/** @brief FIFO size, FIFO_CTRL bits 3-2 (Table 35): samples per sensor. */
typedef enum {
    QMI8658_FIFO_16  = 0,  /**< 16 samples */
    QMI8658_FIFO_32  = 1,  /**< 32 samples */
    QMI8658_FIFO_64  = 2,  /**< 64 samples */
    QMI8658_FIFO_128 = 3,  /**< 128 samples */
} qmi8658_fifo_size_t;

/** @brief FIFO_STATUS and FIFO_SMPL_CNT decoded. */
typedef struct {
    bool     full;       /**< the FIFO is full */
    bool     wtm;        /**< the watermark is hit */
    bool     overflow;   /**< a sample was lost to a full FIFO */
    bool     not_empty;  /**< the FIFO holds data */
    uint16_t words;      /**< the 10-bit count, words of 2 bytes */
    uint16_t bytes;      /**< the content, 2 x words: 0 to 2046 bytes */
} qmi8658_fifo_status_t;

/** @brief The guard's verdict on one batch of samples. */
typedef enum {
    QMI8658_BATCH_OK = 0,  /**< whole accelerometer samples, it seems */
    QMI8658_BATCH_EMPTY,   /**< no samples */
    QMI8658_BATCH_MAG,     /**< a sample's |g| outside 0.5g to 1.5g */
    QMI8658_BATCH_AXIS,    /**< the dominant axis differs in the batch,
                                or from the axis held and not yet settled */
} qmi8658_batch_t;

/** @brief One accelerometer sample as the part gives it, in LSB. */
typedef struct {
    int16_t x;  /**< X axis */
    int16_t y;  /**< Y axis */
    int16_t z;  /**< Z axis */
} qmi8658_raw3_t;

/** @brief One register write of a set-up. */
typedef struct {
    uint8_t reg;  /**< the register */
    uint8_t val;  /**< its value */
} qmi8658_wr_t;

/** @brief The ANGLE role's accelerometer set-up (PLAN B.5). */
typedef struct {
    qmi8658_afs_t       fs;        /**< full scale */
    qmi8658_aodr_t      odr;       /**< output data rate */
    qmi8658_lpf_t       lpf;       /**< low-pass mode */
    bool                lpf_on;    /**< low-pass filter on */
    qmi8658_fifo_size_t fifo_size; /**< FIFO size */
    uint8_t             wtm;       /**< watermark, samples */
} qmi8658_acc_cfg_t;

#define QMI8658_SETUP_WRITES 6u  /**< writes in qmi8658_setup_acc() */
#define QMI8658_POWER_DOWN_WRITES 2u /**< writes in qmi8658_power_down() */

/**
 * @brief The ANGLE role's set-up: ±2g, 250Hz, low-pass mode 01 (9.1Hz),
 * 16-sample stream FIFO, watermark 5 samples.
 *
 * @param cfg Receives the values.
 */
void qmi8658_acc_cfg_default(qmi8658_acc_cfg_t *cfg);

/**
 * @brief Is @p id the part's WHO_AM_I value?
 *
 * @param id WHO_AM_I as read.
 * @return true for 05h.
 */
bool qmi8658_id_ok(uint8_t id);

/**
 * @brief CTRL2 for a range and a rate; self test off.
 *
 * @param fs The full scale.  @param odr The rate.
 * @return The register value.
 */
uint8_t qmi8658_ctrl2(qmi8658_afs_t fs, qmi8658_aodr_t odr);

/**
 * @brief CTRL5's accelerometer half; the gyroscope's filter stays off.
 *
 * @param mode The bandwidth.  @param on The filter on.
 * @return The register value.
 */
uint8_t qmi8658_ctrl5_acc(qmi8658_lpf_t mode, bool on);

/**
 * @brief FIFO_CTRL for a size and a mode, FIFO_rd_mode 0.
 *
 * @param size The size.  @param mode The mode.
 * @return The register value.
 */
uint8_t qmi8658_fifo_ctrl(qmi8658_fifo_size_t size, qmi8658_fifo_mode_t mode);

/**
 * @brief LSB per g at a full scale (Table 7).
 *
 * @param fs The full scale.
 * @return 16384, 8192, 4096 or 2048.
 */
int32_t qmi8658_lsb_per_g(qmi8658_afs_t fs);

/**
 * @brief The writes that set the accelerometer up, in their order: CTRL1
 * (auto increment, little endian, as Section 8.1's byte order), CTRL2,
 * CTRL5, CTRL7 (accelerometer alone), FIFO_WTM_TH, FIFO_CTRL (stream).
 *
 * @param cfg The set-up.
 * @param out Receives the writes.
 * @param max Room in @p out.
 * @return QMI8658_SETUP_WRITES; 0 when @p cfg or @p out is NULL or
 *         @p max is short.
 */
size_t qmi8658_setup_acc(const qmi8658_acc_cfg_t *cfg, qmi8658_wr_t *out,
                         size_t max);

/**
 * @brief The writes that power the part down, in their order: CTRL7 0
 * (accelerometer and gyroscope off), then CTRL1 with sensorDisable (the
 * internal 2MHz oscillator off), the interface's auto increment and little
 * endian kept.  The part answers on I2C afterwards; a soft reset or a
 * power cycle brings it back.
 *
 * @param out Receives the writes.
 * @param max Room in @p out.
 * @return QMI8658_POWER_DOWN_WRITES; 0 when @p out is NULL or @p max is
 *         short.
 */
size_t qmi8658_power_down(qmi8658_wr_t *out, size_t max);

/**
 * @brief FIFO_STATUS and FIFO_SMPL_CNT decoded (Table 35).
 *
 * @param status FIFO_STATUS.  @param cnt_lsb FIFO_SMPL_CNT.
 * @return The flags, the count in words and the content in bytes
 *         (2 x words, Rev A Section 8.4).
 */
qmi8658_fifo_status_t qmi8658_fifo_status(uint8_t status, uint8_t cnt_lsb);

/**
 * @brief The bytes to read from FIFO_DATA: whole 6-byte samples only, so
 * what stays in the FIFO starts on a sample.
 *
 * @param bytes The content, qmi8658_fifo_status_t.bytes.
 * @param room  The buffer, bytes.
 * @return The whole samples of min(@p bytes, @p room) in bytes; 0 when
 *         @p bytes is not a multiple of 6 (the framing is in doubt: the
 *         caller resets the FIFO and drops the batch).
 */
size_t qmi8658_fifo_read_len(uint16_t bytes, size_t room);

/**
 * @brief The axis that carries most of a sample, with its sign.
 *
 * @param s The sample.
 * @return +1/-1 for X, +2/-2 for Y, +3/-3 for Z (ties go to the lower
 *         axis); 0 when @p s is NULL.
 */
int8_t qmi8658_dominant(const qmi8658_raw3_t *s);

/** @brief Batches in a row on a new dominant axis before it holds. */
#define QMI8658_AXIS_SETTLE 3u

/** @brief The dominant axis qmi8658_batch_check() holds. */
typedef struct {
    int8_t  axis;   /**< the axis held, qmi8658_dominant(); 0 for none */
    int8_t  cand;   /**< a new axis batches agree on; 0 for none */
    uint8_t agree;  /**< batches in a row on @c cand */
} qmi8658_axis_t;

/**
 * @brief No axis held.
 *
 * @param t The state; NULL does nothing.
 */
void qmi8658_axis_init(qmi8658_axis_t *t);

/**
 * @brief The guard on one batch before it feeds a calibration.  It fails
 * a batch with a sample's |g| outside 0.5g to 1.5g, a batch whose samples
 * differ in their dominant axis (qmi8658_dominant()), and a batch on
 * another dominant axis than the one held until QMI8658_AXIS_SETTLE
 * batches in a row agree on the new one (the node turned to another
 * face).  On a still part this catches a read 1 or 3 bytes into a sample
 * (a high byte paired with the next axis's low byte: |g| leaves the band)
 * and the first 2 batches read 2 or 4 bytes in (the axes turned); a
 * turned read that lasts passes from its third batch on, as a real turn
 * does.
 *
 * @param s  The samples.
 * @param n  Their number.
 * @param fs Their full scale.
 * @param t  The axis held, updated; NULL checks the batch alone.
 * @return The verdict.
 */
qmi8658_batch_t qmi8658_batch_check(const qmi8658_raw3_t *s, size_t n,
                                    qmi8658_afs_t fs, qmi8658_axis_t *t);

/**
 * @brief Whole accelerometer-only samples in a FIFO read (Section 8.1):
 * 6 bytes each, low byte first.  Bytes after the last whole sample are
 * left out.
 *
 * @param buf The bytes from FIFO_DATA.
 * @param len Their number.
 * @param out Receives the samples.
 * @param max Room in @p out.
 * @return The samples written: len / 6, at most @p max; 0 when @p buf or
 *         @p out is NULL.
 */
size_t qmi8658_fifo_parse_acc(const uint8_t *buf, size_t len,
                              qmi8658_raw3_t *out, size_t max);

/**
 * @brief Does a sample touch full scale on any axis?
 *
 * @param s The sample.
 * @return true when an axis reads -32768 or 32767.
 */
bool qmi8658_clipped(const qmi8658_raw3_t *s);

/**
 * @brief A sample in g.
 *
 * @param s The sample.  @param fs The full scale it was taken at.
 * @param g Receives X, Y, Z in g.
 */
void qmi8658_acc_g(const qmi8658_raw3_t *s, qmi8658_afs_t fs, float g[3]);

/**
 * @brief TEMP_L and TEMP_H in °C (Table 21: 256 LSB/°C).
 *
 * @param lo TEMP_L.  @param hi TEMP_H.
 * @return The die temperature.
 */
float qmi8658_temp_c(uint8_t lo, uint8_t hi);

#ifdef __cplusplus
}
#endif
