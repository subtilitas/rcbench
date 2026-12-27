/**
 * @file
 * @brief The logic analyser image (rcbench-iomcu-la) on boards 1 and 2.
 *
 * The image carries the link, the IOmcu's firmware update and the bench
 * logic analyser (la_hw.h), and nothing else: no output, no programming
 * port, no supply, no sensor bus, no phase tap.  Every pin of the board
 * starts and stays in its reset state until a capture takes it as an input.
 * The panel installs it over the update pages like any IOmcu image and goes
 * back to the normal image the same way.
 *
 * IDENTITY reports LINK_CAP_LA_IMAGE alone, and LINK_ID_HARDWARE the board
 * as the normal image does.  STATUS reports IDLE, or FAILSAFE while the
 * link is silent, and the faults LINK_SILENT and WATCHDOG.  CONTROL takes
 * CLEAR and refuses every non-zero ARM with NOT_ARMED; that ARM still ends
 * a running capture and keeps its data, as an ARM does in every rule of the
 * logic analyser.  The link's failsafe leaves the capture running and is
 * counted (`offs`).
 *
 * LA_CTL and LA_DATA (iomcu_la.h) start, stop and clear a capture and carry
 * it to the panel; LA_CTL refuses ARM while CONTROL's ARM was asked and
 * during an update.
 *
 * The loop's watchdog (loop_watch.h) runs as in the normal image.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "pico/stdlib.h"

#include "hardware/structs/watchdog.h"
#include "hardware/watchdog.h"

#include "iomcu.h"

#include "iomcu_link.h"
#include "iomcu_la.h"
#include "iomcu_pins.h"
#include "la_hw.h"
#include "link_control.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_la.h"
#include "link_pages_status.h"
#include "link_pages_update.h"
#include "link_version.h"
#include "loop_watch.h"
#include "rcbench_version.h"
#include "reset_cause.h"
#include "update_hw.h"
#if IOMCU_CONSOLE
#include "console_hw.h"
#include "link_pages_console.h"
#endif

#if IOMCU_BOARD_RSN
#error "rcbench-iomcu-la: boards 1 and 2 only"
#endif

/* ------------------------------------------------------------- the state */

/* What the link's transport (iomcu_can.c, iomcu_uart.c) reads and counts;
 * iomcu.h declares them. */
link_dev_t      s_dev;
heartbeat_mon_t s_beat;
uint32_t        s_frames;
uint32_t        s_refused;
pass_stats_t    s_pass;

loop_watch_t    s_loop_watch; /**< the watchdog on the main loop */

/** @brief The register images of IDENTITY, STATUS and CONTROL. */
typedef struct {
    uint16_t identity[LINK_ID_ALL];  /**< IDENTITY */
    uint16_t status[LINK_ST_COUNT];  /**< STATUS, as of the last pass */
    uint16_t control[LINK_CT_COUNT]; /**< CONTROL, as stored */
} la_regs_t;

static la_regs_t s_regs; /**< the pages' registers */

/** @brief A non-zero ARM was written since the last pass. */
static bool s_arm_ask;

/* -------------------------------------------------------------- the pages */

/**
 * @brief Reads IDENTITY.
 * @param ctx unused
 * @param off the first register
 * @param n   registers
 * @param out receives them
 */
static void ident_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &s_regs.identity[off], (size_t)n * sizeof(uint16_t));
}

/**
 * @brief Reads STATUS.
 * @param ctx unused
 * @param off the first register
 * @param n   registers
 * @param out receives them
 */
static void stat_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &s_regs.status[off], (size_t)n * sizeof(uint16_t));
}

/**
 * @brief Reads CONTROL.
 * @param ctx unused
 * @param off the first register
 * @param n   registers
 * @param out receives them
 */
static void ctl_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    memcpy(out, &s_regs.control[off], (size_t)n * sizeof(uint16_t));
}

/**
 * @brief Writes CONTROL: link_control_write() with no arm allowed.  A
 *        non-zero ARM is refused with NOT_ARMED and asks the capture to
 *        end; a CLEAR leaves the failsafe and ends the WATCHDOG fault.
 * @param ctx unused
 * @param off the first register
 * @param n   registers
 * @param in  their values
 * @return 0, or a link_nack_t
 */
