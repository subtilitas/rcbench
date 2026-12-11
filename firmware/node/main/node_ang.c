/**
 * @file node_ang.c
 * @brief The angle role on the Waveshare ESP32-S3-Touch-LCD-1.85 and the
 *        Waveshare ESP32-C6-Touch-LCD-1.47 (node.h): the QMI8658's accelerometer, one frame every 20ms on
 *        STREAM (RCNODE_T_ANG), the screen zero, and the calibration in
 *        NVS.  The decisions are node_ang_policy.c's.
 *
 * The `ang` task owns the main I2C bus on the 1.85 (IO11, IO10; the power
 * role is not running); on the C6-1.47 it shares the board's one bus
 * (GPIO18, GPIO19, node_board_i2c()) with the touch controller.  The
 * QMI8658 answers at 0x6B on both.  Set-up: soft reset, 20ms,
 * WHO_AM_I (05h), the writes of qmi8658_setup_acc() (±2g, 250Hz, low-pass
 * mode 01 = 9.1Hz, 16-sample stream FIFO), each read back.  A part that
 * does not answer, answers another ID or refuses a write is tried again
 * every 1s.
 *
 * Every 20ms: the FIFO read (FIFO_SMPL_CNT and FIFO_STATUS, a count in
 * words of 2 bytes; the CTRL9 command, CmdDone in STATUSINT bit 7, CTRL9 =
 * 00h as the acknowledgement; whole 6-byte samples from FIFO_DATA;
 * FIFO_CTRL back to rd_mode 0), about 5 samples at 250Hz.  A count that
 * is not whole samples resets the FIFO (CTRL9 04h) and the frame takes
 * one register read.  The command is 05h; nang_rd_result() moves to one
 * register read a frame when CmdDone does not come in 5 reads, and the
 * console log names the way that answers ("FIFO read: CTRL9 0x05
 * answers").  0Dh is CTRL_CMD_CONFIGURE_PEDOMETER on the QMI8658A and is
 * never sent.  The first FIFO count is logged once as well.  A frame whose FIFO read fails takes one
 * register read instead.  The samples' mean, calibrated, gives both
 * angles (hinge_frame()); the frame goes on STREAM.  A batch feeds a
 * calibration's face only when qmi8658_batch_check() passes it (every
 * sample's |g| 0.5g to 1.5g, one dominant axis in the batch and the one
 * held, a new one after 3 batches in a row); the console line counts the
 * others ("cal drops").
 * `ang raw` prints the next 20 batches as read.  Each sample is
 * turned from the chip's axes into the node frame first (the board
 * header's NC_IMU_AXIS_*, node_ang_policy.h): the identity on the 1.85, a
 * 90° turn about Z on the C6-1.47.  The board's NC_ANG_SIGN then sets the
 * angles' sign for its mount (-1 on the C6-1.47 in its clip) before
 * ZERO, STREAM and the face.  The die temperature
 * is read once a second and feeds the warm-up (nang_warm_add()): while it
 * blocks, the frames carry RCNODE_ANF_WARMING and the rate, the face shows
 * WARMING UP and both ZEROs are refused.
 *
 * The calibration (acc_cal.h), NODE AXIS, LENGTH and ARC SCALE live in
 * NVS namespace "ang", keys "cal" (node_ang_policy.h's record of
 * NANG_CAL_LEN bytes), "axis", "len" and "arc".  The round SETUP's
 * CALIBRATE (node_rface.h) and the console's `ang` take the 6 faces one at
 * a time and solve; a face needs samples through its whole 2s
 * (node_ang_policy.h).  ZERO and the face take only a frame of the last
 * 100ms: a sensor that stopped shows "--" and refuses ZERO.
 *
 * LENGTH: the linked panel's (RCNODE_OP_LENGTH) is in force from its
 * write to the link's end, kept in RAM only; otherwise the node's own.
 *
 * A central sets NODE AXIS, ARC SCALE and the node's own LENGTH
 * (RCNODE_OP_AXIS, _ARC, _OWNLEN, kept in NVS as SETUP keeps them) and
 * runs CALIBRATE (RCNODE_OP_CAL, node_ang_rcal.h).  The first of these
 * writes on a link turns RCNODE_T_ANG_SET on: at once, on each change and
 * every 200ms while a face is gathered, until the link ends.  The link's
 * end cancels a remote session.  One of the node's screen, its console and
 * the central gathers at a time.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_HAS_ANG

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/i2c_master.h"
#include "esp_console.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "nc_console.h"
#include "nc_nvs.h"
#include "node_ang_policy.h"
#include "node_ang_rcal.h"
#include "qmi8658.h"

_Static_assert(NAF_AXIS_X == (unsigned)HINGE_AXIS_X
               && NAF_AXIS_Y == (unsigned)HINGE_AXIS_Y,
               "the faces' axes are the maths' axes");
_Static_assert((int)NAF_ZERO_TAKEN == (int)NANG_ZERO_TAKEN
               && (int)NAF_ZERO_LINKED == (int)NANG_ZERO_LINKED
               && (int)NAF_ZERO_NO_FRAME == (int)NANG_ZERO_NO_FRAME
               && (int)NAF_ZERO_WARMING == (int)NANG_ZERO_WARMING,
               "the faces' ZERO answers are the policy's");

_Static_assert(RCNODE_AXIS_X == NAF_AXIS_X && RCNODE_AXIS_Y == NAF_AXIS_Y,
               "the link's axes are the faces' axes");
_Static_assert(RCNODE_FACE_XP == (unsigned)ACC_CAL_X_UP
               && RCNODE_FACE_ZN == (unsigned)ACC_CAL_Z_DN,
               "the link's faces are the calibration's");

_Static_assert(NANG_AXES_DET(NC_IMU_AXIS_X, NC_IMU_AXIS_Y, NC_IMU_AXIS_Z)
               == 1, "the board's IMU axis map is a proper rotation");
_Static_assert(NC_ANG_SIGN == 1 || NC_ANG_SIGN == -1,
               "the board's angle sign is +1 or -1");

/** @brief The edge that is up with node +Y up, and with +Y down, seen
 *         from the screen as the board reads it (NC_CAL_EDGE_SWAP). @{ */
#if NC_CAL_EDGE_SWAP
#define EDGE_Y_UP   "left"  /**< +Y up */
#define EDGE_Y_DOWN "right" /**< +Y down */
#else
#define EDGE_Y_UP   "right" /**< +Y up */
#define EDGE_Y_DOWN "left"  /**< +Y down */
#endif
/** @} */

/** @brief The log's tag. */
static const char *TAG = "ang";

/** @brief The QMI8658's axes as the node frame's (the board header). */
static const int k_axes[3] = { NC_IMU_AXIS_X, NC_IMU_AXIS_Y,
                                  NC_IMU_AXIS_Z };

/** @brief The bus clock, Hz. */
#define BUS_HZ 400000u
/** @brief One transaction's timeout, ms. */
#define BUS_TIMEOUT_MS 10
/** @brief CmdDone polls, 200µs apart: 2ms at most. @{ */
#define DONE_POLLS   10u  /**< polls */
#define DONE_POLL_US 200u /**< µs between them */
/** @} */
/** @brief Frames between two set-up tries of a part that is not online:
 *         1s. */
