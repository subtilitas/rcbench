/**
 * @file
 * @brief The update of the board's ESP32-C6 radio from the image this panel
 *        carries: the image's check, SETUP > UPDATES' C6 RADIO row and its
 *        gate, and the steps of the update over SDIO (Secure Digital
 *        input/output).
 *
 * The C6 runs esp_hosted's co-processor firmware ("network_adapter").  The
 * panel carries the image the release builds from the same esp_hosted
 * version as the panel's host side (2.13.0), and sends it through
 * esp_hosted's OTA (over-the-air) calls: begin, write in chunks, end, and on
 * a C6 that runs 2.6.0 or later, activate.  The C6 writes the slot it does
 * not run from; its end call checks the image (the appended SHA-256); the
 * slot it starts from changes at the activate call (2.6.0 and later) or at
 * the end call (older firmware).  A refusal, an error or a step that is not
 * answered before its limit ends the update with nothing more sent, and the
 * C6 keeps the firmware it runs.
 *
 * Images built from one esp_hosted version with other settings, such as
 * the number of Bluetooth LE connections, report the same version.  The
 * release's C6 build therefore also reports FW_C6_BUILD in the "build"
 * field of esp_hosted's version answer (tools/c6_image.py prepare writes it
 * into the copied slave project); esp_hosted's own builds, the board's
 * shipped firmware and the rcbench builds before FW_C6_BUILD 1 report -1
 * there.  A C6 that reports the carried version and FW_C6_BUILD is offered
 * a reinstall; any other C6, the same version with another build included,
 * is offered the update.  A reinstall is an update like any other.
 *
 * The driver here issues one step at a time and is told each step's
 * answer; the panel runs each step on a task of its own
 * (firmware/panel/main/panel_c6.c) and times it here.  An answer that
 * arrives after its step's limit, or for an update that has ended, is
 * ignored.  Times are differences of a free-running 32-bit ms clock.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_FW_C6_H
#define RCBENCH_FW_C6_H

#include <stdbool.h>
#include <stdint.h>

#include "fw_image.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The rcbench build number of the C6 image this tree builds, which
 *        the C6 reports in the "build" field of esp_hosted's version answer
 *        (esp_hosted_coprocessor_fwver_t.build).  1 to INT32_MAX; raised
 *        whenever firmware/c6/sdkconfig.rcbench or the slave patch of
 *        tools/c6_image.py changes the image while the esp_hosted version
 *        stays.  esp_hosted's own builds report -1 (its answer's 0 reads as
 *        -1 on the host).
 */
#define FW_C6_BUILD        1

/** @brief The project name esp_hosted's co-processor build carries. */
#define FW_C6_PROJECT      "network_adapter"
/** @brief One application slot of the C6, ota_0 and ota_1 of esp_hosted
 *         2.13.0's slave/partitions.esp32c6.csv: 1920KiB. */
#define FW_C6_SLOT_BYTES   (1920u * 1024u)
/** @brief One esp_hosted_slave_ota_write(), bytes: the chunk esp_hosted's
 *         own examples send. */
#define FW_C6_CHUNK        1400u
/** @brief One WRITE step: 4 chunks. */
#define FW_C6_RUN_BYTES    (4u * FW_C6_CHUNK)

/** @name Step limits, ms
 *  Each is above esp_hosted's own response time-out for the calls of the
 *  step (rpc_wrap.c: 15s for begin, 5s for the others), so the call's own
 *  error normally ends a step first.  LINK covers c6_link_up() on a C6 that
 *  does not answer, about 25s, and its version request, 1s.
 *  @{ */
#define FW_C6_LINK_MS      30000u  /**< LINK: link-up and version       */
#define FW_C6_BEGIN_MS     20000u  /**< BEGIN: the C6 erases its slot    */
#define FW_C6_WRITE_MS     10000u  /**< WRITE: one step of 4 chunks      */
#define FW_C6_END_MS       10000u  /**< END and CLOSE: the C6's check    */
#define FW_C6_ACTIVATE_MS  10000u  /**< ACTIVATE                         */
/** @} */