static uint8_t ctl_write(void *ctx, uint8_t off, uint8_t n,
                         const uint16_t *in)
{
    (void)ctx;
    if (off <= LINK_CT_ARM && (uint32_t)off + n > LINK_CT_ARM
        && in[LINK_CT_ARM - off] != 0u) {
        s_arm_ask = true;
    }
    bool cleared = false;
    const uint8_t nack = link_control_write(s_regs.control, off, n, in,
                                            false, &cleared);
    loop_watch_control(&s_loop_watch, off, n, nack);
    if (nack == 0u && cleared) {
        /* The pass's clock as the dispatcher recorded it (safety_gate.c). */
        link_dev_clear_failsafe(&s_dev, s_dev.last_request_ms);
    }
    return nack;
}

/**
 * @brief Writes LA_CTL: ARM is refused while an ARM was asked on CONTROL
 *        since the last pass, in this batch of frames included, and while
 *        an update session or an image on trial holds the IOmcu.
 * @param ctx unused
 * @param off the first register
 * @param n   registers
 * @param in  their values
 * @return 0, or a link_nack_t
 */
static uint8_t lactl_write(void *ctx, uint8_t off, uint8_t n,
                           const uint16_t *in)
{
    (void)ctx;
    const la_gate_t g = { .armed = s_arm_ask,
                          .update = update_hw_holds_arm() };
    return lap_ctl_write(off, n, in, &g);
}

/** @brief The pages this image serves. */
static const link_page_t k_pages[] = {
    { LINK_PAGE_IDENTITY, LINK_ID_ALL,   ident_read, NULL },
    { LINK_PAGE_STATUS,   LINK_ST_COUNT, stat_read,  NULL },
    { LINK_PAGE_CONTROL,  LINK_CT_COUNT, ctl_read,   ctl_write },
    { LINK_PAGE_UPDATE_CTL,  LINK_UPD_COUNT,      update_hw_ctl_read,
      update_hw_ctl_write },
    { LINK_PAGE_UPDATE_DATA, LINK_UPD_DATA_COUNT, update_hw_data_read,
      update_hw_data_write },
    { LINK_PAGE_LA_CTL,  LINK_LC_COUNT, lap_ctl_read,  lactl_write },
    { LINK_PAGE_LA_DATA, LINK_LD_COUNT, lap_data_read, lap_data_write },
#if IOMCU_CONSOLE
    /* The console's bytes over the link; debug builds only. */
    { LINK_PAGE_CONSOLE, LINK_CN_PAGE_REGS, console_hw_page_read,
      console_hw_page_write },
#endif
};

/* ---------------------------------------------------------------- the loop */

/**
 * @brief STATUS as of this pass.
 */
static void status_fill(void)
{
    const bool silent = s_dev.failsafe;
    uint16_t faults = loop_watch_fault(&s_loop_watch);

    if (s_dev.silent) {
        faults |= (uint16_t)LINK_FAULT_LINK_SILENT;
    }
    s_regs.status[LINK_ST_STATE] =
        (uint16_t)(silent ? LINK_STATE_FAILSAFE : LINK_STATE_IDLE);
    s_regs.status[LINK_ST_FAULTS] = faults;
    const uint32_t up = (uint32_t)to_ms_since_boot(get_absolute_time());
    s_regs.status[LINK_ST_UPTIME_MS_LO] = (uint16_t)(up & 0xFFFFu);
    s_regs.status[LINK_ST_UPTIME_MS_HI] = (uint16_t)(up >> 16);
    s_regs.status[LINK_ST_FRAMES_LO] = (uint16_t)(s_frames & 0xFFFFu);
    s_regs.status[LINK_ST_FRAMES_HI] = (uint16_t)(s_frames >> 16);
    uint16_t crc_errors = 0, resyncs = 0;
    iomcu_link_wire_errors(&crc_errors, &resyncs);
    s_regs.status[LINK_ST_CRC_ERRORS] = crc_errors;
    s_regs.status[LINK_ST_RESYNCS]    = resyncs;
    s_regs.status[LINK_ST_REFUSED_LO] = (uint16_t)(s_refused & 0xFFFFu);
    s_regs.status[LINK_ST_REFUSED_HI] = (uint16_t)(s_refused >> 16);
}

