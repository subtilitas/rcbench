/**
 * @file node_ang_bus.c
 * @brief The angle role's accelerometer on its I2C bus (node_ang_bus.h):
 *        the QMI8658's set-up, its registers, CTRL9 commands and FIFO
 *        reads.  Called from the `ang` task only.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_HAS_ANG

#include <string.h>

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "node_ang_bus.h"

/** @brief The log's tag. */
static const char *TAG = "ang";

/** @brief The bus clock, Hz. */
#define BUS_HZ 400000u
/** @brief One transaction's timeout, ms. */
#define BUS_TIMEOUT_MS 10
/** @brief CmdDone polls, 200µs apart: 2ms at most. @{ */
#define DONE_POLLS   10u  /**< polls */
#define DONE_POLL_US 200u /**< µs between them */
/** @} */

static i2c_master_bus_handle_t s_bus;  /**< the main I2C bus */
static i2c_master_dev_handle_t s_imu;  /**< the QMI8658 */
static qmi8658_acc_cfg_t s_cfg;        /**< its set-up */
static nang_rd_t   s_rd;               /**< which FIFO read answers */
static bool        s_count_logged;     /**< the first count is logged */
static nab_batch_t s_batch;            /**< the frame's read */
static uint16_t    s_errors;           /**< failed bus transactions */
static uint32_t    s_fifo_resets;      /**< FIFO resets for a count that
                                            was not whole samples */

uint8_t nab_rd_mode(void)
{
    return s_rd.mode;
}

const nab_batch_t *nab_batch(void)
{
    return &s_batch;
}

void nab_batch_clear(void)
{
    memset(&s_batch, 0, sizeof s_batch);
}

uint16_t nab_errors(void)
{
    return s_errors;
}

uint32_t nab_fifo_resets(void)
{
    return s_fifo_resets;
}

/* ------------------------------------------------------------- the bus */

/**
 * @brief Read registers.
 * @param reg the first
 * @param buf receives them
 * @param n   how many
 * @return true when the part acknowledged
 */
bool nab_rd(uint8_t reg, uint8_t *buf, size_t n)
{
    node_board_i2c_take();
    const bool ok = s_imu != NULL
        && i2c_master_transmit_receive(s_imu, &reg, 1, buf, n,
                                       BUS_TIMEOUT_MS) == ESP_OK;
    node_board_i2c_give();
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
    node_board_i2c_take();
    const bool ok = s_imu != NULL
        && i2c_master_transmit(s_imu, b, sizeof b, BUS_TIMEOUT_MS) == ESP_OK;
    node_board_i2c_give();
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
uint8_t nab_setup(const qmi8658_acc_cfg_t *cfg)
{
    s_cfg = *cfg;
    if (!bus_up()) {
        return RCNODE_SENSOR_ABSENT;
    }
    (void)wr(QMI8658_RESET, QMI8658_RESET_VAL);
    vTaskDelay(pdMS_TO_TICKS(20));
    uint8_t id = 0u;
    const bool answered = nab_rd(QMI8658_WHO_AM_I, &id, 1u);
    const uint8_t st = nang_sensor_id(answered, id);
    if (st != RCNODE_SENSOR_ONLINE) {
        return st;
    }
    qmi8658_wr_t w[QMI8658_SETUP_WRITES];
    const size_t n = qmi8658_setup_acc(&s_cfg, w, QMI8658_SETUP_WRITES);
    for (size_t k = 0u; k < n; ++k) {
        uint8_t back = 0u;
        if (!wr(w[k].reg, w[k].val) || !nab_rd(w[k].reg, &back, 1u)
            || back != w[k].val) {
            ESP_LOGW(TAG, "QMI8658 0x%02X: wrote 0x%02X, reads 0x%02X",
                     (unsigned)w[k].reg, (unsigned)w[k].val, (unsigned)back);
            return RCNODE_SENSOR_REFUSED;
        }
    }
    nang_rd_init(&s_rd);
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
size_t nab_read_regs(qmi8658_raw3_t *s)
{
    uint8_t b[QMI8658_ACC_FRAME];
    if (!nab_rd(QMI8658_AX_L, b, sizeof b)) {
        return 0u;
    }
    const size_t n = qmi8658_fifo_parse_acc(b, sizeof b, s, 1u);
    s_batch.regs = n > 0u;
    return n;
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
    return nab_rd(QMI8658_STATUSINT, &si, 1u)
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
size_t nab_read_fifo(qmi8658_raw3_t *s, size_t max)
{
    uint8_t c[2];
    if (!nab_rd(QMI8658_FIFO_SMPL_CNT, c, sizeof c)) {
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
    uint8_t b[NAB_FIFO_MAX * QMI8658_ACC_FRAME];
    const size_t room = max * QMI8658_ACC_FRAME < sizeof b
                        ? max * QMI8658_ACC_FRAME : sizeof b;
    const size_t bytes = qmi8658_fifo_read_len(fs.bytes, room);
    if (bytes == 0u) {
        if (fs.bytes != 0u) {   /* not whole samples: start clean */
            s_batch.reset = true;
            ++s_fifo_resets;
            (void)ctrl9(QMI8658_CMD_RST_FIFO);
            (void)wr(QMI8658_FIFO_CTRL,
                     qmi8658_fifo_ctrl(s_cfg.fifo_size,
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
    if (done && nab_rd(QMI8658_FIFO_DATA, b, bytes)) {
        s_batch.bytes = (uint16_t)bytes;
        got = qmi8658_fifo_parse_acc(b, bytes, s, max);
    }
    (void)wr(QMI8658_FIFO_CTRL,
             qmi8658_fifo_ctrl(s_cfg.fifo_size, QMI8658_FIFO_STREAM));
    return got;
}


#endif /* NODE_HAS_ANG */