/** @brief The first C6 firmware with the activate call: 2.6.0. */
#define FW_C6_ACTIVATE_MAJOR 2u
#define FW_C6_ACTIVATE_MINOR 6u  /**< see FW_C6_ACTIVATE_MAJOR */

/* ------------------------------------------------------------- the image */

/**
 * @brief Checks the carried C6 image: an ESP32-C6 application of project
 *        FW_C6_PROJECT, MAJOR.MINOR.PATCH version, at most FW_C6_SLOT_BYTES,
 *        whose segments add up and whose appended SHA-256 matches.
 *
 * @param img   the image; NULL with @p bytes 0 is no image
 * @param bytes its length
 * @param out   what the image says about itself, written on FW_OK
 * @return FW_OK or the first check that failed (fw_image_check_as())
 */
fw_err_t fw_c6_image_check(const uint8_t *img, uint32_t bytes,
                           fw_image_info_t *out);

/* ---------------------------------------------------------- UPDATES' row */

/** @brief What the C6 RADIO row shows. */
typedef enum {
    FW_C6_ROW_READY = 0,   /**< the hold is live: an update               */
    FW_C6_ROW_NO_IMAGE,    /**< this build carries no C6 image            */
    FW_C6_ROW_BAD_IMAGE,   /**< the carried image fails fw_c6_image_check() */
    FW_C6_ROW_UPDATING,    /**< an update runs                            */
    FW_C6_ROW_LINK_FAILED, /**< the link to the C6 failed since start-up  */
    FW_C6_ROW_REINSTALL,   /**< the hold is live: the C6 reports the
                                carried version, the hold sends it again */
    FW_C6_ROW_BLOCKED,     /**< the bench does not allow it now: see why  */
} fw_c6_row_t;

/** @brief Why the hold is grey while the row is FW_C6_ROW_BLOCKED. */
typedef enum {
    FW_C6_WHY_NONE = 0,    /**< it is not */
    FW_C6_WHY_ARMED,       /**< ARMED, or an arm waiting                  */
    FW_C6_WHY_SUPPLY,      /**< the supply's output on or coming          */
    FW_C6_WHY_RUN,         /**< a log run is open                         */
    FW_C6_WHY_DRAWING,     /**< the board drawing is being fetched        */
    FW_C6_WHY_IOMCU,       /**< the IOmcu's update runs                   */
    FW_C6_WHY_INSTALL,     /**< the panel's own download or install runs  */
    FW_C6_WHY_RADIO,       /**< Wi-Fi is on, or a session asks for it     */
    FW_C6_WHY_BLE,         /**< Bluetooth LE's start (blestart) runs      */
    FW_C6_WHY_DEVICE,      /**< a wireless device's update runs on the C6 */
    FW_C6_WHY_PROG,        /**< a servo or ESC programmer holds a port, or
                                a session's start is claimed              */
    FW_C6_WHY_ENDING,      /**< a step of an ended update is still in a
                                call                                      */
    FW_C6_WHY_RESTART,     /**< the update ended UPDATED: the panel's
                                restart is due, and waits for a bench
                                SAFE with all outputs off                 */
} fw_c6_why_t;

/** @brief What the application knows for the row, once a frame. */
typedef struct {
    bool         have_image;  /**< this build carries a C6 image          */
    bool         image_ok;    /**< and it passed fw_c6_image_check()      */
    fw_version_t carried;     /**< its version                            */
    bool         known;       /**< the C6 reported its version            */
    fw_version_t running;     /**< that version                           */
    int32_t      build;       /**< the build it reported with it; -1 for
                                   none (fw_c6_build_ok())                */
    bool         link_failed; /**< c6_link_failed()                       */
    bool         updating;    /**< fw_c6_ota_active()                     */
    bool         ending;      /**< the step task is still in a call       */
    bool         restarting;  /**< fw_c6_restart_pending(): the update
                                   ended UPDATED, the panel restarts      */
    bool         armed;       /**< ARMED or an arm waiting                */
    bool         supply;      /**< the supply's output on or coming       */
    bool         run;         /**< a log run open                         */
    bool         drawing;     /**< the board drawing's fetch              */
    bool         iomcu;       /**< the IOmcu's update                     */
    bool         installing;  /**< the panel's download or install        */
    bool         radio_up;    /**< !wifi_access_down()                    */
    bool         ble_starting; /**< panel_ble_state() is STARTING         */
    bool         device;      /**< a wireless device's update runs        */
    bool         prog;        /**< fw_c6_prog_open(): a programmer holds a
                                   port or a session's start is claimed   */
} fw_c6_feed_t;

