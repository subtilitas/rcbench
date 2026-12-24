/**
 * @file fw_cu.h
 * @brief The panel's update of its IOmcu, as a sequence: the check of the
 *        build that runs, the offer and its decline, the START, the switch
 *        to the logic analyser image and back, the update that holds the
 *        link, and the BUY of an image on trial.
 *
 * The blocks and their retries are link_update_host.c's.  Here is when an
 * update may start, for which image, what a refused START leaves behind and
 * how each end gives the link back.  The panel's control task runs one pass
 * a loop, before its poll.
 *
 * | State | Left by |
 * | --- | --- |
 * | IDLE | a link-up's check, a switch |
 * | CHECKING | the check's end |
 * | OFFERED | START, a decline, a switch, the next link-up |
 * | DECLINED | START, a switch, the next link-up |
 * | UPDATING | the update's end alone; the link is the update's |
 * | CONFIRMING | the BUY's end |
 *
 * An update and an install of the panel exclude each other.  The update says
 * so (fw_cu_io_t.busy) before it asks whether it may start
 * (fw_cu_io_t.may_start), as the install does the other way round: of two
 * that start at once at least one sees the other.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_FW_CU_H
#define RCBENCH_FW_CU_H

#include <stdbool.h>
#include <stdint.h>

#include "fw_install.h"
#include "link_update_host.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The rc of a version whose rc is not known: an IOmcu before
 *        protocol 4.50, or one whose IDENTITY register 9 was not read.
 */
#define CU_RC_UNKNOWN 0xFFFFu

/**
 * @brief A firmware version: major, minor, patch and the release
 *        candidate's number.  The running IOmcu's rc comes from IDENTITY
 *        register 9 (protocol 4.50 or later); it is CU_RC_UNKNOWN when
 *        the IOmcu does not report one.
 */
typedef struct {
    uint16_t major,              /**< the major number */
             minor,              /**< the minor number */
             patch,              /**< the patch number */
             rc;                 /**< N of -rcN; 0 for the final release;
                                       CU_RC_UNKNOWN when not reported */
} cu_version_t;

/** @brief The control task's last look at the IOmcu's build. */
typedef enum {
    CU_CHECK_NONE = 0,    /**< no IOmcu checked since the start      */
    CU_CHECK_RUNNING,     /**< the build check runs                        */
    CU_CHECK_SAME,        /**< it runs the build this panel carries        */
    CU_CHECK_DIFFERENT,   /**< another build: offered, or declined         */
    CU_CHECK_USB,         /**< it takes no update over CAN                 */
    CU_CHECK_FAILED,      /**< the check ended without an answer           */
    CU_CHECK_UPDATING,    /**< an update, or the BUY of an image on trial  */
    CU_CHECK_NO_BOARD,    /**< it reports a board this panel carries no
                               image for                                    */
    CU_CHECK_RBMOD,       /**< it runs the generic image on the rbmod
                               carrier (fw_carrier.h): the rbmod image is
                               offered, whatever the build check found      */
} cu_check_t;

/** @brief Steps run back to back in one pass while an update sends: a block
 *         is 9 exchanges, and the pass's own work comes between two slices. */
#define FW_CU_SLICE_MS 20u

/** @brief What the sequence is doing. */
typedef enum {
    FW_CU_IDLE = 0,    /**< nothing                                          */
    FW_CU_CHECKING,    /**< does it run the carried build                   */
    FW_CU_OFFERED,     /**< it does not; UPDATES' IOmcu step waits          */
    FW_CU_DECLINED,    /**< skipped or left, until the panel restarts       */
    FW_CU_UPDATING,    /**< the link is the update's                        */
    FW_CU_CONFIRMING,  /**< an image found on trial is bought               */
} fw_cu_state_t;

/** @brief What the sequence has to say: an alert, a log line or both.  The
 *         details stand in fw_cu_t as it is said. */
