/**
 * @file
 * @brief The one command slot of an ESC session's model: what programming an
 *        ESC over its signal wire (esc_prog.h) and a YGE ESC over its
 *        telemetry wire (yge_prog.h) have in common.
 *
 * A model makes one command at a time for the link's task and waits for what
 * becomes of it.  This module has the slot that command stands in, its number
 * and its pass, the flow it is part of, the gates every command asks first,
 * the message each refusal and outcome becomes, and ABORT.  What a command
 * carries, the read copy, the backup and the files are the kind's own.
 *
 * **The slot.** Every command asks prog_slot_free_why() before it is made.  An
 * ABORT not handed out yet stands in the slot until the frame collects it, and
 * only another ABORT takes its place.
 *
 * **CONNECT** is OPEN, ENTER and READ, each after the one before ended well:
 * prog_slot_feed() makes the next.  A stop, an ARM, an error or a supply asked
 * off since the CONNECT ends it between two steps.
 *
 * Nothing of the page is kept here: every call that needs it takes it as
 * prog_seen_t from the kind's last feed.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PROG_SLOT_H
#define RCBENCH_PROG_SLOT_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "page_req.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A command not carried out this long after it went is given up, ms. */
#define PROG_CMD_WAIT_MS 2000u

/** @brief The lowest voltage an ENTER takes, mV: the page's on both kinds. */
#define PROG_SUPPLY_MIN_MV 3000u
/** @brief The highest voltage SUPPLY takes, mV. */
#define PROG_SUPPLY_MAX_MV 20000u
/** @brief The lowest limit SUPPLY takes, mA. */
#define PROG_SUPPLY_MIN_MA 50u
/** @brief The highest limit SUPPLY takes, mA. */
#define PROG_SUPPLY_MAX_MA 3000u

/** @brief What a command asks the link. */
typedef enum {
    PROG_CMD_NONE = 0,  /**< nothing */
    PROG_CMD_OPEN,      /**< take the pin */
    PROG_CMD_ENTER,     /**< switch the supply and wait for the ESC */
    PROG_CMD_HAND_DONE, /**< BY HAND: the ESC's power is connected */
    PROG_CMD_READ,      /**< read the settings */
    PROG_CMD_WRITE,     /**< write the draft and read it back */
    PROG_CMD_RESTORE,   /**< ESC wire: write a backup and read it back */
    PROG_CMD_LEAVE,     /**< end the session on the wire */
    PROG_CMD_CLEAR,     /**< clear a stop or a fault */
    PROG_CMD_CLOSE,     /**< give the pin back */
    PROG_CMD_ABORT,     /**< end the running operation */
} prog_cmd_kind_t;

/** @brief What every command has, ahead of what its kind carries. */
typedef struct {
    uint8_t  kind;     /**< a prog_cmd_kind_t                                 */
    uint32_t id;       /**< its number, never 0                               */
    uint32_t errors;   /**< the panel's errors, counted, before the tap or the
                            hold that asked it (the feed's)                   */
    uint32_t offs;     /**< supplies asked off, counted, as the CONNECT was
                            asked (the feed's)                                */
} prog_cmd_t;

/** @brief The pass a command needs to be carried out: a command the model has
 *         given up finds none. */
typedef struct {
    _Atomic uint32_t pass; /**< the id that may go; 0 none                    */
} prog_gate_t;

/** @brief What the commands are part of. */
enum {
    PROG_FLOW_NONE = 0, /**< none runs */
    PROG_FLOW_CONNECT,  /**< OPEN, ENTER, READ                                */
    PROG_FLOW_LEAVE,    /**< LEAVE, CLOSE                                     */
    PROG_FLOW_ONE,      /**< one command                                      */
    PROG_FLOW_BACKUP,   /**< YGE: the card saves the backup, then WRITE       */
};

/** @brief What happened last; a screen has the text.  The codes in a detail
 *         are the kind's own. */
