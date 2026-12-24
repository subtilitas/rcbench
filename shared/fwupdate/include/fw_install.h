/**
 * @file
 * @brief Writing a new panel application into the slot that is not running.
 *
 * Takes an image already in memory, a pointer and a length, and knows
 * nothing about where it came from (fw_upload.h brings it there).  The whole
 * image is checked before anything else happens (fw_image_check()): a file
 * cut short, a bad SHA-256, another chip's or another project's image, or
 * one larger than the slot touches no flash.
 *
 * Then, a step at a time so the caller can draw between two: open the slot,
 * write it in pieces of FW_WRITE_CHUNK, each erasing the 64kB it lands in
 * first, and finish -- the platform's own check of what is in flash and the
 * switch of the boot slot.  The running slot is never written, so a power
 * cut or a failed step at any point leaves the panel starting as before.
 *
 * Every flash operation stalls both of the panel's cores (flash_gate.h).  So
 * no step touches flash unless the caller says the bench is quiet: SAFE, the
 * supply off, no run open, no drawing being fetched or kept (fw_gate()), and
 * the control task stopped on purpose.
 *
 * The flash is passed in, so the whole sequence runs on the host against
 * memory.  Pure C, no ESP-IDF (Espressif Internet-of-Things Development
 * Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_FW_INSTALL_H
#define RCBENCH_FW_INSTALL_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "fw_image.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes per write step: one 64kB block, erased as the write reaches it. */
#define FW_WRITE_CHUNK (64u * 1024u)

/**
 * @brief How long the install waits for the control task to stand still, ms.
 *
 * The control task looks at the request at the top of a pass.  A pass with
 * no IOmcu answering waits LINK_HOST_TIMEOUT_MS (1000ms, link_host.h) inside
 * one exchange, so the acknowledgement can come that much later plus the
 * rest of the pass; 500ms are the margin over it.
 */
#define FW_INSTALL_QUIET_WAIT_MS 1500u

/* ---------------------------------------------------------------- the gate */

/** @brief Whether the bench lets the panel write its own flash for an update. */
typedef enum {
    FW_GATE_OPEN = 0, /**< it does */
    FW_GATE_ARMED,    /**< ARMED, or a switch to ARMED waiting            */
    FW_GATE_SUPPLY,   /**< the supply's output is on or an ON is queued   */
    FW_GATE_RUN,      /**< a run's log, or a servo test's, is still open  */
    FW_GATE_DRAWING,  /**< the board's drawing is being fetched or kept   */
    FW_GATE_COPROC,   /**< the IOmcu's update runs, or its BUY      */
} fw_gate_t;

/**
 * @brief The reason the panel may not write its own flash, if any.
 *
 * flash_gate_open()'s rule, and three more: no file the logger writes is
 * open, the board drawing's transfer and keep are not running, and no
 * update of the IOmcu runs (@p coproc).
 *
 * @param armed     The bench is ARMED, or a switch to ARMED waits.
 * @param supply    The supply's output is on or an ON is queued.
 * @param run_open  A run's log, or a servo test's, is open.
 * @param drawing   The board's drawing is being fetched or kept.
 * @param coproc    The IOmcu's update runs, or its BUY.
 * @return The first reason that holds, in the order of fw_gate_t;
 *         FW_GATE_OPEN when none does.
 */
fw_gate_t fw_gate(bool armed, bool supply, bool run_open, bool drawing,
                  bool coproc);

/**
 * @brief The other direction: whether the IOmcu's update may start.
 *
 * Only with the panel's radio wholly off (@p radio_down) and no install of a
 * panel image under way (@p installing), from the moment INSTALL's hold
 * completes until the write has failed.
 *
 * @param radio_down  The panel's radio is wholly off.
 * @param installing  A panel image is being installed.
 * @return true when the update may start.
 */
bool fw_coproc_may_start(bool radio_down, bool installing);

/**
 * @brief One IOmcu image a panel build carries, and the board it is for.
 *
 * An IOmcu image holds the pin map of one board (firmware/iomcu,
 * IOMCU_BOARD), so a panel offers each IOmcu the image of the board it
 * reports on its identity page and no other.
 */
typedef struct {
    uint16_t       board;   /**< an outbind_board_id_t value              */
    const uint8_t *image;   /**< the image, or NULL when not carried      */
    uint32_t       len;     /**< its length in bytes, 0 when not carried  */
} fw_coproc_image_t;