/**
 * @brief The row's state, in this order: no image, a bad image, an update
 *        running, a restart due (BLOCKED, FW_C6_WHY_RESTART), a failed link,
 *        then the bench's reasons in fw_c6_why_t's order; else REINSTALL
 *        when the C6 reports the carried version and FW_C6_BUILD
 *        (fw_c6_build_ok()), else READY.
 *
 * From an update's end UPDATED to the restart the C6 still reports the
 * version it ran before: the row is BLOCKED for that time, so no hold starts
 * a second transfer the restart would cut.
 *
 * A C6 that reported no version is offered the update: the shipped
 * firmware does not answer the version request.
 *
 * @param f   the feed; NULL is FW_C6_ROW_NO_IMAGE
 * @param why receives the reason for FW_C6_ROW_BLOCKED, else FW_C6_WHY_NONE;
 *            may be NULL
 * @return the row's state
 */
fw_c6_row_t fw_c6_row(const fw_c6_feed_t *f, fw_c6_why_t *why);

/**
 * @brief Whether the C6 runs this tree's rcbench build: it reported a
 *        version and FW_C6_BUILD with it.
 * @param known whether the C6 reported a version
 * @param build the build it reported; -1 for none
 * @return true for a reported version with FW_C6_BUILD
 */
static inline bool fw_c6_build_ok(bool known, int32_t build)
{
    return known && build == FW_C6_BUILD;
}

/* ----------------------------------------------- the link's start failure */

/**
 * @brief The largest block of DMA-capable internal RAM, bytes, below which
 *        a start of the link that failed counts as FW_C6_LINK_NO_RAM.
 *
 * The SDIO host's start of the C6 as a card allocates a 512-byte aligned
 * DMA buffer (ESP-IDF's sdmmc_allocate_aligned_buf()), and esp_hosted a
 * DMA buffer per packet after it, up to its 1,600-byte transfer size.
 * 4,096 bytes hold the first and two of the others.  A 0.24.1-rc2 panel
 * left 608 bytes in one block and its start failed with
 * "sdmmc_allocate_aligned_buf: not enough mem".
 */
#define FW_C6_LINK_RAM_MIN 4096u

/** @brief Why the link to the C6 failed. */
typedef enum {
    FW_C6_LINK_OK = 0,     /**< it has not failed                         */
    FW_C6_LINK_NO_ANSWER,  /**< the C6 did not answer at the link's start  */
    FW_C6_LINK_NO_RAM,     /**< the start failed with DMA-capable internal
                                RAM under FW_C6_LINK_RAM_MIN in one block:
                                the panel could not start the card         */
    FW_C6_LINK_LOST,       /**< esp_hosted reported the link failed later  */
} fw_c6_link_t;

/**
 * @brief Why a link failed, from when and the RAM left.
 * @param at_start    the failure ended the link's start: the C6's start
 *                    event did not come
 * @param dma_largest the smallest of the largest DMA-capable internal
 *                    blocks measured before the start and after the
 *                    failure, bytes
 * @return FW_C6_LINK_NO_RAM for a start with under FW_C6_LINK_RAM_MIN,
 *         FW_C6_LINK_NO_ANSWER for another start, FW_C6_LINK_LOST later
 */
fw_c6_link_t fw_c6_link_judge(bool at_start, uint32_t dma_largest);

/** @brief How the panel started, for the C6 link's failure policy. */
typedef enum {
    FW_C6_BOOT_NORMAL = 0, /**< a start with Bluetooth LE                  */
    FW_C6_BOOT_RETRY,      /**< the restart after a link failure before
                                Wi-Fi came up: Bluetooth LE stays off     */
} fw_c6_boot_t;