typedef enum {
    PROG_MSG_NONE = 0,      /**< nothing */
    PROG_MSG_ARMED,         /**< refused: the bench is ARMED                  */
    PROG_MSG_STOPPED,       /**< refused: STOP is latched                     */
    PROG_MSG_NO_LINK,       /**< no IOmcu answers                             */
    PROG_MSG_NO_PAGE,       /**< the IOmcu does not have the page             */
    PROG_MSG_BUSY,          /**< another operation runs                       */
    PROG_MSG_HELD,          /**< a pin is held already                        */
    PROG_MSG_RANGE,         /**< a value of CONNECT is out of range           */
    PROG_MSG_NOT_READY,     /**< no ESC has answered                          */
    PROG_MSG_NOT_READ,      /**< the settings were not read                   */
    PROG_MSG_READ_ONLY,     /**< the settings are not written; YGE: detail,
                                 the oy_ref_t of why                          */
    PROG_MSG_STALE,         /**< the draft is of an older read copy           */
    PROG_MSG_NO_CHANGE,     /**< the draft equals the read copy               */
    PROG_MSG_REFUSED,       /**< the page refused: detail, its refusal        */
    PROG_MSG_NO_LINE,       /**< OPEN: no resources for the line              */
    PROG_MSG_SUPPLY,        /**< the supply failed                            */
    PROG_MSG_TIMEOUT,       /**< BY HAND: no word of the operator in time     */
    PROG_MSG_CUT,           /**< a stop ended it                              */
    PROG_MSG_SESSION,       /**< the session: detail, its result              */
    PROG_MSG_NOT_BACK,      /**< the output did not take the pin back         */
    PROG_MSG_NO_ANSWER,     /**< the IOmcu or the card did not answer         */
    PROG_MSG_RESTARTED,     /**< the IOmcu started again, or another writer   */
    PROG_MSG_NACK,          /**< a frame refused: detail, a link_nack_t       */
    PROG_MSG_DROPPED,       /**< a stop came before the command went          */
    PROG_MSG_ABORTED,       /**< ABORT ended it; the pin stays held           */
    PROG_MSG_HAND_WAIT,     /**< BY HAND: connect the ESC's power             */
    PROG_MSG_READ_DONE,     /**< the settings are read                        */
    PROG_MSG_WRITE_DONE,    /**< written and read back                        */
    PROG_MSG_LEFT,          /**< the session ended, the pin back              */
    PROG_MSG_CLEARED,       /**< stop or fault cleared                        */
    PROG_MSG_FILE_REFUSED,  /**< a file refused: detail, why                  */
    PROG_MSG_LOAD_REFUSED,  /**< a load refused: detail, why                  */
    PROG_MSG_LOADED,        /**< a file is in the draft: detail, the values it
                                 changes                                      */
    PROG_MSG_ERROR,         /**< an error came before the start: nothing
                                 started                                      */
    PROG_MSG_OFF_ASKED,     /**< a supply was asked off since the CONNECT: it
                                 stays off                                    */
    PROG_MSG_MOVED,         /**< the port changed since the CONNECT: nothing
                                 started                                      */
    PROG_MSG_COUNT_BOTH,    /**< how many both kinds say                      */
    /* The ESC wire's alone. */
    PROG_MSG_ERASED = PROG_MSG_COUNT_BOTH, /**< AM32 settings erased: only a
                                 restore                                      */
    PROG_MSG_BACKUP_FIRST,  /**< the session's backup is not settled          */
    PROG_MSG_RESTORE_DONE,  /**< restored and read back                       */
    PROG_MSG_RESTORE_REFUSED, /**< detail, an ew_restore_t                    */
    PROG_MSG_END_ESC,       /**< past the ESC wire's last                     */
    /* YGE's alone. */
    PROG_MSG_GUARD = PROG_MSG_END_ESC, /**< the guard refuses the draft:
                                 detail, an oy_ref_t                          */
    PROG_MSG_BACKUP_RAM,    /**< the backup did not reach the card: the old
                                 values are kept in RAM only; detail, a
                                 yge_prog_card_t                              */
    PROG_MSG_END,           /**< past the last                                */
} prog_msg_t;

/** @brief The page and the panel as the kind's last feed had them. */
typedef struct {
    page_req_phase_t phase; /**< where the link's module is                   */
    bool     known;     /**< the page was read                                */
    bool     held;      /**< it holds a pin, any writer's                     */
    uint8_t  state;     /**< its state                                        */
    uint16_t flags;     /**< its flags                                        */
    uint8_t  result;    /**< the last operation's result                      */
    uint8_t  ses;       /**< the session's last result                        */
    uint32_t answer_id; /**< the last command carried out; 0 none             */
    uint8_t  answer;    /**< what the link said: a page_req_start_t           */
    uint32_t outcomes;  /**< counts the outcomes handed out                   */
    const page_req_outcome_t *outcome; /**< the last of them                  */
    bool     stopped;   /**< STOP is latched at the panel                     */
    bool     armed;     /**< the bench is ARMED or asked to arm               */
    uint32_t errors;    /**< the panel's errors, counted                      */
    uint32_t offs;      /**< supplies asked off at the panel, counted         */
    uint32_t now_ms;    /**< the time, ms                                     */
} prog_seen_t;