#define RETRY_FRAMES 50u
/** @brief Frames between two temperature reads: 1s. */
#define TEMP_FRAMES 50u
/** @brief The most samples one FIFO read takes: the FIFO's 16. */
#define FIFO_MAX 16u
/** @brief The batches `ang raw` prints. */
#define RAW_BATCHES 20u
/** @brief `ang raw`'s wait for them: 20 frames of 20ms and room, ms. */
#define RAW_WAIT_MS 2000u
/** @brief The task's stack, bytes. */
#define TASK_STACK 4096u
/** @brief The console's face gathering: polls 200ms apart, 10s at most.
 *  @{ */
#define FACE_POLL_MS 200u /**< ms between polls */
#define FACE_POLLS   50u  /**< polls */
/** @} */

/** @brief NVS records. @{ */
static const ncore_rec_t k_rec_cal = { "ang", "cal", NCORE_REC_BLOB,
                                       NANG_CAL_LEN };   /**< calibration */
static const ncore_rec_t k_rec_axis = { "ang", "axis", NCORE_REC_U8, 0u };
                                                      /**< NODE AXIS */
static const ncore_rec_t k_rec_len = { "ang", "len", NCORE_REC_U16, 0u };
                                                      /**< LENGTH, mm */
static const ncore_rec_t k_rec_arc = { "ang", "arc", NCORE_REC_U8, 0u };
                                                      /**< ARC SCALE, ° */
/** @} */

static i2c_master_bus_handle_t s_bus;  /**< the main I2C bus */
static i2c_master_dev_handle_t s_imu;  /**< the QMI8658 */
static qmi8658_acc_cfg_t s_acfg;       /**< its set-up */
static nang_rd_t   s_rd;               /**< which FIFO read answers */
static bool        s_count_logged;     /**< the first count is logged */
static qmi8658_axis_t s_dom;           /**< the dominant axis held */

/** @brief The frame's read, for `ang raw`; the `ang` task's own. */
static struct {
    uint8_t  cnt;     /**< FIFO_SMPL_CNT */
    uint8_t  status;  /**< FIFO_STATUS */
    uint16_t bytes;   /**< bytes read from FIFO_DATA */
    bool     reset;   /**< the count was not whole samples: FIFO reset */
    bool     regs;    /**< the sample came from the registers */
} s_batch;

/** @brief One batch as `ang raw` prints it. */
typedef struct {
    uint8_t  cnt;      /**< FIFO_SMPL_CNT */
    uint8_t  status;   /**< FIFO_STATUS */
    uint16_t bytes;    /**< bytes read from FIFO_DATA */
    bool     reset;    /**< the FIFO was reset */
    bool     regs;     /**< a register read */
    uint8_t  verdict;  /**< qmi8658_batch_t */
    uint8_t  n;        /**< samples */
    qmi8658_raw3_t s[FIFO_MAX]; /**< the samples */
} raw_rec_t;

/** @brief Guards everything below: the `ang` task writes, the `node`
 *         task, the console and the face read. */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t     s_sensor = RCNODE_SENSOR_UNPROBED; /**< rcnode_sensor_t */
static uint16_t    s_errors;    /**< failed bus transactions */
static uint16_t    s_resets;    /**< set-ups after the first */
static uint8_t     s_fails;     /**< failed frames in a row */
static hinge_t     s_last;      /**< the last frame */
static bool        s_have;      /**< s_last holds a frame */
static uint32_t    s_last_ms;   /**< its time, ms */
static uint8_t     s_n;         /**< its samples */
static float       s_temp = NAN; /**< the die temperature, °C */
static bool        s_halt;      /**< the off asks the `ang` task to stop */
static bool        s_halted;    /**< the `ang` task stopped off the bus */
static nang_zero_t s_zero;      /**< the screen zero */
static nang_warm_t s_warm;      /**< the warm-up after power-up */
static nrc_t       s_rcal;      /**< the remote CALIBRATE */
static bool        s_rep_on;    /**< RCNODE_T_ANG_SET goes on this link */
static bool        s_rep_due;   /**< one is owed now */
static acc_cal_t   s_cal;       /**< the calibration in force */
static uint8_t     s_axis = HINGE_AXIS_X; /**< NODE AXIS */
static nang_cal_t  s_gather;    /**< the calibration's faces */
static uint16_t    s_len;       /**< LENGTH, the node's own, mm */
static uint8_t     s_arc = NAF_ARC_DEFAULT; /**< ARC SCALE, ° */
static uint16_t    s_plen;      /**< the linked panel's LENGTH, mm */
static bool        s_plen_set;  /**< s_plen holds: the panel wrote it */
static bool        s_cal_taken; /**< the round CALIBRATE's face is taken */
/** @brief The owner of s_gather, one at a time, under s_mux: the round
 *         CALIBRATE from its first step to its end, or the console's
 *         `ang cal face` while it gathers. @{ */
static bool        s_cal_gui;
static bool        s_cal_con;  /**< the console's `ang cal face` */
/** @} */
static uint16_t    s_cal_mg;    /**< its mean's |g|, mg */
static uint32_t    s_cal_drops; /**< batches kept from a gathering by
                                     qmi8658_batch_check() */
static uint32_t    s_fifo_resets; /**< FIFO resets for a count that was
                                       not whole samples */
static raw_rec_t   s_raw[RAW_BATCHES]; /**< `ang raw`'s batches */
static uint8_t     s_raw_have;  /**< batches in s_raw */
static bool        s_raw_on;    /**< `ang raw` gathers */

/* ------------------------------------------------------------- the bus */

/**
 * @brief Read registers.
 * @param reg the first
 * @param buf receives them
 * @param n   how many
 * @return true when the part acknowledged
 */
static bool rd(uint8_t reg, uint8_t *buf, size_t n)
{
    const bool ok = s_imu != NULL
        && i2c_master_transmit_receive(s_imu, &reg, 1, buf, n,
                                       BUS_TIMEOUT_MS) == ESP_OK;
    if (!ok) {
        ++s_errors;
    }
    return ok;
}

/**
 * @brief Write one register.
 * @param reg the register
 * @param val its value
 * @return true when the part acknowledged
 */
static bool wr(uint8_t reg, uint8_t val)
{
    const uint8_t b[2] = { reg, val };
    const bool ok = s_imu != NULL
        && i2c_master_transmit(s_imu, b, sizeof b, BUS_TIMEOUT_MS) == ESP_OK;
    if (!ok) {
        ++s_errors;
    }
    return ok;
}

/** @brief The bus and the part's handle.  @return true when both exist. */
static bool bus_up(void)
{
    if (s_imu != NULL) {
        return true;
    }
#if NC_I2C_SHARED
    s_bus = node_board_i2c();
    if (s_bus == NULL) {
        return false;
    }
#else
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = -1;
    bc.sda_io_num = NC_PIN_SDA;
    bc.scl_io_num = NC_PIN_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    if (s_bus == NULL && i2c_new_master_bus(&bc, &s_bus) != ESP_OK) {
        s_bus = NULL;
        return false;
    }
#endif
    i2c_device_config_t dc;
    memset(&dc, 0, sizeof dc);
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = NC_IMU_ADDR;
    dc.scl_speed_hz = BUS_HZ;
    if (i2c_master_bus_add_device(s_bus, &dc, &s_imu) != ESP_OK) {
        s_imu = NULL;
        return false;
    }
    return true;
}

/**
 * @brief Reset and set up the accelerometer.
 * @return RCNODE_SENSOR_ONLINE, or why not
 */
