/**
 * @file
 * @brief The panel's heartbeat input and the CAN bus: the controller and the
 * receive loop that answers the link's requests, the transport of boards 1
 * and 2 (iomcu_link.h); see iomcu.h for the other files.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"

#include "iomcu.h"

#include "can_selftest.h"
#include "can_txq.h"
#include "can_watch.h"
#include "iomcu_link.h"
#include "iomcu_pins.h"
#include "xl2515.h"

/* ------------------------------------------------------------ the heartbeat */

/**
 * @brief The panel's safety line, watched in firmware as well as in hardware.
 *
 * The retriggerable monostable that gates the outputs in hardware is on the
 * carriers of the servo node, boards 3 and 4 (docs/Safety.md).  On boards 1
 * and 2 this monitor is the whole check.
 * A ringing line, a short to a clock or a floating input next to a switching
 * supply look like edges.  heartbeat_mon_t knows the expected period and
 * rejects what cannot be the panel's control task edging every 20ms.
 *
 * The pin is sampled in the main loop rather than by an interrupt.  A pass
 * that turns over faster than HEARTBEAT_MIN_GAP_MS (4ms) cannot miss an
 * edge the monitor would accept.  An ISR (interrupt service routine) would
 * notice edges faster than the floor, which the monitor rejects anyway.
 *
 * The waits a pass can hold, with their bounds:
 *
 * - The 3s report to USB (Universal Serial Bus) stdio waits for nothing:
 *   one line a pass, and only with room for it in the transmit buffer
 *   (report_steps.h).  The boot lines and the store's lines use printf(),
 *   which waits for room for at most IOMCU_USB_STDOUT_WAIT_US (1,000us)
 *   after the host last took bytes; a store line comes only after a flash
 *   window, which waits until nothing drives.
 * - can_service() waits for no transmit buffer.  A reply is queued whole
 *   (can_txq.h) and leaves three frames per pass; a bus that accepts
 *   nothing costs no wait, and a batch still requested CAN_TXQ_STUCK_US
 *   (5000us) after its RTS is aborted with the rest of the queue.
 * - can_recover() waits for nothing: with nothing driven and the bus silent
 *   it reads or restarts the controller in steps of at most 32 bytes of
 *   SPI, 25.6us of clock at 10MHz, and the controller's settling times
 *   pass between passes (can_watch.h).
 * - The supply's UART send waits for nothing: a request of at most
 *   PDMINI_REQ_MAX (8) bytes goes whole into the PIO's transmit FIFO, or,
 *   without room for all of it, none of it goes (pd_uart_send()).
 * - A flash window of the output store stops this core for about 19ms.
 *
 * The heartbeat is lost when a pass runs past HEARTBEAT_MAX_GAP_MS (150ms).
 * The report's loop line gives the longest pass since the report before it
 * (pass_stats.h).
 */
bool s_beat_level;

void heartbeat_init(void)
{
    gpio_init(IOMCU_BEAT_PIN);
    gpio_set_dir(IOMCU_BEAT_PIN, GPIO_IN);
    /* Pulled down, so an unplugged or unpowered panel reads as a line that is
     * not edging rather than as one held high. */
    gpio_pull_down(IOMCU_BEAT_PIN);
    heartbeat_mon_init(&s_beat);
    s_beat_level = gpio_get(IOMCU_BEAT_PIN);
}


/* ------------------------------------------------------------ the CAN bus */

/**
 * @brief Whether the controller is set up: tried at boot, and by
 * can_recover() from the main loop when that failed or the set-up was lost.
 *
 * The controller either answers on SPI (Serial Peripheral Interface) or it
 * does not, and the datasheet guarantees the mode it wakes in, so this
 * distinguishes "no module fitted" and "SPI miswired" from anything on the
 * CAN (Controller Area Network) bus itself.
 *
 * The echo responder runs unconditionally.  It costs one register read per
 * loop, answers only frames addressed to a page the map does not use, and
 * runs at the lowest priority on the bus, so it stays in every build.
 */
bool     s_can_up;
uint32_t s_can_echoes; /**< echo frames answered since power-up */
/** @brief Receive overruns the controller reported since power-up. */
uint32_t s_can_overflows;
/**
 * @brief The controller's transmit buffers, as can_txq_pump() drives them
 * (xl2515.h).
 */
static const can_txq_ops_t k_txq_ops = {
    xl2515_status, xl2515_load, xl2515_request, xl2515_abort, NULL,
};

/**
 * @brief Every frame this end sends, queued whole per reply and sent by
 * can_txq_pump() at the end of each can_service(); see can_txq.h.
 */
can_txq_t s_can_txq;

/** @brief When the controller is set up again; see can_watch.h. */
static can_watch_t s_can_watch;

/** @brief The board has a controller and its crystal makes the bit rate:
 *         can_recover() has something to watch. */
static bool s_can_fitted;

/**
 * @brief When a frame was last taken out of the controller.
 *
 * can_service() empties both receive buffers every pass, so where this is
 * read it is the age of the last frame on the bus rather than of the last one
 * collected.  The flash windows are opened against it: this core answers
 * nothing while it writes, and the two buffers hold 260us of frames.  Zero
 * until the first frame, so a board that has heard nothing since boot reads
 * as a quiet bus, which is what it has.
 */
uint32_t s_last_rx_ms;