/** @brief What a failed C6 link leads to. */
typedef enum {
    FW_C6_FAIL_HOLD = 0,   /**< the C6 stays in reset until the panel
                                restarts                                  */
    FW_C6_FAIL_RETRY,      /**< the C6 stays in reset, and the panel
                                restarts once, FW_C6_BOOT_RETRY: the C6 is
                                reset again and Wi-Fi gets the link       */
} fw_c6_fail_t;

/**
 * @brief The policy for a C6 link that failed: at its start (the C6 did not
 *        answer) or later (esp_hosted's TRANSPORT_FAILURE).
 *
 * A failure before Wi-Fi first came up in a normal start, Bluetooth LE's
 * start included, gets one restart with Bluetooth LE off.  A failure in
 * that restart's session, and every failure after Wi-Fi came up, holds the
 * C6 in reset until the panel restarts: never a second restart for it.
 *
 * @param boot        how this start began
 * @param wifi_was_up esp_wifi_start() succeeded once since the start
 * @return what follows
 */
fw_c6_fail_t fw_c6_on_link_fail(fw_c6_boot_t boot, bool wifi_was_up);

/** @brief What may hold off the FW_C6_FAIL_RETRY restart, read once a
 *         frame. */
typedef struct {
    bool armed;        /**< ARMED, an arm waiting or an ARM queued        */
    bool supply;       /**< the supply's output or PROG 5V on or coming   */
    bool c6_update;    /**< the C6's own update runs or its step is out  */
    bool iomcu_update; /**< the IOmcu's update, or the BUY of an image   */
    bool install;      /**< the panel's own download or install          */
    bool device;       /**< a wireless device's update                   */
    bool image;        /**< a device image's download or card read       */
    bool programmer;   /**< a servo or ESC programmer holds a port on the
                            IOmcu or on a node, or a start is claimed    */
    bool log_run;      /**< a run's log or a servo run's files are open  */
    bool card;         /**< a card job (FILES, the page's write, a
                            screenshot or logic analyser save) runs      */
    bool drawing;      /**< the board drawing is fetched or kept         */
    bool backup;       /**< a settings backup or restore runs            */
    bool printing;     /**< a label print runs                           */
} fw_c6_bench_t;

/** @brief The first thing that holds the restart off, in this order. */
typedef enum {
    FW_C6_BUSY_NONE = 0, /**< nothing: the restart may go */
    FW_C6_BUSY_ARMED,    /**< ARMED, or an arm waiting */
    FW_C6_BUSY_SUPPLY,   /**< the supply or PROG 5V on, or coming on */
    FW_C6_BUSY_C6_UPDATE, /**< the C6's own update */
    FW_C6_BUSY_IOMCU_UPDATE, /**< the IOmcu's update or its BUY */
    FW_C6_BUSY_INSTALL,      /**< the panel's download or install */
    FW_C6_BUSY_DEVICE,       /**< a wireless device's update */
    FW_C6_BUSY_IMAGE,        /**< a device image on its way to the panel */
    FW_C6_BUSY_PROGRAMMER,   /**< a programmer holds a port, or claims one */
    FW_C6_BUSY_LOG_RUN,      /**< a run's log or files are open */
    FW_C6_BUSY_CARD,         /**< a card job runs */
    FW_C6_BUSY_DRAWING,      /**< the board drawing is fetched or kept */
    FW_C6_BUSY_BACKUP,       /**< a settings backup or restore */
    FW_C6_BUSY_PRINTING,     /**< a label print */
} fw_c6_busy_t;

/**
 * @brief Whether the bench holds the FW_C6_FAIL_RETRY restart off: the
 *        restart stops the heartbeat, cuts every transfer and closes no
 *        file, so it waits for none of these to run.
 * @param b the bench; NULL is FW_C6_BUSY_ARMED (never restart blind)
 * @return the first blocker in fw_c6_busy_t's order, FW_C6_BUSY_NONE when
 *         the restart may go
 */