/** @brief What the two kinds' pages say in different numbers. */
typedef struct {
    uint8_t op_leave;   /**< the operation LEAVE                              */
    uint8_t ses_cut[2]; /**< the session's results of an ABORT that cut it    */
} prog_slot_kind_t;

/** @brief The slot. */
typedef struct {
    const prog_slot_kind_t *kind; /**< the page's numbers                     */
    prog_gate_t *gate;       /**< the pass is offered here; NULL for none     */
    uint32_t errors;         /**< the panel's errors at the last tap or hold  */
    uint32_t offs;           /**< its supplies asked off at the last CONNECT  */
    bool     was_read;       /**< that CONNECT's first read has ended well    */
    uint32_t next_id;        /**< the next command's id                       */
    uint32_t wait_id;        /**< the command out, 0 for none                 */
    uint32_t wait_ms;        /**< when it went                                */
    uint32_t outcomes_seen;  /**< outcomes taken                              */
    uint8_t  flow;           /**< what the commands are part of, PROG_FLOW_*  */
    uint8_t  out_new;        /**< out holds a command to hand over            */
    prog_cmd_t out;          /**< it                                          */
    uint16_t flags_seen;     /**< the flags FAULT and STOPPED at the last feed */
    uint16_t limit_mv;       /**< SUPPLY's upper voltage, mV; 0 for none      */
    uint16_t limit_ma;       /**< SUPPLY's upper limit, mA; 0 for none        */
    uint8_t  aborted;        /**< ABORT went: the outcome it cuts is its own  */
    prog_msg_t msg;          /**< the last message                            */
    uint16_t detail;         /**< its code                                    */
    uint32_t says;           /**< counts the messages said, modulo 2^32: a
                                  screen sees a message said again            */
} prog_slot_t;

/* ----------------------------------------------- the pass and the commands */

/**
 * @brief Sets up a gate: no pass offered.
 * @param g The gate.
 */
void prog_gate_init(prog_gate_t *g);

/**
 * @brief The link's task takes the pass of @p id.
 * @param g  The gate.
 * @param id The command's id.
 * @return true when it may be carried out.
 */
bool prog_gate_claim(prog_gate_t *g, uint32_t id);

/**
 * @brief Whether a command would switch a supply on after an error or an OFF
 *        that came since the tap or the hold that asked it: an OPEN or an ENTER
 *        with another count than now.
 * @param c      The command.
 * @param errors The panel's errors, counted.
 * @param offs   The supplies asked off at the panel, counted.
 * @return true: it is answered PAGE_REQ_START_ERROR and not carried out.
 */
bool prog_cmd_late(const prog_cmd_t *c, uint32_t errors, uint32_t offs);

/**
 * @brief Whether a command may go with a stop latched at the panel: CLOSE and
 *        LEAVE give the pin back, and ABORT cuts; nothing else starts under a
 *        stop.
 * @param kind    A prog_cmd_kind_t.
 * @param stopped STOP is latched.
 * @return true when it may go.
 */
bool prog_cmd_allowed(uint8_t kind, bool stopped);

/**
 * @brief Gives the link's module a command that carries nothing: BY HAND's
 *        word, READ, LEAVE, CLEAR, CLOSE or ABORT.
 * @param c        The command.
 * @param r        The module's request part.
 * @param op_leave The operation LEAVE on its page.
 * @return What it said; PAGE_REQ_START_OK for an ABORT, PAGE_REQ_START_ARG for
 *         a command of another kind.
 */
page_req_start_t prog_cmd_send(const prog_cmd_t *c, page_req_t *r, uint8_t op_leave);

/* ---------------------------------------------------------------- the slot */

/**
 * @brief Sets up a slot: empty, no message, no gate.
 * @param s    The slot.
 * @param kind The page's numbers.
 */
void prog_slot_init(prog_slot_t *s, const prog_slot_kind_t *kind);

/**
 * @brief A message.
 * @param s      The slot.
 * @param m      The message.
 * @param detail Its code.
 * @return @p m
 */
prog_msg_t prog_slot_say(prog_slot_t *s, prog_msg_t m, uint16_t detail);

/**
 * @brief Whether the slot is free for the operator's next command: every one
 *        asks here before it is made, as it writes over what the slot holds.
 * @param s   The slot.
 * @param now The page.
 * @return PROG_MSG_NONE; PROG_MSG_ABORTED while an ABORT stands that is not
 *         handed out yet, which leaves its word as it is; PROG_MSG_BUSY with a
 *         command or a flow under way, or the link not ready.
 */