void can_start(void)
{
    can_txq_init(&s_can_txq, &k_txq_ops);
#if !IOMCU_HAS_CAN
    /* No controller on this board: its pins are the node's port switch
     * enables (rsn_pins.h), and nothing here may touch them. */
    s_can_up = false;
    printf("rcbench-iomcu: no CAN controller on this board\n");
#else
    /* The controller, as can_watch_step() drives it (xl2515.h). */
    static const can_watch_ops_t k_watch_ops = {
        xl2515_look, xl2515_reset, xl2515_configure, NULL,
    };
    uint8_t cnf[3];
    s_can_fitted = xl2515_timing(IOMCU_CAN_BITRATE, cnf);
    s_can_up = s_can_fitted && xl2515_init(cnf);
    if (s_can_fitted) {
        can_watch_init(&s_can_watch, &k_watch_ops, cnf, s_can_up,
                       (uint32_t)to_ms_since_boot(get_absolute_time()));
    }
    printf("rcbench-iomcu: CAN %s at %u bit/s\n",
           s_can_up ? "up" : "DID NOT ANSWER (module fitted? SPI wiring?)",
           (unsigned)IOMCU_CAN_BITRATE);
#endif
}

/**
 * @brief Empties the receive buffers and answers each frame; can_service()
 * times it.
 *
 * One clock for the whole pass, handed in.  Every timeout is a wrap-safe
 * unsigned subtraction, so a last_request_ms stamped 1ms later than the
 * `now` that link_dev_tick() receives reads as 4,294,967,295ms of silence,
 * past every timeout there is.
 *
 * @param now  The pass's clock in ms.
 */
static void can_serve(uint32_t now)
{
    if (xl2515_take_overflow()) {
        ++s_can_overflows;
    }
    link_can_frame_t in, out;
    while (xl2515_recv(&in, &s_refused)) {
        s_last_rx_ms = now;
        if (can_selftest_echo(&in, &out)) {
            if (can_txq_put(&s_can_txq, &out, 1u)) {
                ++s_can_echoes;
            }
            continue;
        }
        /*
         * The far end asking what this end can see, so one console shows
         * both halves of a fault.
         */
        can_remote_status_t st;
        memset(&st, 0, sizeof(st));
        st.up = s_can_up;
        xl2515_errors(&st.tx_errors, &st.rx_errors, &st.flags);
        st.echoes    = (uint16_t)s_can_echoes;
        st.overflows = (uint16_t)s_can_overflows;
        if (can_selftest_status_reply(&in, &st, &out)) {
            (void)can_txq_put(&s_can_txq, &out, 1u);
            continue;
        }

        /*
         * Everything else is the link itself: a page request, answered by
         * the dispatcher, which has no transport in it.
         */
        link_msg_t req, reply;
        if (!link_can_decode_counted(&in, &req, &s_refused)) {
            continue;
        }
        ++s_frames;
        if (!link_dev_dispatch(&s_dev, &req, &reply, now)) {
            continue;
        }
        link_can_frame_t frames[LINK_CAN_MAX_FRAMES];
        const size_t n = link_can_encode(&reply, frames, LINK_CAN_MAX_FRAMES);
        /* Whole or not at all; one refused counts in the queue's dropped,
         * and the panel repeats the request after LINK_HOST_RETRY_MS. */
        (void)can_txq_put(&s_can_txq, frames, n);
    }
}

void can_service(uint32_t now)
{
    if (!s_can_up) {
        return;
    }
    const uint32_t t0 = time_us_32();
    can_serve(now);
    /* What this call queued, and what is left of the replies before it:
     * one status read, then up to three frames loaded and requested. */
    can_txq_pump(&s_can_txq, time_us_32());
    pass_stats_section(&s_pass, PASS_SEC_CAN, t0, time_us_32());
}

void can_recover(uint32_t now, bool driven)
{
    if (!s_can_fitted) {
        return;
    }
    const bool was = s_can_up;
    s_can_up = can_watch_step(&s_can_watch, (uint32_t)(now - s_last_rx_ms),
                              driven, now);
    if (was && !s_can_up) {
        /* The reset emptied the transmit buffers, and the panel has given
         * the queued answers up. */
        can_txq_clear(&s_can_txq);
    }
}

void can_drain(void)
{
    if (!s_can_up) {
        return;
    }
    /* Each pump moves the next batch on or, CAN_TXQ_STUCK_US after a
     * batch's RTS, aborts it and empties the queue.  At most 7 batches
     * (3 frames on the wire, then CAN_TXQ_DEPTH queued in 6), so at most
     * 35,000us on a bus that takes each batch just inside the stuck rule;
     * 7 x 465us = 3,255us on a bus that takes every frame.  Called on the
     * update's restart only, with arming held (update_hw_holds_arm()). */
    while (can_txq_busy(&s_can_txq)) {
        can_txq_pump(&s_can_txq, time_us_32());
    }
}

void can_wire_errors(uint16_t *crc_errors, uint16_t *resyncs)
{
    /* CAN finds and checks frame boundaries in silicon, so this end has no
     * CRC (cyclic redundancy check) or resync count of its own. */
    uint8_t tec = 0, rec = 0;
    if (s_can_up) {         /* a board without the controller reads 0 */
        xl2515_errors(&tec, &rec, NULL);
    }
    *crc_errors = rec;
    *resyncs    = tec;
}

void can_snap(report_snap_t *s)
{
    s->can_up = s_can_up;
    if (s_can_up) {
        s->bitrate  = IOMCU_CAN_BITRATE;
        s->requests = s_frames;
        s->echoes   = s_can_echoes;
        xl2515_errors(&s->tec, &s->rec, &s->eflg);
        s->tx_drop  = s_can_txq.dropped;
        s->txq_max  = can_txq_take_peak(&s_can_txq);
        s->overruns = s_can_overflows;
        s->restarts = s_can_watch.restarts;
    }
}