typedef enum {
    FW_CU_SAY_LA_UNCHECKED = 0, /**< the logic analyser image runs, and none
                                     is carried for the board               */
    FW_CU_SAY_NO_BOARD,      /**< no image is carried for the board         */
    FW_CU_SAY_SAME,          /**< the carried build runs                    */
    FW_CU_SAY_OFFERED,       /**< another build runs; the update is offered */
    FW_CU_SAY_WAS_DECLINED,  /**< another build runs; declined before       */
    FW_CU_SAY_TRIAL,         /**< an image on trial runs; it is bought      */
    FW_CU_SAY_CHECK_USB,     /**< the check: no update over CAN             */
    FW_CU_SAY_CHECK_FAILED,  /**< the check ended without an answer         */
    FW_CU_SAY_KEPT,          /**< the image on trial is bought              */
    FW_CU_SAY_NOT_KEPT,      /**< it is not                                 */
    FW_CU_SAY_RBMOD,         /**< the generic image runs on the rbmod
                                  carrier                                   */
    FW_CU_SAY_DECLINED,      /**< the offer is declined                     */
    FW_CU_SAY_START_OLD,     /**< a START for a replaced offer: spent       */
    FW_CU_SAY_START_REFUSED, /**< a START under the radio, an install or
                                  another update: spent                     */
    FW_CU_SAY_STARTED,       /**< an update starts; no failure stands       */
    FW_CU_SAY_NO_LINK,       /**< a switch without the link                 */
    FW_CU_SAY_ARMED,         /**< a switch while ARMED or an ARM waits      */
    FW_CU_SAY_NO_IMAGE,      /**< a switch to an image not carried          */
    FW_CU_SAY_SWITCH_REFUSED, /**< a switch refused as START_REFUSED is     */
    FW_CU_SAY_UPDATED,       /**< the update ended well                     */
    FW_CU_SAY_LA_ON,         /**< the switch to the logic analyser image
                                  ended well                                */
    FW_CU_SAY_LA_OFF,        /**< the switch back ended well                */
    FW_CU_SAY_NEEDS_USB,     /**< the update: none over CAN                 */
    FW_CU_SAY_FAILED,        /**< the update stopped: uph.result and .error */
} fw_cu_say_t;

/** @brief What the render side reads, published as one. */
typedef struct {
    uint32_t     offer_gen;    /**< the current offer's number              */
    bool         offered;      /**< an update is on offer                   */
    cu_version_t running;      /**< the version the IOmcu runs              */
    bool         active;       /**< an update runs                          */
    uint8_t      phase;        /**< its phase, a link_uph_phase_t           */
    uint16_t     block;        /**< the block under way                     */
    uint16_t     blocks;       /**< blocks in the image                     */
    uint32_t     starts_taken; /**< STARTs taken, spent ones too            */
    cu_check_t   check;        /**< the last build check                    */
} fw_cu_view_t;

/** @brief What the sequence reads and does outside itself. */
typedef struct {
    /** @brief The carried image for a board.  @param la The logic analyser
     *         image.  @param out Receives it.  @return false for none. */
    bool (*image)(void *ctx, uint16_t board, bool la, fw_coproc_image_t *out);
    /** @brief The rbmod image, when a generic one runs on the carrier.
     *         @param out Receives it.  @return false for no such offer. */
    bool (*rbmod)(void *ctx, uint16_t board, bool la, fw_coproc_image_t *out);
    /** @brief An update or a BUY runs, or is about to ask may_start. */
    void (*busy)(void *ctx, bool on);
    /** @brief End what the radio lingers for, then: may an update start. */
    bool (*may_start)(void *ctx);
    /** @brief One link_uph_step().  @param own The update holds the link. */
    link_uph_phase_t (*step)(void *ctx, link_uph_t *u, bool own);
    /** @brief The clock, ms, wrapping. */
    uint32_t (*now)(void *ctx);
    /** @brief The poll's link-down edge, once an update, before its first
     *         step: the arm, the supplies and the pages end there. */
    void (*take_down)(void *ctx);
    /** @brief The update has ended: the poll finds the IOmcu again. */
    void (*give_back)(void *ctx);
    /** @brief Hand the view to the render side. */
    void (*publish)(void *ctx, const fw_cu_view_t *v);
    /** @brief Say it. */
    void (*say)(void *ctx, fw_cu_say_t what);
    void *ctx; /**< handed to each */
} fw_cu_io_t;