static uint8_t setup(void)
{
    if (!bus_up()) {
        return RCNODE_SENSOR_ABSENT;
    }
    (void)wr(QMI8658_RESET, QMI8658_RESET_VAL);
    vTaskDelay(pdMS_TO_TICKS(20));
    uint8_t id = 0u;
    const bool answered = rd(QMI8658_WHO_AM_I, &id, 1u);
    const uint8_t st = nang_sensor_id(answered, id);
    if (st != RCNODE_SENSOR_ONLINE) {
        return st;
    }
    qmi8658_wr_t w[QMI8658_SETUP_WRITES];
    const size_t n = qmi8658_setup_acc(&s_acfg, w, QMI8658_SETUP_WRITES);
    for (size_t k = 0u; k < n; ++k) {
        uint8_t back = 0u;
        if (!wr(w[k].reg, w[k].val) || !rd(w[k].reg, &back, 1u)
            || back != w[k].val) {
            ESP_LOGW(TAG, "QMI8658 0x%02X: wrote 0x%02X, reads 0x%02X",
                     (unsigned)w[k].reg, (unsigned)w[k].val, (unsigned)back);
            return RCNODE_SENSOR_REFUSED;
        }
    }
    nang_rd_init(&s_rd);
    qmi8658_axis_init(&s_dom);
    s_count_logged = false;
    ESP_LOGI(TAG, "QMI8658 at 0x%02X: ±2g, 250Hz, 9.1Hz low-pass, FIFO",
             (unsigned)NC_IMU_ADDR);
    return RCNODE_SENSOR_ONLINE;
}

/* --------------------------------------------------------- the samples */

/**
 * @brief One sample from the acceleration registers.
 * @param s receives it
 * @return 1, or 0 when the read failed
 */
static size_t read_regs(qmi8658_raw3_t *s)
{
    uint8_t b[QMI8658_ACC_FRAME];
    if (!rd(QMI8658_AX_L, b, sizeof b)) {
        return 0u;
    }
    return qmi8658_fifo_parse_acc(b, sizeof b, s, 1u);
}

/**
 * @brief Log a change of the FIFO read's way.
 * @param cmd the command the read sent
 */
static void log_rd(uint8_t cmd)
{
    if (s_rd.settled) {
        ESP_LOGI(TAG, "FIFO read: CTRL9 0x%02X answers", (unsigned)cmd);
    } else {
        ESP_LOGW(TAG, "FIFO read: no CmdDone for CTRL9 0x05 in %u reads:"
                 " the registers once a frame", NANG_RD_TRIES);
    }
}

/**
 * @brief Is CmdDone (STATUSINT bit 7) set?
 * @return true when the read answered and the bit is set
 */
static bool cmd_done(void)
{
    uint8_t si = 0u;
    return rd(QMI8658_STATUSINT, &si, 1u)
           && (si & QMI8658_STATUSINT_CMDDONE) != 0u;
}

/**
 * @brief One CTRL9 command (Rev A Section 5.10.1).  A CmdDone still set
 *        from a command before (one that came after its 2ms) is
 *        acknowledged first, so this command's CmdDone is its own; then
 *        the write, CmdDone in STATUSINT bit 7 polled for 2ms, CTRL9 =
 *        00h as the acknowledgement.
 * @param cmd the command
 * @return true when CmdDone came
 */
static bool ctrl9(uint8_t cmd)
{
    if (cmd_done()) {
        (void)wr(QMI8658_CTRL9, 0x00u);   /* a late CmdDone's ack */
        if (cmd_done()) {
            return false;   /* it stays: this command's would not show */
        }
    }
    bool done = false;
    if (wr(QMI8658_CTRL9, cmd)) {
        for (unsigned k = 0u; k < DONE_POLLS && !done; ++k) {
            esp_rom_delay_us(DONE_POLL_US);
            done = cmd_done();
        }
    }
    if (done) {
        (void)wr(QMI8658_CTRL9, 0x00u);   /* the acknowledgement */
    }
    return done;
}

/**
 * @brief The FIFO's samples (Rev A Section 8.8): the count first, the
 *        CTRL9 command in force, whole samples from FIFO_DATA, FIFO_CTRL
 *        back to rd_mode 0.  A count that is not whole samples empties
 *        the FIFO (CTRL_CMD_RST_FIFO) and gives none.
 * @param s   receives them
 * @param max room in @p s
 * @return the samples; 0 when the FIFO is empty, the count is in doubt,
 *         a read failed or CmdDone did not come
 */
static size_t read_fifo(qmi8658_raw3_t *s, size_t max)
{
    uint8_t c[2];
    if (!rd(QMI8658_FIFO_SMPL_CNT, c, sizeof c)) {
        return 0u;
    }
    const qmi8658_fifo_status_t fs = qmi8658_fifo_status(c[1], c[0]);
    s_batch.cnt = c[0];
    s_batch.status = c[1];
    if (!s_count_logged) {
        s_count_logged = true;
        ESP_LOGI(TAG, "FIFO read: %u words counted, status 0x%02X",
                 (unsigned)fs.words, (unsigned)c[1]);
    }
    uint8_t b[FIFO_MAX * QMI8658_ACC_FRAME];
    const size_t room = max * QMI8658_ACC_FRAME < sizeof b
                        ? max * QMI8658_ACC_FRAME : sizeof b;
    const size_t bytes = qmi8658_fifo_read_len(fs.bytes, room);
    if (bytes == 0u) {
        if (fs.bytes != 0u) {   /* not whole samples: start clean */
            s_batch.reset = true;
            ++s_fifo_resets;
            (void)ctrl9(QMI8658_CMD_RST_FIFO);
            (void)wr(QMI8658_FIFO_CTRL,
                     qmi8658_fifo_ctrl(s_acfg.fifo_size,
                                       QMI8658_FIFO_STREAM));
        }
        return 0u;
    }
    const uint8_t cmd = nang_rd_cmd(&s_rd);
    const bool done = ctrl9(cmd);
    if (nang_rd_result(&s_rd, done)) {
        log_rd(cmd);
    }
    size_t got = 0u;
    if (done && rd(QMI8658_FIFO_DATA, b, bytes)) {
        s_batch.bytes = (uint16_t)bytes;
        got = qmi8658_fifo_parse_acc(b, bytes, s, max);
    }
    (void)wr(QMI8658_FIFO_CTRL,
             qmi8658_fifo_ctrl(s_acfg.fifo_size, QMI8658_FIFO_STREAM));
    return got;
}

/**
 * @brief Keep one batch for `ang raw` while it asks.
 * @param raw the samples
 * @param n   their number
 * @param v   the guard's verdict
 */
