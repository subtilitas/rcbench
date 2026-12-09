/**
 * @file
 * @brief The bench logic analyser's (LA) capture session: `la arm` checked
 *        against the bank and the pins, the pins taken and given back, the
 *        capture's data copied into the buffer pass by pass, the trigger,
 *        the end, and the finished capture read back as one byte stream.
 *
 * The session runs on a board through la_ops_t: the bank's state, the pins'
 * state, the pads, and a capture engine (a PIO program and its DMA on
 * boards 1 and 2, the pass-through capture's ring on board 3).  It holds no
 * pointer to hardware of its own.
 *
 * States: IDLE (no data), RUNNING, DONE (the data kept).  `la arm` from
 * IDLE or DONE starts a new capture and drops the old data.
 *
 * Arming.  la_run_arm() refuses while a capture runs, while the bank is not
 * SAFE (ARMED, an arm pending, an update session or an image on trial), on
 * every refusal of la_cfg_check(), and when the engine finds no PIO block or
 * DMA channel.  A selected pin the bench holds is watched: the session
 * neither takes nor touches it.  On a board with a PIO program every other
 * selected pin is taken: its pad is saved, made a plain input with the pull
 * asked for, and held against every page (la_ops_t::hold).  On a board that
 * reads a running ring no pin is taken.
 *
 * Every pass (la_run_pass()):
 * - an ARM request ends the capture at once with LA_END_ARMED; the data up
 *   to that pass is kept.  Arming wins: the session refuses nothing;
 * - a taken pin found driving (another function, its output enable on)
 *   ends it with LA_END_PIN; that pin is not set back, it has another owner;
 * - edge mode: the events since the last pass are copied out of the
 *   engine's ring.  The ring's last event read is kept; when its slot holds
 *   something else, the engine lapped the copy: @c overflow counts one,
 *   the copy goes on at the newest event.  A trigger that fired on the
 *   events of a copy that lapped is taken back;
 * - a state lost on a full FIFO or behind a channel's bus error
 *   (la_ops_t::stalled) counts one @c dropped; the UART trigger only counts the events of this drain
 *   and the next, where the gap can lie;
 * - every loss, a lap or a drop, ends in one place: a UART trigger drops
 *   the byte in progress and the pattern bytes seen (la_trig_lost()) and
 *   decodes on from the newest state;
 * - raw mode: the samples the engine has written are counted;
 * - a full buffer ends it with LA_END_FULL, the timeout with
 *   LA_END_TIMEOUT.
 * STOP and the failsafe change no LA pin and leave the capture running;
 * la_run_note_off() counts them for the record.
 *
 * A trigger the CPU evaluates names its event; the window after it holds
 * capacity - pre events from that event on.  A UART trigger fires at the
 * last byte's stop bit, so the events up to that bit are already stored
 * and count against the window after it; a window shorter than them keeps
 * fewer events before the trigger.
 *
 * At the end every taken pin returns to the pad state saved at arming, and
 * the hold clears in the same pass.  The CRC-32 of the byte stream is then
 * computed in slices of LA_RUN_CRC_SLICE bytes a pass.
 *
 * The byte stream (la_run_read()), oldest event first: edge mode, the
 * count stamps (32 bits, little-endian), then the count states (8 bits, or
 * 32 bits little-endian on board 3); raw mode, the samples as la_fmt.h
 * packs them, count x sample_bits / 8 bytes.
 *
 * Pure C, no SDK (software development kit).  Host-tested in
 * test_la_console.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_RUN_H
#define RCBENCH_LA_RUN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "la_cfg.h"
#include "la_fmt.h"
#include "la_trig.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes of the CRC-32 one pass computes after the end. */
#define LA_RUN_CRC_SLICE 512u
/** @brief A trigger event that names none: the trigger has not fired. */
#define LA_RUN_NO_EVENT 0xFFFFFFFFu
/** @brief A refusal line's size, with its end. */
#define LA_RUN_WHY_MAX 64u

/** @brief The session's state. */
typedef enum {
    LA_IDLE    = 0, /**< no capture and no data */
    LA_RUNNING = 1, /**< a capture runs */
    LA_DONE    = 2, /**< a capture ended; its data is kept */
} la_state_t;