/**
 * @brief Why this start happened, as far as the loop's watchdog needs it:
 *        its own mark in SCRATCH0 with a reboot the watchdog caused.
 *        SCRATCH0 is zeroed, as reset_start() does in the normal image.
 *
 * @return RESET_CAUSE_LOOP_WATCHDOG, or RESET_CAUSE_UNKNOWN.
 */
static reset_cause_t start_cause(void)
{
    const bool loop = watchdog_hw->scratch[0] == RESET_WD_LOOP_MARK
                      && watchdog_enable_caused_reboot();
    watchdog_hw->scratch[0] = 0u;
    return loop ? RESET_CAUSE_LOOP_WATCHDOG : RESET_CAUSE_UNKNOWN;
}

/**
 * @brief The watchdog's feed point at the top of every pass.
 */
static void loop_watch_feed(void)
{
    switch (loop_watch_pass(&s_loop_watch, update_hw_on_trial())) {
    case LOOP_WATCH_ENABLE:
        watchdog_hw->scratch[0] = RESET_WD_LOOP_MARK;
        watchdog_enable(LOOP_WATCH_PERIOD_MS, true);
        break;
    case LOOP_WATCH_FEED:
        watchdog_update();
        break;
    case LOOP_WATCH_NONE:
    default:
        break;
    }
}

/**
 * @brief The watchdog's feed point before a flash window of the update.
 */
static void loop_watch_feed_window(void)
{
    if (loop_watch_window(&s_loop_watch) == LOOP_WATCH_FEED) {
        watchdog_update();
    }
}

/**
 * @brief Whether flash may not be written now: never, nothing here drives.
 *
 * @return true when flash may not be written now
 */
static bool flash_busy(void)
{
    return false;
}

/**
 * @brief Before the update's restart: the queued frames out and the
 *        watchdog's mark taken back.
 */
static void restart_prepare(void)
{
    iomcu_link_drain();
    if (loop_watch_handover(&s_loop_watch)) {
        watchdog_hw->scratch[0] = 0u;
    }
}

/**
 * @brief Boots the LA image, then runs the main loop.
 *
 * @return Does not return.
 */
int main(void)
{
    stdio_init_all();
    loop_watch_init(&s_loop_watch, IOMCU_CONSOLE != 0, start_cause());
    out_store_before_window(loop_watch_feed_window);

    s_regs.identity[LINK_ID_PROTOCOL_MAJOR] = LINK_PROTOCOL_MAJOR;
    s_regs.identity[LINK_ID_PROTOCOL_MINOR] = LINK_PROTOCOL_MINOR;
    s_regs.identity[LINK_ID_FIRMWARE_MAJOR] = RCBENCH_VERSION_MAJOR;
    s_regs.identity[LINK_ID_FIRMWARE_MINOR] = RCBENCH_VERSION_MINOR;
    s_regs.identity[LINK_ID_FIRMWARE_PATCH] = RCBENCH_VERSION_PATCH;
    s_regs.identity[LINK_ID_FIRMWARE_RC]    = RCBENCH_VERSION_RC;
    s_regs.identity[LINK_ID_HARDWARE]       = IOMCU_BOARD_ID;
    s_regs.identity[LINK_ID_CAPABILITIES]   = (uint16_t)LINK_CAP_LA_IMAGE;

    la_hw_init();
    lap_init();
    const uint32_t now0 = (uint32_t)to_ms_since_boot(get_absolute_time());
    update_hw_init(flash_busy, restart_prepare);
    link_dev_init(&s_dev, k_pages, count_of(k_pages), NULL, now0);
#if IOMCU_CONSOLE
    console_hw_init(&s_dev);
#endif
    iomcu_link_start();

    for (;;) {
        loop_watch_feed();
        const uint32_t now = (uint32_t)to_ms_since_boot(get_absolute_time());
        iomcu_link_service(now);
        iomcu_link_recover(now, false);
        update_hw_poll(now);
        /* The link's failsafe edge: counted, the capture goes on. */
        if (link_dev_tick(&s_dev, now)) {
            la_run_note_off(la_hw_run());
        }
        la_hw_pass(s_arm_ask);
        s_arm_ask = false;
        status_fill();
#if IOMCU_CONSOLE
        console_hw_pass();
#endif
    }
}