prog_msg_t prog_slot_free_why(const prog_slot_t *s, const prog_seen_t *now);

/**
 * @brief The gate of everything that goes to the wire: SAFE, no stop latched,
 *        a page, and the slot free.
 * @param s   The slot.
 * @param now The page.
 * @return PROG_MSG_NONE, or why not.
 */
prog_msg_t prog_slot_wire_why(const prog_slot_t *s, const prog_seen_t *now);

/**
 * @brief The gate of what needs the page in one state besides.
 * @param s     The slot.
 * @param now   The page.
 * @param state A PAGE_REQ_ST_*.
 * @return PROG_MSG_NONE, or why not: PROG_MSG_NOT_READY in another state.
 */
prog_msg_t prog_slot_state_why(const prog_slot_t *s, const prog_seen_t *now,
                               uint8_t state);

/**
 * @brief Whether a voltage or a limit is out of range, the module's or
 *        SUPPLY's for this board and setting.
 * @param s  The slot.
 * @param mv The voltage, mV.
 * @param ma The limit, mA.
 * @return true when a voltage or a limit is out of range, the module's or
 *         SUPPLY's for this board and setting.
 */
bool prog_slot_supply_over(const prog_slot_t *s, uint16_t mv, uint16_t ma);

/**
 * @brief A command of the operator's, unless a gate refused it.
 * @param s    The slot.
 * @param now  The page.
 * @param why  What the gate said: anything but PROG_MSG_NONE becomes the
 *             message, and nothing is made.
 * @param flow What it is part of, PROG_FLOW_*.  PROG_FLOW_CONNECT starts a
 *             CONNECT or goes on with it: the errors and the supplies asked
 *             off so far are before it, and the last message goes.
 * @param kind What it asks, a prog_cmd_kind_t.
 * @return @p why
 */
prog_msg_t prog_slot_go(prog_slot_t *s, const prog_seen_t *now, prog_msg_t why,
                        uint8_t flow, uint8_t kind);

/**
 * @brief The operator's cut: ABORT, at once and past whatever is out.
 * @param s   The slot.
 * @param now The page.
 */
void prog_slot_abort(prog_slot_t *s, const prog_seen_t *now);

/**
 * @brief The frame's feed: the link's answer and the outcomes taken, and the
 *        flow's next command made.
 * @param s   The slot.
 * @param now The page.
 * @return The command it made, for the kind to fill in; PROG_CMD_NONE for
 *         none.
 */
uint8_t prog_slot_feed(prog_slot_t *s, const prog_seen_t *now);

/**
 * @brief The command to carry out, once.
 * @param s   The slot.
 * @param out Receives it.
 * @return true when there is one.
 */
bool prog_slot_take(prog_slot_t *s, prog_cmd_t *out);

/**
 * @brief SUPPLY's upper limits for this board and setting: a connect above
 *        them goes nowhere.
 * @param s      The slot; NULL does nothing.
 * @param max_mv The voltage, mV; 0 for only the module's.
 * @param max_ma The limit, mA; 0 for only the module's.
 */
void prog_slot_limits(prog_slot_t *s, uint16_t max_mv, uint16_t max_ma);

/**
 * @brief The last message, with its code.
 * @param s      The slot; NULL has none.
 * @param detail Receives the code; may be NULL.
 * @return The message.
 */
prog_msg_t prog_slot_message(const prog_slot_t *s, uint16_t *detail);

/**
 * @brief Whether a flow runs or a command is out.
 * @param s The slot; NULL has none.
 * @return true when a flow runs or a command is out.
 */
bool prog_slot_busy(const prog_slot_t *s);

/**
 * @brief Whether a CONNECT is under way, up to the end of its first read.
 * @param s The slot; NULL has none.
 * @return true while one is.
 */
bool prog_slot_connecting(const prog_slot_t *s);

/**
 * @brief Whether the page holds a pin, or is asked to: any writer's.  ARM, the
 *        runs that arm the bench and the band's SAFE chip wait for it.
 * @param s   The slot.
 * @param now The page.
 * @return true when the page holds a pin, or is asked to.
 */
bool prog_slot_holds_port(const prog_slot_t *s, const prog_seen_t *now);

/**
 * @brief Whether the page is known free with nothing asked of it, or the
 *        IOmcu has none.  Fails closed: a page not read yet, a command out and
 *        a CLOSE under way all say no.
 * @param s   The slot.
 * @param now The page.
 * @return true when the page is known free with nothing asked of it, or the
 *         IOmcu has none.
 */
bool prog_slot_idle(const prog_slot_t *s, const prog_seen_t *now);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PROG_SLOT_H */