fw_c6_busy_t fw_c6_bench_busy(const fw_c6_bench_t *b);

/** @brief The mark a FW_C6_FAIL_RETRY restart leaves in memory the restart
 *         keeps: FW_C6_MARK_MAGIC and its complement. */
#define FW_C6_MARK_MAGIC 0x43365254u

/** @brief The restart's mark, in RAM that a software restart keeps and a
 *         power-up fills with whatever the cells hold. */
typedef struct {
    uint32_t magic; /**< FW_C6_MARK_MAGIC when set        */
    uint32_t check; /**< its complement when set          */
} fw_c6_mark_t;

/**
 * @brief Set the mark, right before the FW_C6_FAIL_RETRY restart.
 * @param m the mark
 */
void fw_c6_mark_set(fw_c6_mark_t *m);

/**
 * @brief Read the mark at the start and clear it: the start after that one
 *        is a normal start again, so every start gets its own retry.
 * @param m        the mark
 * @param sw_reset the start follows a software restart (esp_restart());
 *                 a power-up, a watchdog or a panic reads NORMAL whatever
 *                 the cells hold
 * @return FW_C6_BOOT_RETRY for a set mark after a software restart
 */
fw_c6_boot_t fw_c6_mark_take(fw_c6_mark_t *m, bool sw_reset);

/* ------------------------------------------------------------ the update */

/** @brief A step the panel runs on the C6. */
typedef enum {
    FW_C6_ACT_NONE = 0,  /**< none */
    FW_C6_ACT_LINK,      /**< c6_link_up(), then c6_link_version()        */
    FW_C6_ACT_BEGIN,     /**< esp_hosted_slave_ota_begin()                */
    FW_C6_ACT_WRITE,     /**< esp_hosted_slave_ota_write() over offset, len,
                              FW_C6_CHUNK at a time                       */
    FW_C6_ACT_END,       /**< esp_hosted_slave_ota_end(): the C6's check   */
    FW_C6_ACT_ACTIVATE,  /**< esp_hosted_slave_ota_activate()              */
    FW_C6_ACT_CLOSE,     /**< esp_hosted_slave_ota_end() after a failed
                              write: releases the C6's OTA handle; an
                              incomplete image fails its check            */
} fw_c6_act_t;

/** @brief One step to run, from fw_c6_ota_next(). */
typedef struct {
    fw_c6_act_t act;      /**< what to run                                */
    uint32_t    gen;      /**< the update it belongs to: its answer's gen */
    uint32_t    offset;   /**< WRITE: first byte of the image             */
    uint32_t    len;      /**< WRITE: bytes, at most FW_C6_RUN_BYTES      */
} fw_c6_step_t;

/** @brief Where an update is. */
typedef enum {
    FW_C6_PH_IDLE = 0,    /**< none ran since the start */
    FW_C6_PH_LINK,        /**< FW_C6_ACT_LINK in a call */
    FW_C6_PH_BEGIN,       /**< FW_C6_ACT_BEGIN in a call */
    FW_C6_PH_WRITE,       /**< the image, piece by piece */
    FW_C6_PH_END,         /**< FW_C6_ACT_END in a call */
    FW_C6_PH_ACTIVATE,    /**< FW_C6_ACT_ACTIVATE in a call */
    FW_C6_PH_CLOSE,       /**< FW_C6_ACT_CLOSE after a failed write */
    FW_C6_PH_ENDED,       /**< the result says how */
} fw_c6_phase_t;

/** @brief How an update ended. */
typedef enum {
    FW_C6_RES_NONE = 0,  /**< under way, or none ran */
    FW_C6_RES_UPDATED,   /**< the C6 took the image; the panel restarts   */
    FW_C6_RES_NO_LINK,   /**< the C6 did not answer at link-up            */
    FW_C6_RES_REFUSED,   /**< the begin call failed: no OTA over SDIO      */
    FW_C6_RES_NO_ANSWER, /**< a step passed its limit                      */
    FW_C6_RES_WRITE,     /**< a write failed                               */
    FW_C6_RES_VERIFY,    /**< the end call failed: the C6's image check    */
    FW_C6_RES_ACTIVATE,  /**< the activate call failed                     */
} fw_c6_res_t;

