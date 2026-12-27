/**
 * @file
 * @brief The LA_CTL and LA_DATA pages (0x46, 0x47, since 4.43): the bench
 *        logic analyser (LA) on the IOmcu's side of the link.
 *
 * The pages hold no capture.  A capture source does: the driver that runs
 * the PIO (programmable input/output) program and owns the buffer.  The
 * pages ask it for its state, read its bytes a block at a time, and hand it
 * the operator's ARM, STOP and CLEAR.  la_src_t is that interface
 * (la_page_run.h on the LA's session); pages without a source read
 * LINK_LA_IDLE and refuse ARM with LINK_LA_REF_NO_SOURCE.  Only the LA image
 * serves them.
 *
 * The rules (docs/Link.md, "The logic analyser pages"):
 * - ARM is refused while the bank is ARMED or asked to arm
 *   (LINK_LA_REF_ARMED) and while a firmware update holds the bench
 *   (LINK_LA_REF_UPDATE).  The LA runs while the bank is SAFE only.
 * - The bank's ARM ends a capture that waits or runs, at once, with
 *   LINK_LA_END_ARMED, and the data up to that point is kept
 *   (la_page_service()).  The pages never refuse the bank's ARM.
 * - STOP ends a capture that waits or runs and keeps its data; CLEAR drops
 *   a capture held and is refused while one runs.
 * - LA_DATA serves a block only while a capture is held (LINK_LA_DONE).
 *
 * Pure C, no SDK (software development kit).  Host-tested in test_la_page
 * and, with the panel's side (la_xfer.h), in test_la_xfer.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_PAGE_H
#define RCBENCH_LA_PAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "la_cfg.h"
#include "link_pages_la.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A capture source's state, as LA_CTL reports it. */
typedef struct {
    link_la_state_t  state;      /**< where the capture is              */
    link_la_format_t format;     /**< the layout of the bytes served    */
    link_la_end_t    end;        /**< why the capture held ended        */
    uint8_t          span_base;  /**< GPIO of state bit 0               */
    uint8_t          span_width; /**< pins a state holds                */
    uint32_t         mask;       /**< the selected pins' bits           */
    uint32_t         rate_hz;    /**< raw: samples, edge: stamps a second */
    uint32_t         count;      /**< events or samples held            */
    uint32_t         trig;       /**< the trigger's event or sample, or
                                      LINK_LA_NO_TRIG                   */
    uint32_t         bytes;      /**< the capture's length, bytes       */
    uint32_t         crc;        /**< CRC-32 of ZIP over the bytes       */
    uint16_t         gen;        /**< 1 more for every capture started  */
    uint16_t         flags;      /**< LINK_LC_F_OVERFLOW, LINK_LC_F_WATCHED */
} la_src_status_t;

/**
 * @brief A capture source: the driver behind the pages.
 *
 * Every function is called from the IOmcu's main loop, inside the link's
 * dispatch or la_page_service(), and returns without waiting.
 */
typedef struct {
    /**
     * @brief The capture's state.
     *
     * The bytes and the CRC (cyclic redundancy check) describe the capture
     * held while @c state is LINK_LA_DONE; the bytes do not change until
     * the next arm, stop or clear.
     */
    void (*status)(void *ctx, la_src_status_t *out);
    /**
     * @brief Copy up to @p n bytes of the capture held, from byte @p off.
     *
     * The bytes in the layout of the status's format, event or sample 0 at
     * offset 0.  Returns the bytes copied: fewer at the end, 0 past it.
     */
    uint32_t (*read)(void *ctx, uint32_t off, uint8_t *dst, uint32_t n);
    /**
     * @brief Start a capture.
     *
     * Runs the configuration check (la_cfg_check()) against the board and
     * the pins as they are now.  Returns LINK_LA_REF_NONE when the capture
     * started, which drops the capture held; LINK_LA_REF_CONFIG with
     * @p err and @p gpio set when the check refused it; LINK_LA_REF_NO_ROOM
     * when no PIO block, state machine or DMA (direct memory access)
     * channel is free.
     */
    link_la_ref_t (*arm)(void *ctx, const la_req_t *req, la_err_t *err,
                         uint8_t *gpio);
    /** @brief End the capture that waits or runs, with @p why; keep it. */
    void (*stop)(void *ctx, link_la_end_t why);
    /** @brief Drop the capture held; the state goes to LINK_LA_IDLE. */
    void (*clear)(void *ctx);
    void *ctx; /**< handed to every call */
} la_src_t;

