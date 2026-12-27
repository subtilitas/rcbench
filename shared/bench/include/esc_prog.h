/**
 * @file
 * @brief The programmer for an ESC (electronic speed controller) over its signal
 *        wire as a screen runs it: the session, its gate and its messages,
 *        through the panel's half of the ESC_WIRE page (esc_link.h).
 *
 * The session runs on the IOmcu.  This model asks and follows:
 *
 *   - CONNECT, esc_prog_connect(): OPEN, ENTER and READ, each after the one
 *     before ended well.  BY HAND stops at HAND_WAIT until esc_prog_hand_done().
 *     Refused, with nothing sent, on an ARMED bench, with STOP latched, on an
 *     IOmcu without the page, with a pin held already, and with the supply's
 *     values out of the page's range.  The voltage and the limit are the
 *     caller's: this model has no default.
 *   - esc_prog_read(): READ again.
 *   - esc_prog_write(): WRITE of a draft made from the read copy, after the
 *     session's backup is settled (esc_prog_file.c).  Refused on a page that is
 *     not written, on a stale read copy, and for a draft equal to the copy.
 *   - esc_prog_leave(): LEAVE, when the ESC is in its bootloader, then CLOSE.
 *   - esc_prog_clear() clears a stop or a fault; esc_prog_close() gives the pin
 *     back, one another writer holds included.
 *
 * A stop reaches the page by the task that owns the link (page_req_stop()), not
 * through this model; esc_prog_abort() is the operator's cut.
 *
 * Every refusal and outcome becomes one message (prog_msg_t).  A screen has
 * the texts.  Whether a pin is held counts any writer's: the bench console's, and
 * one held over a panel restart until its CLOSE (esc_prog_holds_port()).
 *
 * Pure C.  The caller hands in esc_prog_feed_t every frame and carries out
 * esc_prog_next_cmd()'s commands on the link's task, one at a time.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ESC_PROG_H
#define RCBENCH_ESC_PROG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esc_link.h"
#include "ew_file.h"
#include "ew_map.h"
#include "link_pages_esc.h"
#include "prog_slot.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief An OPEN's target on the servo node's port S<k>: this bit and k,
 *         1 to 9 (rio_esc.h).  No LINK_EW_W_TARGET value carries it. */
#define ESC_PROG_TARGET_NODE 0x8000u

/** @brief One command for the link's task. */
typedef struct {
    prog_cmd_t h;      /**< what every command has                            */
    uint16_t target;   /**< OPEN: LINK_EW_W_TARGET's value                    */
    esc_link_power_t power; /**< ENTER                                        */
    uint16_t reads;    /**< WRITE, RESTORE: LINK_EW_READS                     */
    uint16_t read_crc; /**< WRITE, RESTORE: LINK_EW_READ_CRC                  */
    uint16_t len;      /**< WRITE, RESTORE: bytes of @c draft                 */
    uint8_t  draft[ESC_LINK_PAGE_MAX];    /**< WRITE, RESTORE                 */
    uint8_t  identity[LINK_ED_BLOCK_BYTES]; /**< RESTORE: block LINK_ED_BACKUP */
} esc_prog_cmd_t;

/**
 * @brief Gives the link's module a command, on the task that owns the link.
 *        The caller has judged it: its pass, prog_cmd_late(), prog_cmd_allowed()
 *        and its own bench.
 * @param c The command.
 * @param l The module.
 * @return What it said; PAGE_REQ_START_OK for an ABORT.
 */
page_req_start_t esc_prog_cmd_send(const esc_prog_cmd_t *c, esc_link_t *l);

/** @brief The pass a command needs to be carried out. */
typedef prog_gate_t esc_prog_gate_t;

/**
 * @brief Sets up a gate: no pass offered.
 * @param gate The gate.
 */
static inline void esc_prog_gate_init(esc_prog_gate_t *gate)
{
    prog_gate_init(gate);
}

/** @brief What the model is fed every frame. */
typedef struct {
    uint32_t now_ms;      /**< the time, ms                                   */
    esc_link_readout_t rd; /**< the page                                      */
    esc_link_image_t image; /**< the read copy                                */
    uint32_t answer_id;   /**< the last command carried out; 0 none           */
    uint8_t  answer;      /**< what the link said: an page_req_start_t        */
    uint32_t outcomes;    /**< counts the outcomes handed out                 */
    page_req_outcome_t outcome; /**< the last of them                         */
    bool     stopped;     /**< STOP is latched at the panel                   */
    bool     armed;       /**< the bench is ARMED or asked to arm             */
    uint32_t errors;     /**< the panel's errors, counted, that a tap or a
                              hold now comes after; while a run works off a
                              hold, those before that hold                 */
    uint32_t offs;       /**< supplies asked off at the panel, counted: the
                              PD mini's output, PROG 5V, a servo node's
                              port and rail                                */
} esc_prog_feed_t;

/** @brief What CONNECT asks. */
typedef struct {
    uint16_t target;       /**< LINK_EW_W_TARGET's value                      */
    esc_link_power_t power; /**< the power, with the caller's voltage and limit */
} esc_prog_connect_t;