/** @brief Why a capture ended. */
typedef enum {
    LA_END_NONE    = 0, /**< it has not ended */
    LA_END_FULL    = 1, /**< the buffer is full, or the window after the trigger */
    LA_END_STOP    = 2, /**< `la stop` */
    LA_END_ARMED   = 3, /**< an ARM request */
    LA_END_TIMEOUT = 4, /**< the timeout */
    LA_END_PIN     = 5, /**< a taken pin was found driving */
} la_end_t;

/** @brief The bank, as la_run_arm() checks it. */
typedef enum {
    LA_BANK_SAFE    = 0, /**< SAFE: the LA may arm */
    LA_BANK_ARMED   = 1, /**< a role is ARMED */
    LA_BANK_PENDING = 2, /**< an ARM request waits */
    LA_BANK_UPDATE  = 3, /**< an update session, or an image on trial */
} la_bank_t;

/** @brief What la_run_arm() gave. */
typedef enum {
    LA_ARM_OK      = 0, /**< the capture runs */
    LA_ARM_RUNNING = 1, /**< a capture runs already */
    LA_ARM_BANK    = 2, /**< the bank is not SAFE */
    LA_ARM_CFG     = 3, /**< la_cfg_check() refused */
    LA_ARM_ENGINE  = 4, /**< the engine refused */
    LA_ARM_ARG     = 5, /**< a NULL argument */
} la_arm_t;

/** @brief What the engine's start gave. */
typedef enum {
    LA_START_OK      = 0, /**< the capture runs */
    LA_START_NO_PIO  = 1, /**< no PIO block has room for the program */
    LA_START_NO_DMA  = 2, /**< no DMA channel is free */
    LA_START_NO_RING = 3, /**< the ring the board reads does not run */
} la_start_t;

/** @brief A pad as the driver saved it; the words are the driver's. */
typedef struct {
    uint32_t ctrl; /**< the driver's first word, such as the function */
    uint32_t pad;  /**< its second, such as the pad's register */
    uint32_t out;  /**< its third, such as the output latch */
} la_pad_t;

/**
 * @brief The engine's ring of edge events: 32-bit states and 32-bit
 *        stamps, written round and round, @c size a power of two.
 */
typedef struct {
    const volatile uint32_t *states; /**< the states */
    const volatile uint32_t *stamps; /**< the stamps */
    uint32_t size;                   /**< slots, a power of two */
    /**
     * @brief The ring ran before the capture (board 3's pass-through).  The
     *        capture starts at its head, and event 0 is its newest state at
     *        the time of arming.  Else the ring is cleared (0 and 0 in every
     *        slot) and the program pushes event 0.
     */
    bool live;
} la_ring_t;

/** @brief A board's hardware, as the session reaches it. */
typedef struct {
    /** @brief The bank's state. */
    la_bank_t (*bank)(void *ctx);
    /** @brief The pins' state: held, blind and busy masks. */
    void (*pins)(void *ctx, la_pinstate_t *s);
    /** @brief The pins the LA holds now, for the pages' reserve mask. */
    void (*hold)(void *ctx, uint64_t mask);
    /** @brief A pad's state, for la_ops_t::pad_restore; NULL on a ring board. */
    void (*pad_save)(void *ctx, uint8_t gpio, la_pad_t *pad);
    /** @brief A pad made a plain input with the pull; NULL on a ring board. */
    void (*pad_take)(void *ctx, uint8_t gpio, la_pull_t pull);
    /** @brief Whether a taken pad drives or has another function. */
    bool (*pad_driven)(void *ctx, uint8_t gpio);
    /** @brief A pad set back as saved. */
    void (*pad_restore)(void *ctx, uint8_t gpio, const la_pad_t *pad);
    /**
     * @brief The capture started on the plan: raw mode into @p buf, edge
     *        mode into the ring it describes in @p ring.
     */
    la_start_t (*start)(void *ctx, const la_plan_t *p, const la_req_t *r,
                        void *buf, la_ring_t *ring);
    /**
     * @brief Edge mode: the ring slot the stamp is written to next; every
     *        slot before it holds a whole event.  Raw mode: the samples
     *        written.
     */
    uint32_t (*head)(void *ctx);
    /** @brief A state was lost since the last call: a full FIFO, or a bus
     *         error of a capture channel. */
    bool (*stalled)(void *ctx);
    /** @brief The program and its DMA stopped; the ring and head stay readable. */
    void (*halt)(void *ctx);
    /** @brief The block and the channels given back. */
    void (*release)(void *ctx);
    /** @brief The stamps' clock now: 1us ticks. */
    uint32_t (*now_us)(void *ctx);
} la_ops_t;