/**
 * @brief The image for @p board among the @p n of @p tab.
 *
 * @param tab    The images the build carries; NULL is no image.
 * @param n      Entries in @p tab.
 * @param board  The board the IOmcu reports (LINK_ID_HARDWARE).
 * @return       The first entry for @p board with an image and a length
 *               above 0, or NULL: for board 0 (unknown), for a board with
 *               no entry, and for one whose entry carries no image.
 */
const fw_coproc_image_t *fw_coproc_image(const fw_coproc_image_t *tab,
                                         size_t n, uint16_t board);

/* ----------------------------------------------------------- the installer */

/** @brief The slot that is not running, as the installer needs it. */
typedef struct {
    /**
     * @brief Open the slot for an image of @p bytes; erases nothing yet.
     */
    bool (*begin)(void *ctx, uint32_t bytes);
    /**
     * @brief Write @p len bytes at @p off, erasing what they land in first.
     */
    bool (*write)(void *ctx, uint32_t off, const uint8_t *src, uint32_t len);
    /**
     * @brief Check what is in the slot and make it the one that starts next.
     */
    bool (*finish)(void *ctx);
    /**
     * @brief Give up after a failed write or finish; the boot slot stays.
     */
    void (*abort)(void *ctx);
    void *ctx; /**< handed to every call */
} fw_flash_t;

/** @brief Where an install stands. */
typedef enum {
    FW_INSTALL_IDLE = 0,  /**< nothing to install                         */
    FW_INSTALL_WAITING,   /**< not quiet: no flash touched in this step   */
    FW_INSTALL_RUNNING,   /**< one operation done, more to come           */
    FW_INSTALL_DONE,      /**< the slot starts at the next restart        */
    FW_INSTALL_FAILED,    /**< see fw_install_t.err; the boot slot stays  */
} fw_install_status_t;

/** @brief One install: the slot, the image and how far the write has got. */
typedef struct {
    const fw_flash_t *f;        /**< the slot's flash                 */
    const uint8_t    *img;      /**< the image                        */
    uint32_t          bytes;    /**< its length, bytes                */
    uint32_t          done;     /**< bytes written                    */
    bool              opened;   /**< begin() succeeded                 */
    bool              touched;  /**< any flash operation was attempted */
    bool              busy;     /**< an install is under way          */
    fw_err_t          err;      /**< why the install failed           */
    fw_offer_t        offer;    /**< how the image compares with the running build */
    fw_image_info_t   info;     /**< what the image says about itself */
} fw_install_t;

/**
 * @brief Check an image and make the installer busy with it.
 *
 * Checks @p bytes of image at @p img for a slot of @p slot bytes and against
 * @p running.  Touches no flash.  The image must stay unchanged until DONE or
 * FAILED.
 *
 * @param in       The installer.
 * @param f        The slot's flash.
 * @param img      The image.
 * @param bytes    Its length, bytes.
 * @param slot     Size of the slot, bytes.
 * @param running  The build that is running.
 * @return FW_OK with the installer busy, or why not: anything
 *         fw_image_check() refuses, FW_ERR_RUNNING for the build that is
 *         running.
 */
fw_err_t fw_install_begin(fw_install_t *in, const fw_flash_t *f,
                          const uint8_t *img, uint32_t bytes, uint32_t slot,
                          const fw_image_info_t *running);

/**
 * @brief One step when @p quiet: open, one write of FW_WRITE_CHUNK at most, or
 * the finish.
 *
 * Not quiet: WAITING, and no flash is touched.  DONE and FAILED are returned
 * once; the installer is idle after them.
 *
 * @param in     The installer.
 * @param quiet  The bench is quiet: flash may be touched.
 * @return Where the installer stands after the step.
 */
fw_install_status_t fw_install_step(fw_install_t *in, bool quiet);

/**
 * @brief Ends an install whose control task did not stand still within
 *        FW_INSTALL_QUIET_WAIT_MS: no flash is touched, the boot slot stays.
 *
 * Only before the first flash operation.  An install that is not busy, or
 * one that has touched the flash, is left as it is.
 *
 * @param in  The installer.
 * @return FW_INSTALL_FAILED with fw_install_t.err FW_ERR_QUIET; else where
 *         the installer stands: IDLE when not busy, RUNNING when the flash
 *         was touched.
 */
fw_install_status_t fw_install_not_quiet(fw_install_t *in);

/**
 * @brief Whether every byte is written and only the finish is left.
 *
 * @param in  The installer.
 * @return true when only the finish is left.
 */
bool fw_install_finishing(const fw_install_t *in);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_FW_INSTALL_H */