/** @brief The session's backup, from the first full read. */
typedef enum {
    ESC_PROG_BACKUP_NONE = 0, /**< no read yet                                */
    ESC_PROG_BACKUP_OWED,     /**< read; the file has not gone to the card    */
    ESC_PROG_BACKUP_SETTLED,  /**< saved, or the operator goes without a card */
} esc_prog_backup_t;

/** @brief The state of the model. */
typedef struct {
    prog_slot_t s;           /**< the command, its flow and the message       */
    esc_prog_feed_t f;       /**< the last feed                               */
    esc_prog_cmd_t out;      /**< what the slot's command carries             */
    esc_prog_connect_t conn; /**< CONNECT's values                            */
    uint16_t file_line;      /**< PROG_MSG_FILE_REFUSED: the line of the
                                  file the refusal is at, from 1; 0 for none  */
    uint8_t  backup_state;   /**< an esc_prog_backup_t                        */
    uint32_t backup_gen;     /**< the image it was taken from                 */
    ew_file_t file;          /**< the session's backup                        */
    ew_file_t loaded;        /**< a file as read                              */
    ew_file_load_t load;     /**< what it does to the read copy               */
} esc_prog_t;

/**
 * @brief Sets up the model.
 * @param p The model.
 */
void esc_prog_init(esc_prog_t *p);

/**
 * @brief The gate the link's task claims each command at; NULL for none.
 * @param p The model.
 * @param g The gate.
 */
void esc_prog_gate_set(esc_prog_t *p, esc_prog_gate_t *g);

/**
 * @brief The frame's feed: outcomes taken, and the flow's next command made.
 * @param p The model.
 * @param f The feed.
 */
void esc_prog_feed(esc_prog_t *p, const esc_prog_feed_t *f);

/**
 * @brief The command to carry out, once.
 * @param p   The model.
 * @param out Receives it.
 * @return true when there is one.
 */
bool esc_prog_next_cmd(esc_prog_t *p, esc_prog_cmd_t *out);

/**
 * @brief CONNECT.
 * @param p The model.
 * @param c The target and the power.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_connect(esc_prog_t *p, const esc_prog_connect_t *c);

/**
 * @brief Why esc_prog_connect() would refuse now; it asks nothing.
 * @param p The model.
 * @param c The values.
 * @return PROG_MSG_NONE when it would go, else why not.
 */
prog_msg_t esc_prog_connect_why(const esc_prog_t *p,
                                      const esc_prog_connect_t *c);

/**
 * @brief BY HAND: the ESC has its power.
 * @param p The model.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_hand_done(esc_prog_t *p);

/**
 * @brief READ the ESC's page again.
 * @param p The model.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_read(esc_prog_t *p);

/**
 * @brief ENTER again on a pin held in OPEN.  The power is the caller's, what its page
 *        shows: the model keeps none of its own for this.
 * @param p The model.
 * @param c The values; its target is not used, as the pin stays held.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_enter_again(esc_prog_t *p, const esc_prog_connect_t *c);

/**
 * @brief Why esc_prog_enter_again() would refuse now; it asks nothing.
 * @param p The model.
 * @param c The values.
 * @return PROG_MSG_NONE when it would go, else why not.
 */
prog_msg_t esc_prog_again_why(const esc_prog_t *p,
                                    const esc_prog_connect_t *c);

/**
 * @brief WRITE a draft of the read copy.
 * @param p     The model.
 * @param draft The draft.
 * @param len   Its bytes, the read copy's.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_write(esc_prog_t *p, const uint8_t *draft, uint16_t len);

/**
 * @brief LEAVE, then CLOSE.
 * @param p The model.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_leave(esc_prog_t *p);

/**
 * @brief CLEAR a stop or fault.
 * @param p The model.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_clear(esc_prog_t *p);

/**
 * @brief CLOSE: the pin back, whoever opened it.
 * @param p The model.
 * @return PROG_MSG_NONE when it goes, else why not.
 */
prog_msg_t esc_prog_close(esc_prog_t *p);

/**
 * @brief The operator's cut: ABORT, at once and past whatever is out.
 * @param p The model.
 */
void esc_prog_abort(esc_prog_t *p);

/**
 * @brief Whether the page holds a pin, or is asked to: any writer's.  ARM, the
 *        motor's TARGET row, a run that arms the bench wait for it.
 * @param p The model.
 * @return true when the page holds a pin, or is asked to.
 */
bool esc_prog_holds_port(const esc_prog_t *p);

/**
 * @brief Whether the page is known free with nothing asked of it, or the IOmcu
 *        has none.  Fails closed: a page not read yet, a command out and a
 *        CLOSE under way all say no.
 * @param p The model.
 * @return true when the page is known free with nothing asked of it, or the
 *         IOmcu has none.
 */
bool esc_prog_idle(const esc_prog_t *p);

/**
 * @brief Whether the readout says a pin is held: the link's task's word for the
 *        PROG page and the supply's error rule.
 * @param rd The readout.
 * @return true when the readout says a pin is held.
 */
bool esc_prog_port_taken(const esc_link_readout_t *rd);