/** @brief What a pass reads. */
typedef struct {
    uint32_t starts;       /**< STARTs held, counted                        */
    uint32_t start_gen;    /**< the offer the newest was held for           */
    uint32_t declined_gen; /**< the offer declined last; 0 for none         */
    uint32_t switches;     /**< holds of SETUP > IOMCU, counted             */
    bool     switch_la;    /**< the newest asks for the logic analyser
                                image                                       */
    bool     said;         /**< YES to the question about the carrier since
                                the last pass                               */
    bool     unsaid;       /**< that YES taken back since the last pass     */
    bool     link_up;      /**< the link is up                              */
    bool     armed;        /**< ARMED, or an ARM waits                      */
} fw_cu_in_t;

/** @brief The sequence. */
typedef struct {
    fw_cu_io_t        io;             /**< its hands                        */
    fw_cu_state_t     state;          /**< what it is doing                 */
    link_uph_t        uph;            /**< the check, the update, the BUY   */
    fw_coproc_image_t img;            /**< the image offered; length 0 for
                                           none                             */
    cu_version_t      running;        /**< the version the IOmcu runs       */
    uint16_t          board;          /**< the board it reported            */
    bool              la;             /**< it runs the logic analyser image */
    bool              took_down;      /**< the update took the link down    */
    uint32_t          starts_taken;   /**< STARTs taken                     */
    uint32_t          switches_taken; /**< switches taken                   */
    uint8_t           switch_to;      /**< the update is a switch: 1 to the
                                           logic analyser image, 2 back; 0
                                           none                             */
    bool              declined;       /**< a decline stands                 */
    cu_version_t      declined_for;   /**< for this running version         */
    bool              rbmod_declined; /**< the rbmod image's decline stands */
    fw_cu_view_t      view;           /**< as published last                */
} fw_cu_t;

/**
 * @brief The sequence at rest, nothing checked.
 * @param c  It.
 * @param io Its hands, all of them set.
 */
void fw_cu_init(fw_cu_t *c, const fw_cu_io_t *io);

/**
 * @brief An IOmcu answered its identity.
 * @param c     The sequence.
 * @param board The board it reports.
 * @param la    It runs the logic analyser image.
 * @return true when fw_cu_check() is due; false while an update runs, which
 *         changes nothing.
 */
bool fw_cu_answered(fw_cu_t *c, uint16_t board, bool la);

/**
 * @brief Check the build of the IOmcu that answered, whatever was decided for
 *        the one before it.  The image is that board's and no other's, since
 *        an image holds its board's pin map.
 * @param c       The sequence.
 * @param running The version it runs.
 */
void fw_cu_check(fw_cu_t *c, cu_version_t running);

/**
 * @brief One pass, before the poll.
 * @param c  The sequence.
 * @param in What it reads.
 * @return true while the update holds the link: no poll.
 */
bool fw_cu_pass(fw_cu_t *c, const fw_cu_in_t *in);

/**
 * @brief Whether a START may start the update: it was held for the offer
 *        that stands now.  An offer replaced between the hold and the
 *        control task's take (another image, as the rbmod image's offer
 *        replaces the generic one) spends the START unused, and the new
 *        offer needs a hold of its own.
 *
 * @param start_gen The offer_gen the hold was completed on (cu_hand_t).
 * @param offer_gen The offer_gen of the offer published last.
 * @return true when they are the same offer.
 */
bool fw_cu_start_fits(uint32_t start_gen, uint32_t offer_gen);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_FW_CU_H */