/** @brief What the bench is doing, as a command and la_page_service() need. */
typedef struct {
    bool armed;  /**< the bank is ARMED or asked to arm             */
    bool update; /**< a firmware update holds the bench (no ARM)    */
} la_gate_t;

/** @brief The pages. */
typedef struct {
    const la_src_t *src;                       /**< the source; NULL none */
    uint16_t        seq;                       /**< LINK_LC_SEQ           */
    uint16_t        op;                        /**< the last op taken     */
    uint8_t         ref;                       /**< LINK_LC_REF           */
    uint8_t         cfg_err;                   /**< LINK_LC_CFG low byte  */
    uint8_t         cfg_gpio;                  /**< LINK_LC_CFG high byte */
    uint16_t        staged[LINK_LC_W_STAGED];  /**< registers 4 to 19     */
    uint16_t        block;                     /**< LINK_LD_BLOCK         */
} la_page_t;

/**
 * @brief The pages at start: no command taken, nothing staged, block 0.
 *
 * @param p    The pages.
 * @param src  The capture source; NULL for a build without one.
 */
void la_page_init(la_page_t *p, const la_src_t *src);

/**
 * @brief Name the capture source after la_page_init(), when the driver
 *        comes up later than the pages.
 *
 * @param p    The pages.
 * @param src  The capture source; NULL for none.
 */
void la_page_source(la_page_t *p, const la_src_t *src);

/**
 * @brief Read LA_CTL.
 *
 * @param p    The pages.
 * @param off  First register.
 * @param n    Registers; off + n at most LINK_LC_COUNT.
 * @param out  Receives them.
 */
void la_page_ctl_read(const la_page_t *p, uint8_t off, uint8_t n,
                      uint16_t *out);

/**
 * @brief Write LA_CTL: the staged registers, a command, or both.
 *
 * @param p    The pages.
 * @param off  First register: 0 for a command frame, 4 to 19 staged.
 * @param n    Registers.
 * @param in   Their values.
 * @param g    The bench as it is now; NULL counts as ARMED.
 * @return     0, or a link_nack_t: BAD_RANGE for a window that is not a
 *             whole command frame or runs past register 19, BAD_VALUE for
 *             an unknown operation, a register 3 not 0, or a SEQ that is
 *             neither the next nor a repeat.
 */
uint8_t la_page_ctl_write(la_page_t *p, uint8_t off, uint8_t n,
                          const uint16_t *in, const la_gate_t *g);

/**
 * @brief Read LA_DATA: the block LINK_LD_BLOCK names.
 *
 * @param p    The pages.
 * @param off  First register.
 * @param n    Registers; off + n at most LINK_LD_COUNT.
 * @param out  Receives them.
 */
void la_page_data_read(const la_page_t *p, uint8_t off, uint8_t n,
                       uint16_t *out);

/**
 * @brief Write LA_DATA: register 0 names the block to read next.
 *
 * @param p    The pages.
 * @param off  First register.
 * @param n    Registers.
 * @param in   Their values.
 * @return     0, or a link_nack_t: READ_ONLY for registers 1 to 31,
 *             BAD_RANGE past the page, BUSY while no capture is held,
 *             BAD_VALUE for a block at or past LINK_LC_BLOCKS.
 */
uint8_t la_page_data_write(la_page_t *p, uint8_t off, uint8_t n,
                           const uint16_t *in);

/**
 * @brief Once a pass, and in the pass that takes the bank's ARM: a capture
 *        that waits or runs while the bank is ARMED or asked to arm ends
 *        with LINK_LA_END_ARMED and is kept.
 *
 * @param p  The pages.
 * @param g  The bench as it is now; NULL counts as ARMED.
 */
void la_page_service(la_page_t *p, const la_gate_t *g);

/**
 * @brief A request as the staged registers 4 to 19 of LA_CTL.
 *
 * Pins past @c pin_count and pattern bytes past @c len are written as 0xFF
 * and 0.  A NULL request stages none: every pin 0xFF.
 *
 * @param r       The request.
 * @param staged  Receives LINK_LC_W_STAGED registers.
 */
void la_page_stage(const la_req_t *r, uint16_t *staged);

/**
 * @brief The staged registers as a request.
 *
 * Refuses what cannot be a request at all: a pin after a 0xFF, a pattern
 * longer than LA_PATTERN_MAX, a high byte in PAT_LEN.  Everything else is
 * the configuration check's to judge.
 *
 * @param staged  LINK_LC_W_STAGED registers.
 * @param r       Receives the request.
 * @return        false when the registers cannot be one.
 */
bool la_page_unstage(const uint16_t *staged, la_req_t *r);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_PAGE_H */