/**
 * @brief The programming port the readout says is held, for the band's SAFE
 *        chip.
 * @param rd The readout.
 * @return 0 to 3; -1 when no pin is held, or an output slot's is.
 */
int esc_prog_taken_port(const esc_link_readout_t *rd);

/* --- the session's backup and files (esc_prog_file.c) -------------------- */

/**
 * @brief The session's backup, from the read copy: taken at the first full read
 *        of a session, and called by esc_prog_feed().
 * @param p The model.
 */
void esc_prog_backup_follow(esc_prog_t *p);

/**
 * @brief Where the session's backup stands.
 * @param p The model.
 * @return An esc_prog_backup_t.
 */
esc_prog_backup_t esc_prog_backup_state(const esc_prog_t *p);

/**
 * @brief The backup's text for the card (shared/logfile/servo_store.h, stem
 *        EW_FILE_STEM).
 * @param p    The model.
 * @param out  Takes the text, without a terminator.
 * @param size Bytes at @p out; EW_FILE_MAX always fits.
 * @return Bytes written; 0 when no backup is held.
 */
size_t esc_prog_backup_text(const esc_prog_t *p, char *out, size_t size);

/**
 * @brief The backup is settled: the card has it, or the operator goes without one.
 * @param p The model.
 */
void esc_prog_backup_settled(esc_prog_t *p);

/**
 * @brief The operator's next action: the word goes.
 * @param p The model.
 */
void esc_prog_word_clear(esc_prog_t *p);

/**
 * @brief Arriving with the pin free and no flow: everything goes but LEFT, the link's
 *        state and an error that says what ended the flow, which go at the next action.
 * @param p The model.
 */
void esc_prog_word_on_free(esc_prog_t *p);

/** @brief Why the session has no backup to make. */
typedef enum {
    ESC_PROG_NO_BACKUP_HAS = 0,   /**< one can be made                        */
    ESC_PROG_NO_BACKUP_NOT_READ,  /**< no read copy                           */
    ESC_PROG_NO_BACKUP_ERASED,    /**< an erased page is no backup            */
    ESC_PROG_NO_BACKUP_MUSIC,     /**< `music` holds a byte the format has not */
    ESC_PROG_NO_BACKUP_FORMAT,    /**< the read copy gives no file            */
} esc_prog_no_backup_t;

/**
 * @brief Why no backup can be made of the read copy.
 * @param p The model.
 * @return ESC_PROG_NO_BACKUP_HAS, or why not.
 */
esc_prog_no_backup_t esc_prog_no_backup(const esc_prog_t *p);

/** @brief The first line of the record of a write. */
#define ESC_PROG_RECORD_HEAD "RCBENCH ESCW RECORD 1"
/** @brief Bytes of the record of a write: a line per ESCape32 key changed in front
 *         of a whole file. */
#define ESC_PROG_RECORD_MAX (EW_FILE_MAX + (size_t)EW_E32_KEYS * 72u + 64u)

/**
 * @brief The record of a write for the card, ESCW.TXT: a first line, the target
 *        and its GPIO, one line `NAME: old -> new` per field the draft changes,
 *        `before`, then the ESC as read in the text of ew_file.h.
 * @param p     The model.
 * @param draft The draft, of the read copy's length.
 * @param out   Takes the text, without a terminator.
 * @param size  Bytes at @p out; ESC_PROG_RECORD_MAX always fits.
 * @return Bytes written; 0 with no read copy, or for a @p size too small.
 */
size_t esc_prog_record_text(const esc_prog_t *p, const uint8_t *draft, char *out,
                            size_t size);

/**
 * @brief A file against the ESC: what a load changes.
 * @param p    The model.
 * @param text The file.
 * @param len  Its bytes.
 * @param line Receives the line of a refusal; may be NULL.
 * @return PROG_MSG_LOADED, PROG_MSG_FILE_REFUSED or
 *         PROG_MSG_LOAD_REFUSED, with the code in the message's detail.
 */
prog_msg_t esc_prog_file_load(esc_prog_t *p, const char *text, size_t len,
                                  unsigned *line);

/**
 * @brief The line of the file the last PROG_MSG_FILE_REFUSED is at, from
 *        esc_prog_file_load() or esc_prog_file_restore().
 * @param p The model.
 * @return The line, from 1; 0 when the refusal has none.
 */
unsigned esc_prog_file_line(const esc_prog_t *p);

/**
 * @brief The draft of the last esc_prog_file_load() that was LOADED.
 * @param p   The model.
 * @param len Receives its bytes; may be NULL.
 * @return The draft, NULL for none.
 */
const uint8_t *esc_prog_file_draft(const esc_prog_t *p, uint16_t *len);

/**
 * @brief RESTORE a file onto an AM32 whose settings read erased.
 * @param p    The model.
 * @param text The file.
 * @param len  Its bytes.
 * @return PROG_MSG_NONE when it goes, else why not, with the code in the
 *         message's detail.
 */
prog_msg_t esc_prog_file_restore(esc_prog_t *p, const char *text, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_ESC_PROG_H */
