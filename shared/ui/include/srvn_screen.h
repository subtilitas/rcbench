/**
 * @file
 * @brief SERVO NODE (SCREEN_SERVO_NODE), from the ninth tile of the SERVO
 *        hub: the servo node's 9 channels, its rail and its ports, over
 *        Bluetooth LE.  Its home tag returns to the hub.
 *
 * The frame every tab shares (body coordinates, the band above):
 *
 * | Part | Box | Content |
 * | --- | --- | --- |
 * | tabs | y 4-44 | CHANNELS, PASS, POWER, 144px each from x 12 |
 * | rail strip | y 50-92 | the RAIL button; the rail's state, set point, VIN, total current, ports on, the stream's rate and gaps |
 * | body | y 96-436 | the tab |
 * | footer | y 444-492 | the tab's name and the node's live outputs; ARM or DISARM; nothing right |
 *
 * The tabs GRAPH, TEST, BUS and LOG of the screen set are not on this
 * build: the tab row holds only tabs that work, at the 144px of the full
 * row, so the three keep their places when more come.
 *
 * Every control that switches the node's power on is a 2s hold: RAIL ON,
 * a port's ON, ACTIVE PORTS ON, a raise of the set point while the rail
 * is on, and ARM, which opens the node's ARM card (the node takes ARM
 * only after a 2s hold on its own screen).  Every OFF acts on the press,
 * whatever other press is held: RAIL OFF, PORT OFF, ALL PORTS OFF and
 * DISARM.  A source change is a tap, taken while the node is SAFE only:
 * nothing is driven before ARM (decision 6).
 *
 * The screen hands its requests out (srvn_screen_take()) and takes the
 * node's view each frame (srvn_screen_set_view()).  A figure older than
 * 300ms reads "--" (srvn_model.h).  A refusal of the node shows in the
 * alert band as a notice; a rail trip as an alert.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "srv_node.h"
#include "srvn_req.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The tabs. */
typedef enum {
    SRVN_TAB_CHANNELS = 0, /**< one row a channel */
    SRVN_TAB_PASS,         /**< receiver in against servo out */
    SRVN_TAB_POWER,        /**< the rail and the 9 port switches */
    SRVN_TABS
} srvn_tab_t;

/** @brief The parts a press lands on; k picks one of a row of them. */
typedef enum {
    SRVN_P_NONE = 0,
    SRVN_P_TAB,          /**< k: the tab */
    SRVN_P_RAIL,         /**< the rail strip's button */
    SRVN_P_ARM,          /**< the footer's ARM, DISARM or confirm */
    SRVN_P_ROW,          /**< k: a CHANNELS row, opens the channel view */
    SRVN_P_SRC,          /**< k: a source tag on CHANNELS or PASS */
    SRVN_P_LIST,         /**< k: a row of the source list, 0 to 3 */
    SRVN_P_ALL_PASS,     /**< PASS: ALL PASS-THROUGH */
    SRVN_P_ALL_BENCH,    /**< PASS: ALL BENCH */
    SRVN_P_RESET_COUNTS, /**< PASS: RESET COUNTS */
    SRVN_P_MV_DOWN,      /**< POWER: -0.1 */
    SRVN_P_MV_UP,        /**< POWER: +0.1 */
    SRVN_P_MV_SET,       /**< POWER: the set point's tag, the raise's hold */
    SRVN_P_PORT,         /**< k: POWER: a port tile's button */
    SRVN_P_ALL_OFF,      /**< POWER: ALL PORTS OFF */
    SRVN_P_ACTIVE_ON,    /**< POWER: HOLD 2s: ACTIVE PORTS ON */
    SRVN_P_CH_PREV,      /**< channel view: the channel before */
    SRVN_P_CH_NEXT,      /**< channel view: the channel after */
    SRVN_P_CH_PEAKS,     /**< channel view: RESET PEAKS */
    SRVN_P_CH_BACK,      /**< channel view: BACK TO CHANNELS */
    SRVN_P_CH_PORT,      /**< channel view: its port's OFF or hold ON */
    SRVN_P_CH_SRC,       /**< channel view: its source tag */
    SRVN_P_COUNT
} srvn_part_t;

/** @brief The source list's rows: OFF, PASS-THROUGH, BENCH, ALL 9 to
 *         PASS-THROUGH. */
#define SRVN_LIST_ROWS 4

/**
 * @brief The screen, for the router.
 * @return Its table.
 */
const ui_screen_t *srvn_screen(void);

/** @brief Draw the screen whole on its next frames. */
void srvn_screen_invalidate(void);

/**
 * @brief The node's view, every frame, shown or not: the hub's tile reads
 *        it too.  A new window packet adds to the channel view's 10s
 *        traces; a refusal the node reports since the last view, and a
 *        rail trip, show in the alert band while the screen is on top.
 * @param v      The view; NULL clears it.
 * @param now_ms The clock the view was taken at.
 */
void srvn_screen_set_view(const srv_view_t *v, uint32_t now_ms);

/**
 * @brief The view last handed in.
 * @return It; never NULL.
 */
const srv_view_t *srvn_screen_view(void);

/**
 * @brief The next request for the controller.  The OFFs
 *        (srvn_req_is_off()) come first, SAFE, the rail, the ports in one
 *        mask, SOURCE OFF in one mask: each is a flag or a mask, so none is
 *        ever dropped, and each drops the queued ONs it undoes (an ARM for
 *        SAFE).  The other requests follow, oldest first, from a queue of
 *        16; one that finds it full is dropped.
 * @param out Receives it; NULL drops it.
 * @return false with none queued.
 */
bool srvn_screen_take(srvn_req_t *out);

/**
 * @brief Whether SERVO NODE is on top.
 * @return true while it is.
 */
bool srvn_screen_open(void);

/**
 * @brief Where a part is, in body coordinates.
 * @param p The part.  @param k Its index for a row of them.
 * @return Its box; an empty one at (0, 0) for none.
 */
gfx_rect_t srvn_part_rect(srvn_part_t p, int k);

/**
 * @brief The tab shown.  @return It.
 */
srvn_tab_t srvn_screen_tab(void);

/**
 * @brief The channel view's channel, 0 to 8; -1 while it is closed.
 * @return It.
 */
int srvn_screen_channel(void);

/**
 * @brief The channel whose source list is open, 0 to 8; -1 while closed.
 * @return It.
 */
int srvn_screen_list(void);

/**
 * @brief The windows the channel view's traces hold, 0 to 200; 0 again
 *        whenever no current window stands (the link's end, another
 *        node, a stalled stream).  @return It.
 */
int srvn_screen_trace_count(void);

/**
 * @brief Where sample @p i of the traces (0 the oldest kept) stands in a
 *        plot @p w pixels wide: by its age at the last view, the right
 *        edge now and the left edge 10s ago, whatever the stream's rate.
 * @param i The sample.  @param w The plot's width, pixels.
 * @return Its x from the plot's left edge; -1 for a sample not kept or
 *         older than 10s.
 */
int srvn_screen_trace_x(int i, int w);

/**
 * @brief The set point the POWER tab's keys hold, mV; 0 before one is
 *        read.  @return It.
 */
uint16_t srvn_screen_mv(void);

#ifdef __cplusplus
}
#endif