/** @brief The update's state. */
typedef struct {
    fw_c6_phase_t phase;      /**< where it is                             */
    fw_c6_res_t   result;     /**< once ENDED                              */
    int32_t       error;      /**< the failing call's error, 0 for none    */
    fw_c6_phase_t failed_in;  /**< the phase that ended it, for the log    */
    uint32_t      gen;        /**< counts the updates started              */
    uint32_t      total;      /**< the image's bytes                       */
    uint32_t      done;       /**< bytes the C6 took                       */
    fw_version_t  carried;    /**< the image's version                     */
    bool          known;      /**< LINK: the C6 reported its version       */
    fw_version_t  running;    /**< LINK: that version                      */
    bool          issued;     /**< the phase's step is out                 */
    uint32_t      since_ms;   /**< when it went out                        */
    uint32_t      step_len;   /**< WRITE: its length                       */
    fw_c6_res_t   close_for;  /**< CLOSE: the result after it              */
} fw_c6_ota_t;

/**
 * @brief Nothing started.
 * @param o the update
 */
void fw_c6_ota_init(fw_c6_ota_t *o);

/**
 * @brief Starts an update of an image of @p total bytes, version
 *        @p carried, at @p now_ms: the LINK step is next.
 * @param o       the update
 * @param total   the image's bytes, 1 to FW_C6_SLOT_BYTES
 * @param carried its version
 * @param now_ms  now, ms
 * @return false, and nothing changes, while one runs or for @p total out
 *         of range
 */
bool fw_c6_ota_start(fw_c6_ota_t *o, uint32_t total, fw_version_t carried,
                     uint32_t now_ms);

/**
 * @brief The next step to run, once: the phase's step is marked out at
 *        @p now_ms and its limit runs from there.
 * @param o      the update
 * @param now_ms now, ms
 * @param step   receives the step
 * @return true when a step is to be run now
 */
bool fw_c6_ota_next(fw_c6_ota_t *o, uint32_t now_ms, fw_c6_step_t *step);

/**
 * @brief The answer to the step out.
 * @param o       the update
 * @param gen     the step's gen; another update's is ignored
 * @param err     0 for success, else the call's error
 * @param known   LINK: the C6 reported its version
 * @param running LINK: that version
 * @return true when the answer was taken
 */
bool fw_c6_ota_answer(fw_c6_ota_t *o, uint32_t gen, int32_t err, bool known,
                      fw_version_t running);

/**
 * @brief Time passed: a step out for its phase's limit or longer ends the
 *        update FW_C6_RES_NO_ANSWER (CLOSE: the result it closes for).
 * @param o      the update
 * @param now_ms now, ms
 */
void fw_c6_ota_tick(fw_c6_ota_t *o, uint32_t now_ms);

/**
 * @brief A phase's step limit.
 * @param ph the phase
 * @return the limit in ms; 0 for IDLE and ENDED
 */
uint32_t fw_c6_ota_limit_ms(fw_c6_phase_t ph);

/**
 * @brief Whether an update runs: from the start to its end.
 * @param o the update; NULL is false
 * @return true between fw_c6_ota_start() and ENDED
 */
bool fw_c6_ota_active(const fw_c6_ota_t *o);

/**
 * @brief The share of the image the C6 took.
 * @param o the update; NULL is 0
 * @return 0 to 100
 */
unsigned fw_c6_ota_percent(const fw_c6_ota_t *o);

/* ------------------------------------------ what the bench may not start */

/** @brief What is asked of the bench while a C6 update may be running. */
typedef enum {
    FW_C6_ASK_OFF = 0,     /**< an OFF, a DISARM, a STOP, a session's
                                LEAVE, CLEAR or CLOSE                      */
    FW_C6_ASK_ARM,         /**< a switch to ARMED                          */
    FW_C6_ASK_SUPPLY_ON,   /**< the supply's OUTPUT ON                     */
    FW_C6_ASK_PROG5V_ON,   /**< the PROG ports' 5V ON                      */
    FW_C6_ASK_SESSION,     /**< a programmer session's start: a port taken
                                or powered (KST, Hitec, ESC)               */
} fw_c6_ask_t;