static void raw_keep(const qmi8658_raw3_t *raw, size_t n, qmi8658_batch_t v)
{
    taskENTER_CRITICAL(&s_mux);
    if (s_raw_have < RAW_BATCHES && s_raw_on) {
        raw_rec_t *r = &s_raw[s_raw_have++];
        r->cnt = s_batch.cnt;
        r->status = s_batch.status;
        r->bytes = s_batch.bytes;
        r->reset = s_batch.reset;
        r->regs = s_batch.regs;
        r->verdict = (uint8_t)v;
        r->n = (uint8_t)n;
        memcpy(r->s, raw, n * sizeof raw[0]);
    }
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief Publish one frame's result for the face, the console and ZERO.
 * @param h the result
 * @param n its samples
 */
static void keep(const hinge_t *h, size_t n)
{
    const uint32_t ms = (uint32_t)(node_us() / 1000u);
    taskENTER_CRITICAL(&s_mux);
    s_last = *h;
    s_have = true;
    s_last_ms = ms;
    s_n = (uint8_t)n;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief The remote CALIBRATE after a frame: the face under way, and
 *        RCNODE_T_ANG_SET when one is owed or every 10 frames (200ms) while
 *        a face is gathered.
 * @param count frames so far
 * @param t_ms  the node's ms clock
 */
static void rcal_step(uint32_t count, uint32_t t_ms)
{
    rcnode_ang_set_t p;
    taskENTER_CRITICAL(&s_mux);
    const bool warming = nang_warm_blocks(&s_warm);
    const bool changed = nrc_step(&s_rcal, &s_gather, t_ms, warming);
    const bool gather = s_rcal.state == RCNODE_ACS_GATHER;
    const bool send = s_rep_on
                      && (s_rep_due || changed
                          || (gather && count % (RCNODE_ANG_SET_MS
                                                 / RCNODE_ANG_MS) == 0u));
    if (send) {
        const nrc_node_t nd = {
            .axis = s_axis, .arc_deg = s_arc, .len_mm = s_len,
            .cal = s_cal.valid, .warming = warming,
        };
        nrc_report(&s_rcal, &s_gather, &nd, t_ms, &p);
        s_rep_due = false;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (!send) {
        return;
    }
    p.hdr.seq = node_ble_stream_seq();
    p.hdr.t_node = (uint32_t)node_us();
    uint8_t b[RCNODE_ANG_SET_LEN];
    if (rcnode_enc_ang_set(&p, b, sizeof b) != 0u) {
        node_ble_stream(b, sizeof b);
    }
}

/**
 * @brief One frame: the window's samples, the angles, the packet.
 * @param count frames so far, for the temperature's read
 */
static void frame(uint32_t count)
{
    qmi8658_raw3_t raw[FIFO_MAX];
    memset(&s_batch, 0, sizeof s_batch);
    size_t n = s_rd.mode == NANG_RD_REGS ? 0u : read_fifo(raw, FIFO_MAX);
    if (n == 0u) {
        n = read_regs(raw);
        s_batch.regs = n > 0u;
    }
    const qmi8658_batch_t verdict = qmi8658_batch_check(raw, n, s_acfg.fs,
                                                        &s_dom);
    raw_keep(raw, n, verdict);
    const uint64_t now_us = node_us();
    const uint32_t t_us = (uint32_t)now_us;           /* the packet's field */
    const uint32_t t_ms = (uint32_t)(now_us / 1000u); /* the node's ms clock */
    uint8_t t[2];
    if (count % TEMP_FRAMES == 0u) {
        const float c = rd(QMI8658_TEMP_L, t, sizeof t)
                            ? qmi8658_temp_c(t[0], t[1]) : NAN;
        if (isfinite(c)) {
            s_temp = c;
        }
        taskENTER_CRITICAL(&s_mux);
        nang_warm_add(&s_warm, (uint32_t)(now_us / 1000000u), c);
        taskEXIT_CRITICAL(&s_mux);
    }
    float g[FIFO_MAX][3];
    bool clip = false;
    for (size_t k = 0u; k < n; ++k) {
        qmi8658_acc_g(&raw[k], s_acfg.fs, g[k]);
        nang_axes_apply(k_axes, g[k], g[k]);
        clip = clip || qmi8658_clipped(&raw[k]);
    }
    taskENTER_CRITICAL(&s_mux);
    s_sensor = nang_sensor_frame(s_sensor, &s_fails, n > 0u);
    if (verdict == QMI8658_BATCH_OK) {
        for (size_t k = 0u; k < n; ++k) {
            nang_cal_add(&s_gather, g[k], t_ms);
        }
    } else if (n > 0u && s_gather.face >= 0) {
        ++s_cal_drops;   /* not whole accelerometer samples, it seems */
    }
    const acc_cal_t cal = s_cal;
    const bool zeroed = s_zero.set;
    const bool warming = nang_warm_blocks(&s_warm);
    int8_t warm = 0;
    (void)nang_warm_rate(&s_warm, &warm);
    taskEXIT_CRITICAL(&s_mux);
    hinge_t h;
    if (n == 0u || !hinge_frame((const float (*)[3])g, n, &cal, &h)) {
        return;
    }
    nang_ang_sign(&h, NC_ANG_SIGN);   /* the mount's sign, before all else */
    const nang_frame_in_t in = {
        .seq = node_ble_stream_seq(), .t_us = t_us, .n = (uint8_t)n,
        .clip = clip, .cal = cal.valid, .zeroed = zeroed, .temp_c = s_temp,
        .warming = warming, .warm = warm,
    };
    rcnode_ang_t a;
    uint8_t b[RCNODE_ANG_LEN];
    if (nang_frame(&h, &in, &a) && rcnode_enc_ang(&a, b, sizeof b) != 0u) {
        node_ble_stream(b, sizeof b);
    }
    keep(&h, n);
    rcal_step(count, t_ms);
}

/**
 * @brief Try to set the part up; log why not.
 * @param first the first try since the start
 * @return the part's state
 */
static uint8_t try_setup(bool first)
{
    const uint8_t st = setup();
    if (st != RCNODE_SENSOR_ONLINE) {
        ESP_LOGW(TAG, "QMI8658: %s; again in 1s",
                 st == RCNODE_SENSOR_ABSENT ? "no answer"
                 : st == RCNODE_SENSOR_WRONG_ID ? "another ID"
                                                : "set-up refused");
    } else if (!first) {
        ++s_resets;
    }
    taskENTER_CRITICAL(&s_mux);
    s_sensor = st;
    s_fails = 0u;
    taskEXIT_CRITICAL(&s_mux);
    return st;
}

/**
 * @brief The `ang` task: set-up until the part is online, then a frame
 *        every RCNODE_ANG_MS; a part offline for 1s is set up again.
 * @param arg unused
 */
static void ang_task(void *arg)
{
    (void)arg;
    uint32_t frames = 0u;
    uint32_t wait = 0u;
    bool first = true;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(RCNODE_ANG_MS));
        taskENTER_CRITICAL(&s_mux);
        const uint8_t st = s_sensor;
        const bool halt = s_halt;
        s_halted = halt;
        taskEXIT_CRITICAL(&s_mux);
        if (halt) {
            vTaskSuspend(NULL);   /* the off (ang_sleep()); never resumed */
        }
        const bool up = st == RCNODE_SENSOR_ONLINE
                        || st == RCNODE_SENSOR_OFFLINE;
        if (!up && wait > 0u) {
            --wait;
        } else if (!up || (st == RCNODE_SENSOR_OFFLINE
                           && frames % RETRY_FRAMES == 0u)) {
            wait = try_setup(first) == RCNODE_SENSOR_ONLINE ? 0u
                                                            : RETRY_FRAMES;
            first = false;
        } else {
            frame(frames);
        }
        ++frames;
    }
}

/* ------------------------------------------------------- the settings */

/** @brief NODE AXIS, LENGTH, ARC SCALE and the calibration from NVS; a
 *  stored value outside its choices reads as its default. */
static void load(void)
{
    uint8_t axis = HINGE_AXIS_X;
    if (ncore_load(&nc_nvs, &k_rec_axis, &axis, sizeof axis)
        && axis == HINGE_AXIS_Y) {
        s_axis = HINGE_AXIS_Y;
    }
    naf_set_t st;
    naf_set_default(&st);
    if (!ncore_load(&nc_nvs, &k_rec_len, &st.len_mm, sizeof st.len_mm)) {
        st.len_mm = 0u;
    }
    if (!ncore_load(&nc_nvs, &k_rec_arc, &st.arc_deg, sizeof st.arc_deg)) {
        st.arc_deg = NAF_ARC_DEFAULT;
    }
    (void)naf_set_mend(&st);
    s_len = st.len_mm;
    s_arc = st.arc_deg;
    node_set_own_len(s_len);
    uint8_t b[NANG_CAL_LEN];
    uint32_t when = 0u;
    uint8_t kind = 0u;
    const bool found = ncore_load(&nc_nvs, &k_rec_cal, b, sizeof b);
    if (found && nang_cal_unpack(b, nang_axes_identity(k_axes), &s_cal,
                                 &when, &kind)) {
        ESP_LOGI(TAG, "calibration from NVS, taken at %lus of %s",
                 (unsigned long)when,
                 kind == NANG_CAL_RTC ? "the RTC" : "run time");
    } else if (found && b[2] == NANG_CAL_VER_CHIP) {
        acc_cal_identity(&s_cal);
        ESP_LOGW(TAG, "calibration in the chip's axes (record version 1): "
                      "frames carry UNCAL until CALIBRATE runs again");
    } else {
        acc_cal_identity(&s_cal);
        ESP_LOGW(TAG, "no calibration: frames carry UNCAL");
    }
}

/**
 * @brief The last frame when it is fresh (nang_frame_fresh()); call
 *        under s_mux.
 * @return the frame, or NULL when none is fresh
 */
static const hinge_t *fresh(void)
{
    return nang_frame_fresh(s_have, s_last_ms,
                            (uint32_t)(node_us() / 1000u)) ? &s_last : NULL;
}

/* --------------------------------------------------------- the role */

/** @brief Start the role: settings, the `ang` task. */
static void ang_start(void)
{
    qmi8658_acc_cfg_default(&s_acfg);
    nang_zero_init(&s_zero);
    nang_warm_init(&s_warm, (uint32_t)(node_us() / 1000000u));
    nang_cal_init(&s_gather);
    nrc_init(&s_rcal);
    nang_rd_init(&s_rd);
    load();
    naf_cal_edges(NC_CAL_EDGE_SWAP != 0);
    if (xTaskCreate(ang_task, "ang", TASK_STACK, NULL, 4, NULL) != pdPASS) {
        ESP_LOGE(TAG, "no memory for the ang task");
    }
}

/**
 * @brief Keep a solved calibration: in force at once, in NVS as the
 *        record of NANG_CAL_LEN bytes.  The screen's, the console's and
 *        the central's CALIBRATE all end here.
 * @param c the calibration, accepted
 * @return true when NVS kept it
 */
static bool cal_keep(const acc_cal_t *c)
{
    uint8_t b[NANG_CAL_LEN];
    const uint32_t when = (uint32_t)(node_us() / 1000000u);
    const bool saved = nang_cal_pack(c, when, NANG_CAL_RUNTIME, b)
                       && ncore_save(&nc_nvs, &k_rec_cal, b, sizeof b);
    taskENTER_CRITICAL(&s_mux);
    s_cal = *c;
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGI(TAG, "CALIBRATE accepted: offset %.4f %.4f %.4f g, scale %.4f "
             "%.4f %.4f%s", (double)c->off[0], (double)c->off[1],
             (double)c->off[2], (double)c->scale[0], (double)c->scale[1],
             (double)c->scale[2], saved ? ", kept" : ", not kept");
    return saved;
}

/**
 * @brief A central's NODE AXIS, ARC SCALE, own LENGTH or CALIBRATE
 *        command; each turns RCNODE_T_ANG_SET on for the link and owes
 *        one now.
 * @param c the write, its value in range (rcnode_dec_ctl())
 */
static void rcal_control(const rcnode_ctl_t *c)
{
    if (c->op != RCNODE_OP_CAL) {
        naf_set_t st;
        node_ang_set_get(&st);
        st.axis = c->op == RCNODE_OP_AXIS ? c->axis : st.axis;
        st.arc_deg = c->op == RCNODE_OP_ARC ? c->arc_deg : st.arc_deg;
        st.len_mm = c->op == RCNODE_OP_OWNLEN ? c->len_mm : st.len_mm;
        (void)node_ang_set_save(&st);
    } else {
        const uint32_t now = (uint32_t)(node_us() / 1000u);
        acc_cal_t cal;
        acc_cal_err_t e = ACC_CAL_E_ARG;
        uint8_t why = RCNODE_ACW_NONE;
        taskENTER_CRITICAL(&s_mux);
        const bool warming = nang_warm_blocks(&s_warm);
        const bool online = s_sensor == RCNODE_SENSOR_ONLINE;
        switch (c->cal_cmd) {
        case RCNODE_CAL_START:
            why = nrc_start(&s_rcal, &s_gather, s_cal_gui || s_cal_con);
            break;
        case RCNODE_CAL_FACE:
            why = nrc_face(&s_rcal, &s_gather, c->cal_face, now, warming,
                           online);
            break;
        case RCNODE_CAL_SOLVE:
            e = nrc_solve(&s_rcal, &s_gather, &cal);
            break;
        case RCNODE_CAL_CANCEL:
            nrc_cancel(&s_rcal, &s_gather);
            break;
        default:   /* RCNODE_CAL_STATUS */
            break;
        }
        taskEXIT_CRITICAL(&s_mux);
        if (c->cal_cmd == RCNODE_CAL_SOLVE && e == ACC_CAL_OK) {
            const bool saved = cal_keep(&cal);
            taskENTER_CRITICAL(&s_mux);
            nrc_saved(&s_rcal, saved);
            taskEXIT_CRITICAL(&s_mux);
        }
        ESP_LOGI(TAG, "CALIBRATE from the central: command %u%s%u",
                 (unsigned)c->cal_cmd, why != RCNODE_ACW_NONE
                 ? ", refused, why " : ", solve ", (unsigned)(why != 0u
                                                              ? why : e));
    }
    taskENTER_CRITICAL(&s_mux);
    s_rep_on = true;
    s_rep_due = true;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief The role's control writes: ZERO sets the screen zero, LENGTH is
 *        the panel's while linked, AXIS, ARC, OWNLEN and CAL are the
 *        central's settings and CALIBRATE, RUN is taken and changes
 *        nothing.
 * @param c The write.
 */
static void ang_control(const rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_AXIS || c->op == RCNODE_OP_ARC
        || c->op == RCNODE_OP_OWNLEN || c->op == RCNODE_OP_CAL) {
        rcal_control(c);
        return;
    }
    if (c->op == RCNODE_OP_LENGTH) {
        taskENTER_CRITICAL(&s_mux);
        s_plen = c->len_mm;
        s_plen_set = c->len_mm != RCNODE_LEN_NONE;  /* 0: the node's own */
        taskEXIT_CRITICAL(&s_mux);
        ESP_LOGI(TAG, "LENGTH from the panel: %umm", (unsigned)c->len_mm);
        return;
    }
    if (c->op != RCNODE_OP_ZERO) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    const nang_zero_res_t r = nang_zero_panel(&s_zero, fresh(),
                                              nang_warm_blocks(&s_warm));
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGI(TAG, "ZERO from the panel: %s",
             r == NANG_ZERO_TAKEN ? "the screen reads 0.0"
             : r == NANG_ZERO_WARMING ? "refused, WARMING UP"
                                      : "refused, no frame in 100ms");
}

/**
 * @brief The role's status: the sensor, its errors and set-ups.
 * @param s The status.
 */
static void ang_status(rcnode_status_t *s)
{
    taskENTER_CRITICAL(&s_mux);
    s->sensor = s_sensor;
    s->errors = s_errors;
    s->resets = s_resets;
    taskEXIT_CRITICAL(&s_mux);
    if (s->sensor == RCNODE_SENSOR_ONLINE) {
        s->flags |= RCNODE_ST_SENSOR;
    }
}

/**
 * @brief The role's part of INFO: none.
 * @param i The info.
 */
static void ang_info(rcnode_info_t *i)
{
    (void)i;
}

/**
 * @brief The role's part of the console line.
 * @param buf The buffer.
 * @param n   Its size.
 */
static void ang_line(char *buf, size_t n)
{
    taskENTER_CRITICAL(&s_mux);
    const hinge_t h = s_last;
    const bool have = s_have;
    const bool cal = s_cal.valid;
    const bool zero = s_zero.set;
    const uint8_t cnt = s_n;
    const uint8_t st = s_sensor;
    const uint32_t drops = s_cal_drops;
    const nang_warm_state_t ws = nang_warm_state(&s_warm);
    int8_t rate = 0;
    const bool rated = nang_warm_rate(&s_warm, &rate);
    taskEXIT_CRITICAL(&s_mux);
    if (!have) {
        (void)snprintf(buf, n, "no frame; sensor %u", (unsigned)st);
        return;
    }
    static const char *const k_warm[] = { "unknown", "WARMING", "stable",
                                          "capped" };
    char wr[16] = "--";
    if (rated) {
        const int a = rate < 0 ? -rate : rate;
        (void)snprintf(wr, sizeof wr, "%s%d.%dC/min", rate < 0 ? "-" : "",
                       a / 10, a % 10);
    }
    const char *way = s_rd.mode == NANG_RD_REGS ? "registers"
                                                : "FIFO 0x05";
    (void)snprintf(buf, n, "X %.2fdeg q%.3fg, Y %.2fdeg q%.3fg, axis %c, "
                   "n %u, %s, zero %s, read %s, %.1fC, warm-up %s %s, "
                   "FIFO resets %lu, cal drops %lu",
                   (double)h.ang_x, (double)h.qx, (double)h.ang_y,
                   (double)h.qy, s_axis == HINGE_AXIS_Y ? 'Y' : 'X',
                   (unsigned)cnt, cal ? "calibrated" : "UNCAL",
                   zero ? "set" : "none", way, (double)s_temp,
                   (unsigned)ws < 4u ? k_warm[ws] : "?", wr,
                   (unsigned long)s_fifo_resets, (unsigned long)drops);
}

/** @brief Nothing holds the node in the role.  @return false. */
static bool ang_busy(void)
{
    return false;
}

#if NC_BOARD_LATCH
/** @brief Nothing to put to sleep: the board switches off by its latch. */
static void ang_sleep(void)
{
}
#else
/** @brief How long the off waits for the `ang` task to leave the bus, ms:
 *         a set-up's reset wait (20ms) and its writes with room. */
#define HALT_WAIT_MS 200u

/**
 * @brief The off of a board that keeps 3V3 in deep sleep (the C6-1.47):
 *        the `ang` task stopped off the bus, so no set-up turns the
 *        accelerometer on again; node_board_sleep() then powers the
 *        QMI8658 down in either role.
 */
static void ang_sleep(void)
{
    taskENTER_CRITICAL(&s_mux);
    s_halt = true;
    taskEXIT_CRITICAL(&s_mux);
    for (uint32_t t = 0u; t < HALT_WAIT_MS; t += 10u) {
        taskENTER_CRITICAL(&s_mux);
        const bool halted = s_halted;
        taskEXIT_CRITICAL(&s_mux);
        if (halted) {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
#endif

/**
 * @brief No timer wake: the board never sleeps.
 * @param vbus_uv Receives 0.
 * @return false.
 */
static bool ang_wake(int32_t *vbus_uv)
{
    *vbus_uv = 0;
    return false;
}

const node_role_t node_role_ang = {
    .role    = RCNODE_ROLE_ANGLE,
    .word    = "ang",
    .timer_wake = false,
    .start   = ang_start,
    .control = ang_control,
    .status  = ang_status,
    .info    = ang_info,
    .line    = ang_line,
    .busy    = ang_busy,
    .sleep   = ang_sleep,
    .wake    = ang_wake,
};

/* ------------------------------------------------- the face and console */

bool node_ang_view(naf_live_t *v)
{
    memset(v, 0, sizeof *v);
    if (node_role != &node_role_ang) {
        return false;
    }
    const uint32_t now = (uint32_t)(node_us() / 1000u);
    taskENTER_CRITICAL(&s_mux);
    v->have = fresh() != NULL;
    const hinge_t h = s_last;
    const hinge_axis_t axis = (hinge_axis_t)s_axis;
    v->deg = v->have ? nang_shown(&s_zero, &h, axis) : 0.0f;
    v->q = v->have ? hinge_q(&h, axis) : 0.0f;
    v->cal = s_cal.valid;
    v->online = s_sensor == RCNODE_SENSOR_ONLINE;
    v->zeroed = s_zero.set;
    v->warming = nang_warm_blocks(&s_warm);
    v->remote_cal = s_rcal.active;
    v->warm_rated = nang_warm_rate(&s_warm, &v->warm);
    v->len_mm = s_plen_set ? s_plen : s_len;
    if (s_gather.face >= 0 && s_gather.started) {
        const uint32_t t = now - s_gather.t0;
        v->cal_ms = (uint16_t)(t < NAF_CAL_MS ? t : NAF_CAL_MS);
        const float mg = nang_cal_spread(&s_gather) * 1000.0f + 0.5f;
        v->cal_spread_mg = (uint16_t)(mg > 65535.0f ? 65535.0f : mg);
    }
    const nang_face_res_t why = nang_cal_why(&s_gather, now, &v->cal_why_mg);
    v->cal_why = (uint8_t)(why == NANG_FACE_SHAKY ? NAF_WHY_MOVED
                           : why == NANG_FACE_GAP ? NAF_WHY_GAP
                           : why == NANG_FACE_WARMING ? NAF_WHY_WARMING
                                                      : NAF_WHY_NONE);
    v->cal_mg = s_cal_mg;
    taskEXIT_CRITICAL(&s_mux);
    return true;
}

naf_zero_t node_ang_zero_local(void)
{
    const bool linked = node_ble_linked();
    taskENTER_CRITICAL(&s_mux);
    const nang_zero_res_t r = nang_zero_local(&s_zero, linked, fresh(),
                                              nang_warm_blocks(&s_warm));
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGI(TAG, "ZERO from the face: %s",
             r == NANG_ZERO_TAKEN ? "the screen reads 0.0"
             : r == NANG_ZERO_LINKED ? "refused, ZERO ON THE PANEL"
             : r == NANG_ZERO_WARMING ? "refused, WARMING UP"
                                      : "refused, no frame in 100ms");
    return (naf_zero_t)r;
}

void node_ang_set_get(naf_set_t *st)
{
    naf_set_default(st);
    taskENTER_CRITICAL(&s_mux);
    st->axis = s_axis;
    st->len_mm = s_len;
    st->arc_deg = s_arc;
    taskEXIT_CRITICAL(&s_mux);
    node_ws185_pwr_get(&st->auto_off, &st->dim);
}

bool node_ang_set_save(const naf_set_t *st)
{
    naf_set_t v = *st;
    if (!naf_set_mend(&v)) {
        return false;
    }
    taskENTER_CRITICAL(&s_mux);
    s_axis = v.axis;
    s_len = v.len_mm;
    s_arc = v.arc_deg;
    taskEXIT_CRITICAL(&s_mux);
    const bool kept = ncore_save(&nc_nvs, &k_rec_axis, &v.axis, sizeof v.axis)
                      && ncore_save(&nc_nvs, &k_rec_len, &v.len_mm,
                                    sizeof v.len_mm)
                      && ncore_save(&nc_nvs, &k_rec_arc, &v.arc_deg,
                                    sizeof v.arc_deg);
    node_set_own_len(v.len_mm);
    const bool pwr = node_ws185_pwr_set(v.auto_off, v.dim);
    ESP_LOGI(TAG, "SETUP: axis %c, LENGTH %umm, ARC SCALE %udeg%s",
             v.axis == NAF_AXIS_Y ? 'Y' : 'X', (unsigned)v.len_mm,
             (unsigned)v.arc_deg, kept ? "" : " (not kept: NVS refused)");
    return kept && pwr;
}

void node_ang_link_end(void)
{
    taskENTER_CRITICAL(&s_mux);
    s_plen_set = false;
    nrc_cancel(&s_rcal, &s_gather);   /* a remote session ends with it */
    s_rep_on = false;
    s_rep_due = false;
    taskEXIT_CRITICAL(&s_mux);
}

bool node_ang_cal_begin(unsigned step)
{
    const int face = naf_cal_face(step);
    const uint32_t now = (uint32_t)(node_us() / 1000u);
    taskENTER_CRITICAL(&s_mux);
    const bool ok = !s_cal_con && !s_rcal.active
                    && (step == 0u || s_cal_gui);
    if (ok) {
        if (step == 0u) {
            nang_cal_init(&s_gather);
        }
        (void)nang_cal_begin(&s_gather, face, now);
        s_cal_gui = true;
        s_cal_taken = false;
        s_cal_mg = 0u;
    }
    taskEXIT_CRITICAL(&s_mux);
    return ok;
}

bool node_ang_cal_poll(void)
{
    const uint32_t now = (uint32_t)(node_us() / 1000u);
    taskENTER_CRITICAL(&s_mux);
    const int face = s_gather.face;
    if (s_cal_gui && !s_cal_taken && face >= 0
        && nang_cal_step(&s_gather, now, nang_warm_blocks(&s_warm))
               == NANG_FACE_TAKEN) {
        const float *m = s_gather.mean[face];
        const float g = sqrtf(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
        s_cal_mg = (uint16_t)(g * 1000.0f + 0.5f);
        s_cal_taken = true;
    }
    const bool taken = s_cal_gui && s_cal_taken;
    taskEXIT_CRITICAL(&s_mux);
    return taken;
}

bool node_ang_cal_solve(uint16_t g_mg[NAF_CAL_STEPS], bool *saved)
{
    static nang_cal_t k;   /* off the caller's stack */
    taskENTER_CRITICAL(&s_mux);
    k = s_gather;
    taskEXIT_CRITICAL(&s_mux);
    acc_cal_t c;
    float gmag[ACC_CAL_FACES];
    int bad = -1;
    *saved = false;
    memset(g_mg, 0, NAF_CAL_STEPS * sizeof g_mg[0]);
    const acc_cal_err_t e = nang_cal_solve(&k, &c, gmag, &bad);
    if (e != ACC_CAL_OK) {
        ESP_LOGW(TAG, "CALIBRATE refused (%d), face or axis %d", (int)e,
                 bad);
        return false;
    }
    for (unsigned i = 0u; i < NAF_CAL_STEPS; ++i) {
        const float g = gmag[naf_cal_face(i)] * 1000.0f + 0.5f;
        g_mg[i] = (uint16_t)(g < 0.0f ? 0.0f : g > 65535.0f ? 65535.0f : g);
    }
    *saved = cal_keep(&c);
    return true;
}

void node_ang_cal_end(void)
{
    taskENTER_CRITICAL(&s_mux);
    if (s_cal_gui) {    /* the console's gathering stays its own */
        s_gather.face = -1;
        s_cal_gui = false;
    }
    s_cal_taken = false;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief `ang zero`: the node's own ZERO, refused while linked or
 *        warming;
 *        `ang zero clear`.
 * @param clear clear it
 * @return 0 when taken, 1 when refused
 */
static int cmd_zero(bool clear)
{
    const bool linked = node_ble_linked();
    nang_zero_res_t r = NANG_ZERO_TAKEN;
    taskENTER_CRITICAL(&s_mux);
    if (clear) {
        nang_zero_init(&s_zero);
    } else {
        r = nang_zero_local(&s_zero, linked, fresh(),
                            nang_warm_blocks(&s_warm));
    }
    taskEXIT_CRITICAL(&s_mux);
    printf("%s\n", clear ? "zero cleared"
                   : r == NANG_ZERO_TAKEN ? "zero set: the screen reads 0.0"
                   : r == NANG_ZERO_LINKED ? "refused: ZERO ON THE PANEL"
                   : r == NANG_ZERO_WARMING ? "refused: WARMING UP"
                                            : "refused: no frame in 100ms");
    return r == NANG_ZERO_TAKEN ? 0 : 1;
}

/**
 * @brief `ang axis x|y`: NODE AXIS, kept.
 * @param w "x" or "y"
 * @return 0 when taken
 */
static int cmd_axis(const char *w)
{
    uint8_t axis;
    if (strcmp(w, "x") == 0 || strcmp(w, "X") == 0) {
        axis = HINGE_AXIS_X;
    } else if (strcmp(w, "y") == 0 || strcmp(w, "Y") == 0) {
        axis = HINGE_AXIS_Y;
    } else {
        printf("ang axis x | ang axis y\n");
        return 1;
    }
    taskENTER_CRITICAL(&s_mux);
    s_axis = axis;
    taskEXIT_CRITICAL(&s_mux);
    const bool ok = ncore_save(&nc_nvs, &k_rec_axis, &axis, sizeof axis);
    printf("axis %c%s\n", axis == HINGE_AXIS_Y ? 'Y' : 'X',
           ok ? "" : " (not kept: NVS refused)");
    return ok ? 0 : 1;
}

/**
 * @brief `ang cal face N`: gather face N for 2s held still and report.
 * @param face 0 to 5 (acc_cal_face_id_t)
 * @return 0 when the face is taken
 */
static int cmd_cal_face(int face)
{
    static const char *const k_face[ACC_CAL_FACES] = {
        "USB-C down (+X up)", "USB-C up (+X down)",
        EDGE_Y_UP " edge up (+Y up)", EDGE_Y_DOWN " edge up (+Y down)",
        "screen down (+Z up)", "screen up (+Z down)",
    };
    taskENTER_CRITICAL(&s_mux);
    const bool gui = s_cal_gui;
    const bool rem = s_rcal.active;
    const bool ok = !gui && !rem
                    && nang_cal_begin(&s_gather, face,
                                      (uint32_t)(node_us() / 1000u));
    s_cal_con = ok;
    taskEXIT_CRITICAL(&s_mux);
    if (gui || rem) {
        printf("CALIBRATE runs %s: end it there first\n",
               gui ? "on the screen" : "from the central");
        return 1;
    }
    if (!ok) {
        printf("ang cal face 0..5\n");
        return 1;
    }
    printf("face %d, %s: hold still for 2s\n", face, k_face[face]);
    for (unsigned k = 0u; k < FACE_POLLS; ++k) {
        vTaskDelay(pdMS_TO_TICKS(FACE_POLL_MS));
        const uint32_t now = (uint32_t)(node_us() / 1000u);
        float m[3];
        taskENTER_CRITICAL(&s_mux);
        const float spread = nang_cal_spread(&s_gather);
        const nang_face_res_t r = nang_cal_take(&s_gather, now);
        memcpy(m, s_gather.mean[face], sizeof m);
        if (r == NANG_FACE_TAKEN) {
            s_cal_con = false;
        }
        taskEXIT_CRITICAL(&s_mux);
        if (r == NANG_FACE_TAKEN) {
            printf("face %d taken: %.4f %.4f %.4f g\n", face, (double)m[0],
                   (double)m[1], (double)m[2]);
            return 0;
        }
        if (r == NANG_FACE_SHAKY) {
            printf("moved (40ms means spread %.1fmg): again\n",
                   (double)spread * 1000.0);
        } else if (r == NANG_FACE_GAP) {
            printf("no samples for 100ms: again\n");
        }
    }
    taskENTER_CRITICAL(&s_mux);
    s_gather.face = -1;
    s_cal_con = false;
    taskEXIT_CRITICAL(&s_mux);
    printf("face %d not taken: not still for 2s within 10s\n", face);
    return 1;
}

/** @brief `ang cal solve`: solve the 6 faces, keep the result in NVS.
 *  @return 0 when kept */
static int cmd_cal_solve(void)
{
    static nang_cal_t k;   /* off the console's stack */
    taskENTER_CRITICAL(&s_mux);
    const bool gui = s_cal_gui;
    const bool rem = s_rcal.active;
    k = s_gather;
    taskEXIT_CRITICAL(&s_mux);
    if (gui || rem) {
        printf("CALIBRATE runs %s: end it there first\n",
               gui ? "on the screen" : "from the central");
        return 1;
    }
    acc_cal_t c;
    float gmag[ACC_CAL_FACES];
    int bad = -1;
    const acc_cal_err_t e = nang_cal_solve(&k, &c, gmag, &bad);
    if (e != ACC_CAL_OK) {
        printf("refused (%d), face or axis %d\n", (int)e, bad);
        return 1;
    }
    const bool kept = cal_keep(&c);
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        printf("face %d |g| %.4f\n", f, (double)gmag[f]);
    }
    printf("offset %.4f %.4f %.4f g, scale %.4f %.4f %.4f%s\n",
           (double)c.off[0], (double)c.off[1], (double)c.off[2],
           (double)c.scale[0], (double)c.scale[1], (double)c.scale[2],
           kept ? ", kept" : ", in force, not kept: NVS refused");
    return kept ? 0 : 1;
}

/**
 * @brief `ang raw`: the next RAW_BATCHES batches as read: FIFO_SMPL_CNT,
 *        FIFO_STATUS, the bytes from FIFO_DATA, each sample in mg (the
 *        chip's axes), the guard's verdict.
 * @return 0 when all came
 */
static int cmd_raw(void)
{
    static raw_rec_t r[RAW_BATCHES];   /* off the console's stack */
    static const char *const k_verdict[] = { "ok", "empty", "|g| out",
                                             "axis" };
    taskENTER_CRITICAL(&s_mux);
    s_raw_have = 0u;
    s_raw_on = true;
    taskEXIT_CRITICAL(&s_mux);
    uint8_t have = 0u;
    for (unsigned ms = 0u; ms < RAW_WAIT_MS && have < RAW_BATCHES;
         ms += 20u) {
        vTaskDelay(pdMS_TO_TICKS(20));
        taskENTER_CRITICAL(&s_mux);
        have = s_raw_have;
        taskEXIT_CRITICAL(&s_mux);
    }
    taskENTER_CRITICAL(&s_mux);
    s_raw_on = false;
    have = s_raw_have;
    memcpy(r, s_raw, sizeof r);
    const uint32_t drops = s_cal_drops;
    taskEXIT_CRITICAL(&s_mux);
    const int32_t lsb = qmi8658_lsb_per_g(s_acfg.fs);
    for (uint8_t b = 0u; b < have; ++b) {
        const qmi8658_fifo_status_t fs = qmi8658_fifo_status(r[b].status,
                                                             r[b].cnt);
        printf("batch %u: count %u words (%u bytes), status 0x%02X, "
               "read %u bytes%s, %u samples, %s\n", (unsigned)b,
               (unsigned)fs.words, (unsigned)fs.bytes,
               (unsigned)r[b].status, (unsigned)r[b].bytes,
               r[b].reset ? ", FIFO reset" : r[b].regs ? ", registers" : "",
               (unsigned)r[b].n,
               r[b].verdict < 4u ? k_verdict[r[b].verdict] : "?");
        for (uint8_t k = 0u; k < r[b].n; ++k) {
            printf("  %ld %ld %ld mg\n",
                   (long)r[b].s[k].x * 1000L / (long)lsb,
                   (long)r[b].s[k].y * 1000L / (long)lsb,
                   (long)r[b].s[k].z * 1000L / (long)lsb);
        }
    }
    printf("%u of %u batches; FIFO resets %lu, batches kept from "
           "CALIBRATE %lu\n", (unsigned)have, RAW_BATCHES,
           (unsigned long)s_fifo_resets, (unsigned long)drops);
    return have == RAW_BATCHES ? 0 : 1;
}

/** @brief `ang cal clear`: no calibration, none kept.  @return 0 when
 *  the record is gone */
static int cmd_cal_clear(void)
{
    taskENTER_CRITICAL(&s_mux);
    acc_cal_identity(&s_cal);
    nang_cal_init(&s_gather);
    taskEXIT_CRITICAL(&s_mux);
    const bool gone = ncore_erase(&nc_nvs, &k_rec_cal);
    printf("calibration cleared%s\n", gone ? "" : " (NVS refused)");
    return gone ? 0 : 1;
}

/**
 * @brief The console's `ang`.
 * @param argc words
 * @param argv the words
 * @return 0 on success
 */
static int cmd_ang(int argc, char **argv)
{
    if (node_role != &node_role_ang) {
        printf("the angle role is not running: role ang\n");
        return 1;
    }
    const bool cal = argc >= 3 && strcmp(argv[1], "cal") == 0;
    if (argc >= 2 && strcmp(argv[1], "zero") == 0) {
        return cmd_zero(argc >= 3 && strcmp(argv[2], "clear") == 0);
    }
    if (argc == 2 && strcmp(argv[1], "raw") == 0) {
        return cmd_raw();
    }
    if (argc == 3 && strcmp(argv[1], "axis") == 0) {
        return cmd_axis(argv[2]);
    }
    if (cal && argc == 4 && strcmp(argv[2], "face") == 0) {
        return cmd_cal_face(atoi(argv[3]));
    }
    if (cal && argc == 3 && strcmp(argv[2], "solve") == 0) {
        return cmd_cal_solve();
    }
    if (cal && argc == 3 && strcmp(argv[2], "clear") == 0) {
        return cmd_cal_clear();
    }
    char line[200];
    ang_line(line, sizeof line);
    printf("%s\nang zero [clear] | ang axis x|y | ang raw | "
           "ang cal face 0..5 | ang cal solve | ang cal clear\n", line);
    return 0;
}

void node_ang_console_register(void)
{
    static const esp_console_cmd_t cmd = {
        .command = "ang",
        .help = "The angle role: zero, axis, raw samples, the 6-face "
                "calibration",
        .func = cmd_ang,
    };
    nc_console_add(&cmd, 1u);
}

#endif /* NODE_HAS_ANG */