/** @brief Session news since la_run_news() was last called. */
enum {
    LA_NEWS_TRIG = 1u, /**< the trigger fired */
    LA_NEWS_DONE = 2u, /**< the capture ended and its CRC is ready */
};

/** @brief The session. */
typedef struct {
    la_board_t        own;   /**< the board, its buffer the one given */
    const la_board_t *board; /**< @c own */
    const la_ops_t   *ops;   /**< its hardware */
    void             *ctx;   /**< the ops' argument */
    uint8_t          *buf;   /**< the capture buffer */
    uint32_t          buf_bytes; /**< its size */
    la_state_t state;        /**< idle, running or done */
    la_end_t   end;          /**< why it ended */
    la_req_t   req;          /**< the request */
    la_plan_t  plan;         /**< its checked plan */
    la_pad_t   pads[LA_MAX_PINS]; /**< each taken pin's saved pad */
    uint64_t   taken;        /**< the pins the session took */
    uint64_t   lost;         /**< taken pins found driving: not set back */
    la_ring_t  ring;         /**< edge mode: the engine's ring */
    uint32_t   rd;           /**< the next ring slot to read */
    uint32_t   last_state;   /**< the state of the slot before @c rd, as read */
    uint32_t   last_stamp;   /**< and its stamp */
    uint32_t   total;        /**< events seen since arming, or samples */
    uint32_t   end_total;    /**< ring: the event count the window ends at */
    uint32_t   t0;           /**< the stamp clock at arming */
    uint32_t   t_end;        /**< and at the end */
    bool       cpu_trig;     /**< the CPU evaluates the trigger */
    /**
     * @brief Drains left in which a UART trigger only counts events: a
     *        stall lost a state among them (see la_run.c, lost()).
     */
    uint8_t    trig_blind;
    bool       fired;        /**< the trigger fired */
    uint32_t   trig_total;   /**< the event or sample it fired on */
    uint32_t   trig_stamp;   /**< its stamp */
    la_trig_t  trig;         /**< the trigger's state */
    uint32_t   dropped;      /**< passes that found a state lost */
    uint32_t   overflow;     /**< laps of the engine's ring */
    uint16_t   offs;         /**< STOP and failsafe edges seen while running */
    uint32_t   crc;          /**< the CRC-32 so far */
    uint32_t   crc_off;      /**< bytes it covers */
    bool       crc_ok;       /**< it covers the whole stream */
    uint8_t    news;         /**< LA_NEWS_* bits */
    uint16_t   gen;          /**< captures started, counted at each
                                  successful la_run_arm(), modulo 65536
                                  with 0 skipped; kept by la_run_arm() and
                                  la_run_clear() */
} la_run_t;

/** @brief The session as a link page or a console line shows it. */
typedef struct {
    la_state_t     state;       /**< idle, running or done */
    la_end_t       end;         /**< why it ended */
    la_mode_t      mode;        /**< edge or raw */
    uint8_t        pins[LA_MAX_PINS]; /**< the selected GPIOs */
    uint8_t        pin_count;   /**< how many */
    uint8_t        span_base;   /**< GPIO of state bit 0 */
    uint8_t        span_width;  /**< pins a state holds */
    uint8_t        sample_bits; /**< raw: 4 or 8 */
    uint8_t        state_bytes; /**< edge: 1, or 4 on board 3; raw: 0 */
    uint32_t       mask;        /**< the selected pins' bits in a state */
    uint64_t       watched;     /**< selected pins the bench holds */
    uint64_t       lost;        /**< taken pins found driving */
    uint32_t       rate_hz;     /**< raw: the sample rate */
    uint32_t       stamp_hz;    /**< edge: the stamps' clock */
    la_trig_kind_t trig;        /**< the trigger */
    bool           fired;       /**< it fired */
    uint32_t       trig_event;  /**< its event or sample in the record */
    uint32_t       trig_us;     /**< its stamp less the stamp at arming */
    uint32_t       count;       /**< events or samples in the record */
    uint32_t       capacity;    /**< events or samples the buffer holds */
    uint32_t       pre;         /**< of @c capacity, kept before the trigger */
    uint32_t       bytes;       /**< la_run_read()'s stream, bytes */
    uint32_t       dur_us;      /**< arming to the end, or to now */
    uint32_t       dropped;     /**< passes that found a state lost */
    uint32_t       overflow;    /**< laps of the engine's ring */
    uint16_t       offs;        /**< STOP and failsafe edges seen */
    bool           crc_ok;      /**< @c crc covers the stream */
    uint16_t       gen;         /**< captures started (la_run_t::gen) */
    uint32_t       crc;         /**< CRC-32 (IEEE 802.3) of the stream */
} la_status_t;