/**
 * @brief Whether @p ask is refused because of the C6 radio's update.
 *
 * A successful update ends in a restart of the panel: the heartbeat stops
 * and the IOmcu switches every output off.  So from the update's start to
 * that restart (@p busy) nothing that arms, powers an output or takes a
 * programming port is started.  What switches off or gives a port back is
 * never refused.
 *
 * @param busy the update runs, a step of it is still in a call, or its
 *             restart is due
 * @param ask  what is asked
 * @return true when the ask is refused; the caller says why
 */
bool fw_c6_refuses(bool busy, fw_c6_ask_t ask);

/** @brief Which update runs, for the asks it refuses (fw_upd_refuses()). */
typedef enum {
    FW_UPD_NONE = 0, /**< no update runs                                   */
    FW_UPD_C6,       /**< the C6 radio's, from its start to the restart   */
    FW_UPD_IOMCU,    /**< the IOmcu's, or the BUY of an image on trial     */
    FW_UPD_DIAL,     /**< the Dial's, from its hold to its end             */
    FW_UPD_PNODE,    /**< the power node's, from its hold to its end       */
    FW_UPD_BAL,      /**< the balance node's, from its hold to its end     */
} fw_upd_t;

/**
 * @brief The update that runs, the one a refusal names.  One update runs at
 *        a time; were two to read busy, the C6's comes first, then the
 *        IOmcu's, then a device's.
 * @param c6     the C6 radio's update runs or its restart is due
 * @param iomcu  the IOmcu's update or its BUY runs
 * @param device the wireless device whose update runs, FW_UPD_DIAL,
 *               FW_UPD_PNODE or FW_UPD_BAL; FW_UPD_NONE for none
 * @return the update; FW_UPD_NONE when none runs
 */
fw_upd_t fw_upd_running(bool c6, bool iomcu, fw_upd_t device);

/**
 * @brief Whether @p ask is refused because an update runs.
 *
 * Every update refuses what fw_c6_refuses() refuses under the C6's update:
 * the C6's ends in a restart of the panel, the IOmcu's in a restart of the
 * IOmcu, and a wireless device's holds the device's own link (the Dial's
 * stop, the nodes' readings) until its end.  What switches off or gives a
 * port back is never refused.
 *
 * @param running the update that runs (fw_upd_running())
 * @param ask     what is asked
 * @return true when the ask is refused; the caller names @p running
 */
bool fw_upd_refuses(fw_upd_t running, fw_c6_ask_t ask);

/* ----------------------------------- a programmer session and the update */

/** @brief How long a session's start counts as a held port before the
 *         link's status shows the port taken, ms: above one unanswered
 *         exchange of LINK_HOST_TIMEOUT_MS (1000ms) and the status read
 *         after it. */
#define FW_C6_PROG_CLAIM_MS 2000u

/**
 * @brief A programmer session's start, claimed before the port reads taken.
 *
 * The update and a session exclude each other, and they start on two tasks.
 * Each side first publishes its own flag and then reads the other's:
 *
 * - the control task, on a session's start: fw_c6_prog_claim() and the
 *   published fw_c6_prog_open(), then fw_c6_refuses(busy,
 *   FW_C6_ASK_SESSION);
 * - the render side, on the update's hold: busy published, then
 *   fw_c6_row() with fw_c6_feed_t.prog.
 *
 * The side that publishes and reads before the other publishes starts, and
 * the other is refused.  When both publish before either reads, the first
 * to read is refused; the second starts only if the first has withdrawn its
 * flag by then.  Never do both start.
 */
typedef struct {
    bool     on;        /**< a start is claimed                            */
    uint32_t since_ms;  /**< when                                          */
} fw_c6_prog_t;

