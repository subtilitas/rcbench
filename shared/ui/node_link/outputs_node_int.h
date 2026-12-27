/**
 * @file outputs_node_int.h
 * @brief What outputs_node.c (the node's binding, gates and writes) and
 *        outputs_node_draw.c (its drawing, the switch and touch) share.
 *        Private to those two files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"

#include "link_pages_prog.h"
#include "outputs_node.h"
#include "outputs_screen_int.h"
#include "ui_theme.h"

/** @brief What a press in the node view is on. */
enum {
    ON_HIT_NONE = 0, /**< nothing */
    ON_HIT_DD,       /**< the list's face */
    ON_HIT_POP,      /**< a row of the open list */
    ON_HIT_CELL,     /**< a cell */
};

/** @brief Why the last tap on a cell wrote nothing. */
enum {
    ON_WHY_NONE = 0, /**< it wrote, or there was none */
    ON_WHY_ARMED,    /**< the node is ARMED or its card waits */
    ON_WHY_SESSION,  /**< a programmer session holds the tunnel */
    ON_WHY_WAIT,     /**< a write is on its way */
    ON_WHY_HELD,     /**< another protocol holds the pin */
    ON_WHY_CLASH,    /**< the PWM generator cannot take the pin */
    ON_WHY_NOT_SENT, /**< the apply hook took no write */
    ON_WHY_RUN,      /**< a SERVO run holds the node port's channel */
    ON_WHY_PORT,     /**< a programming port holds the pin */
    ON_WHY_SOURCE,   /**< the output's SOURCE is not BENCH: PASS holds it */
    ON_WHY_PORTS,    /**< every programming port has a pin */
};

/** @brief The node view's and the switch's state. */
typedef struct {
    bool       node;       /**< SERVO NODE picked on the switch */
    bool       visited;    /**< the node view was shown once */
    bool       open_node;  /**< the next entry opens on the node's board
                                (outputs_node_open_on()) */
    rio_snap_t snap;       /**< the snapshot last published */
    bool       have_snap;  /**< one was */
    uint32_t   now_ms;     /**< the clock it came with */
    bool       session;    /**< a programmer session holds the tunnel */
    bool       other;      /**< another write to the binding pages is on
                                its way (outputs_node_set_other()) */
    outbind_t  bind;       /**< the binding shown */
    outbind_t  confirmed;  /**< the last one a reading confirmed */
    bind_read_t read;      /**< the last reading's state */
    bool       off_picked; /**< OFF picked in the list */
    bool       taken;      /**< a reading was taken from a snapshot */
    uint32_t   taken_gen;  /**< its link */
    uint32_t   taken_at;   /**< its pass's end */
    uint8_t    ports[LINK_PG_PORTS_MAX]; /**< the node's PROG ports'
                                              pins, OUTBIND_NO_GPIO none */
    uint8_t    ports_ok[LINK_PG_PORTS_MAX]; /**< the last ones read or
                                                 written whole */
    uint8_t    port_n;     /**< the ports the node has */
    uint8_t    port_none;  /**< bit n: port n holds its pin, FUNC NONE */
    uint8_t    port_none_ok; /**< the last read or written whole */
    bool       port_sel;   /**< PROG PORT picked in the list */
    outputs_node_apply_fn apply; /**< writes a binding */
    uint32_t   seq;        /**< the last write's number */
    bool       writing;    /**< it is on its way */
    uint32_t   write_at;   /**< when it was posted */
    bool       wrote;      /**< a write ended on this visit */
    uint32_t   write_end;  /**< when the last one ended */
    outputs_result_t result; /**< what became of it */
    uint8_t    why;        /**< its cause, link_bind_why_t */
    uint8_t    tap_why;    /**< ON_WHY_* of the last tap */
    uint8_t    tap_k;      /**< its cell, 1 to 9 */
    uint8_t    tap_holder; /**< the protocol holding it, ON_WHY_HELD */
    bool       open;       /**< the protocol list is open */
    int        hit;        /**< ON_HIT_* */
    int        hit_index;  /**< the row or the cell pressed */
    int        sw_hit;     /**< the switch's segment pressed: 1 bench,
                                2 node, 0 none */
    uint8_t    sw_id;      /**< the contact that pressed it */
    uint32_t   sw_gen;     /**< bumped by what the switch shows */
    uint32_t   gen;        /**< bumped by what the node view shows */
    uint32_t   drawn_gen;  /**< gen as last drawn */
    bool       chrome_valid[3]; /**< drawn, per frame buffer */
    uint32_t   key;        /**< the port tags and gates last drawn */
} on_state_t;

/** @brief The state, one for the screen. */
extern on_state_t on_s;

/** @brief The list's rows: the protocols, then PROG PORT. */
#define ON_LIST_ROWS ((int)OUTBIND_LIST_ROWS + 1)
/** @brief PROG PORT's row. */
#define ON_ROW_PORT  ((int)OUTBIND_LIST_ROWS)

/** @brief Programming ports of the node with a pin.  @return how many */
unsigned on_ports_used(void);

/** @brief Marks the node view changed. */
void on_touched(void);

/**
 * @brief The catalogue entry of S @p k on the node's board.
 * @param k 1 to 9
 * @return the entry, or -1
 */
int on_cell_index(unsigned k);

/**
 * @brief Whether a tap may edit: board 4 and a reading the model takes.
 * @return true when it may
 */
bool on_editable(void);