/**
 * @brief An idle session on a board.
 *
 * @param r          The session.
 * @param b          The board's pin table.
 * @param ops        Its hardware.
 * @param ctx        The ops' argument.
 * @param buf        The capture buffer, 4-byte aligned.
 * @param buf_bytes  Its size.  Below the board table's buf_bytes, the
 *                   capacities follow it: an image gives the buffer its
 *                   RAM holds.
 */
void la_run_init(la_run_t *r, const la_board_t *b, const la_ops_t *ops,
                 void *ctx, void *buf, uint32_t buf_bytes);

/**
 * @brief `la arm`: the checks, the pins taken, the capture started.
 *
 * @param r    The session.
 * @param q    The request.
 * @param why  The refusal's line without a prefix, out; may be NULL.
 * @param n    Its size; LA_RUN_WHY_MAX holds every line.
 * @return     LA_ARM_OK or the refusal.
 */
la_arm_t la_run_arm(la_run_t *r, const la_req_t *q, char *why, size_t n);

/**
 * @brief `la stop`: the capture ends with LA_END_STOP; its data is kept.
 *
 * @param r  The session.
 * @return   false when no capture runs.
 */
bool la_run_stop(la_run_t *r);

/**
 * @brief `la clear`: the data dropped, the session idle.
 *
 * @param r  The session.
 * @return   false while a capture runs.
 */
bool la_run_clear(la_run_t *r);

/**
 * @brief One main-loop pass: see the file's description.
 *
 * @param r    The session.
 * @param arm  An ARM request is present this pass.
 */
void la_run_pass(la_run_t *r, bool arm);

/**
 * @brief A STOP or failsafe edge: counted while a capture runs, which goes
 *        on.
 *
 * @param r  The session.
 */
void la_run_note_off(la_run_t *r);

/**
 * @brief The session's figures.
 *
 * @param r  The session.
 * @param s  The figures, out.
 */
void la_run_status(const la_run_t *r, la_status_t *s);

/**
 * @brief Bytes of the finished capture's stream (see the file's
 *        description).
 *
 * @param r    The session.
 * @param off  The first byte.
 * @param dst  The bytes, out.
 * @param n    Bytes asked for.
 * @return     Bytes copied: 0 past the end, and 0 unless the session is
 *             DONE.
 */
uint32_t la_run_read(const la_run_t *r, uint32_t off, uint8_t *dst,
                     uint32_t n);

/**
 * @brief The news since the last call, cleared.
 *
 * @param r  The session.
 * @return   LA_NEWS_* bits.
 */
uint8_t la_run_news(la_run_t *r);

/**
 * @brief An end's word for a line: "none", "full", "stop", "armed",
 *        "timeout" or "pin".
 *
 * @param e  The end.
 * @return   The word.
 */
const char *la_end_word(la_end_t e);

/**
 * @brief The CRC-32 (IEEE 802.3, reflected, initial and final XOR all ones)
 *        carried on over @p n bytes.
 *
 * @param crc  The CRC so far, 0 for none.
 * @param p    The bytes.
 * @param n    How many.
 * @return     The CRC with them.
 */
uint32_t la_crc32(uint32_t crc, const uint8_t *p, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_RUN_H */