/**
 * @brief A session's start is about to be judged: counts as a held port
 *        from here.
 * @param c      the claim
 * @param now_ms now, ms
 */
void fw_c6_prog_claim(fw_c6_prog_t *c, uint32_t now_ms);

/**
 * @brief The start was refused: the claim ends.
 * @param c the claim
 */
void fw_c6_prog_release(fw_c6_prog_t *c);

/**
 * @brief Whether a programmer counts as holding a port for the update's
 *        gates: the link says a port is taken, or a start was claimed less
 *        than FW_C6_PROG_CLAIM_MS ago.
 *
 * A port that reads taken ends the claim: from there the link's status
 * decides alone.
 *
 * @param c      the claim
 * @param taken  the link's status says a programmer holds a port
 * @param now_ms now, ms
 * @return true while a port is held or a start is claimed
 */
bool fw_c6_prog_open(fw_c6_prog_t *c, bool taken, uint32_t now_ms);

/* ------------------------------------------- the restart after a success */

/** @brief From an update's end UPDATED to the restart at the earliest, ms:
 *         the alert shows that long. */
#define FW_C6_RESTART_MS 3000u
/** @brief While the restart waits for the bench: the alert that says so is
 *         posted again after this long, ms. */
#define FW_C6_RESTART_TELL_MS 30000u

/** @brief The restart after an update that ended UPDATED. */
typedef struct {
    bool     due;      /**< an update ended UPDATED: a restart is owed     */
    bool     noted;    /**< the run note is written                        */
    bool     shown;    /**< FW_C6_RESTART_MS have passed since the end     */
    bool     told;     /**< the alert "the restart waits" was posted       */
    uint32_t since_ms; /**< the update's end                               */
    uint32_t told_ms;  /**< when the alert was last posted                 */
} fw_c6_restart_t;

/** @brief What fw_c6_restart_step() asks of the caller in this frame. */
typedef enum {
    FW_C6_RST_IDLE = 0,  /**< no restart is owed                           */
    FW_C6_RST_NOTE,      /**< write the update run's note now, once        */
    FW_C6_RST_SHOWING,   /**< the bench is quiet; the alert still shows    */
    FW_C6_RST_TELL,      /**< the bench is not quiet: post the alert that
                              the restart waits                            */
    FW_C6_RST_WAITING,   /**< the bench is not quiet; nothing to do        */
    FW_C6_RST_GO,        /**< restart the panel now                        */
} fw_c6_rst_t;

/**
 * @brief An update ended UPDATED at @p now_ms: the note and the restart are
 *        owed from here.
 * @param r      the restart
 * @param now_ms now, ms
 */
void fw_c6_restart_due(fw_c6_restart_t *r, uint32_t now_ms);

/**
 * @brief Whether a restart is owed.
 * @param r the restart; NULL is false
 * @return true from fw_c6_restart_due() on
 */
bool fw_c6_restart_pending(const fw_c6_restart_t *r);

/**
 * @brief One frame of the wait for the restart.
 *
 * The run note is a write to the panel's flash and the restart stops the
 * heartbeat, so neither happens while the bench is not @p quiet.  The note
 * is asked for in the first quiet frame, once.  The restart is asked for in
 * a quiet frame after the note, FW_C6_RESTART_MS after the update's end at
 * the earliest.  A frame that is not quiet asks for the alert once, and
 * again every FW_C6_RESTART_TELL_MS.
 *
 * @param r      the restart
 * @param quiet  flash_gate_open() holds, no other flash writer runs and no
 *               programmer holds a port
 * @param now_ms now, ms
 * @return what the caller does in this frame
 */
fw_c6_rst_t fw_c6_restart_step(fw_c6_restart_t *r, bool quiet,
                               uint32_t now_ms);

/**
 * @brief Whether the C6 running @p v has the activate call (2.6.0 or later).
 * @param known whether the C6 reported a version; false is no
 * @param v     the version
 * @return true from FW_C6_ACTIVATE_MAJOR.FW_C6_ACTIVATE_MINOR.0 on
 */
bool fw_c6_has_activate(bool known, fw_version_t v);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_FW_C6_H */
