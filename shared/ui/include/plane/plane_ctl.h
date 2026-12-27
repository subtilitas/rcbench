/**
 * @file
 * @brief The planes' driver between the PLANE screens and the task that has
 *        the card: the list, the plane being edited, its save and the known
 *        servos.
 *
 * The panel calls plane_ctl_tick() once a frame on the task that draws.  It
 * hands out at most one request (plane_store.h) at a time, a save's text in
 * plane_ctl_buffer(), and waits for plane_ctl_done() before the next.  The
 * card's task carries it out (plane_store_run()), so no screen waits for the
 * card.
 *
 * One plane is held at a time, in memory: a card pulled out while it is
 * edited takes nothing from it, and it is saved once a card is in again.  An
 * edit made while a save is under way leaves the plane unsaved.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "plane.h"
#include "plane_batch_file.h"
#include "plane_store.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What the panel tells the driver each frame. */
typedef struct {
    bool     mounted;   /**< a card is mounted                            */
    unsigned mount;     /**< the mount's number: a new one while mounted
                             is another card                              */
} plane_feed_t;

/** @brief A list's state. */
typedef enum {
    PLANE_LIST_NONE = 0, /**< none asked, or of a card that is gone       */
    PLANE_LIST_READING,  /**< asked, not answered                         */
    PLANE_LIST_READY,    /**< answered; the code says how                 */
} plane_list_state_t;

/** @brief Start: nothing asked, no plane held. */
void plane_ctl_init(void);

/**
 * @brief A frame: the feed taken in and the next request handed out.
 * @param f   The feed.
 * @param req Takes the request; a save's text is in plane_ctl_buffer().
 * @return true when @p req holds one to carry out.
 */
bool plane_ctl_tick(const plane_feed_t *f, plane_req_t *req);

/** @brief The text of a save and of a read's answer, the card task's only
 *         while a request is under way. @return plane_ctl_buffer_size()
 *         bytes. */
char *plane_ctl_buffer(void);

/** @brief The bytes of plane_ctl_buffer(). @return PLANE_STORE_BUF. */
size_t plane_ctl_buffer_size(void);

/**
 * @brief The answer to the request plane_ctl_tick() handed out.
 * @param d The answer; NULL as a request that failed.
 */
void plane_ctl_done(const plane_done_t *d);

/** @brief Whether the last feed said a card is mounted. @return true when it
 *         did. */
bool plane_ctl_mounted(void);

/* --------------------------------------------------------------- the lists */

/** @brief Planes a page of the list holds. */
#define PLANE_LIST_PAGE 5u

/** @brief Read the page of the list anew, from its first plane on; the top
 *         with none held.  Its rows are gone until it is read.  The driver
 *         asks for PLANE_LIST_LOOK folders at a time until the page is
 *         full and one more plane is seen, or the card has no other. */
void plane_ctl_ask_list(void);

/** @brief Turn the list a page, round at either end; nothing while one is
 *         read. @param next Towards the end, else towards the top. */
void plane_ctl_turn_list(bool next);

/** @brief Whether the card has planes beside the page. @return true for more
 *         than one page. */
bool plane_ctl_list_turns(void);

/** @brief Folders of `Planes` with a name no plane can have: they are in no
 *         page. @return How many. */
uint16_t plane_ctl_list_odd(void);

/** @brief The list's state. @return A plane_list_state_t. */
plane_list_state_t plane_ctl_list_state(void);

/** @brief How the last list ended. @return A plane_st_t. */
uint8_t plane_ctl_list_code(void);

/**
 * @brief The planes of the page read last.
 * @param count Receives how many, 0 while a page is read; may be NULL.
 * @return Them, by name.
 */
const plane_entry_t *plane_ctl_planes(uint8_t *count);

/** @brief Read the ids of `Servos` anew; the last ones are gone at once. */
void plane_ctl_ask_servos(void);

/** @brief Their state. @return A plane_list_state_t. */
plane_list_state_t plane_ctl_servos_state(void);

/**
 * @brief The ids of the last read, highest serial first.
 * @param count Receives how many are held; may be NULL.
 * @param total Receives how many the card has; may be NULL.
 * @return The ids, @p count of them.
 */
const char (*plane_ctl_servos(uint8_t *count, uint16_t *total))[SERVO_ID_SIZE];

/**
 * @brief Make the next servo id and its folder on the card.  The answer goes
 *        to plane_screen_new_id(); none comes when another plane is held by
 *        then.
 * @param prefix The id's prefix, one servo_id_prefix_check() takes.
 * @param serial The highest serial the plane has, SERVO_ID_NO_SERIAL for
 *               none: a servo of the plane need not have a folder yet.
 */
void plane_ctl_ask_new_id(const char *prefix, uint32_t serial);

/** @brief Whether that is asked and not answered.
 *  @return true when that is asked and not answered. */
bool plane_ctl_new_id_busy(void);

/**
 * @brief Make the folder of a typed id, so the lists have it.  Without a card
 *        there is none: the servo's first run makes it then.
 * @param id The id, whole and in upper case.
 */
void plane_ctl_add_id(const char *id);

/* --------------------------------------------------------------- the plane */

/**
 * @brief Read plane @p name from the card.  The answer goes to
 *        plane_screen_answer().
 * @param name The plane, as listed.
 */
void plane_ctl_ask_open(const char *name);

/**
 * @brief Hold a new plane, not on the card yet.
 * @param type Its type.
 */
void plane_ctl_new(plane_type_t type);

/**
 * @brief Name the new plane.
 * @param name Its name, one plane_dir() takes.
 */
void plane_ctl_set_name(const char *name);

/** @brief The plane held. @return It, to read; plane_ctl_edit() to change. */
const plane_t *plane_ctl_plane(void);

/** @brief The plane held, for a setter of plane.h: call plane_ctl_edited()
 *         after one that changed it. @return The plane, never NULL. */
plane_t *plane_ctl_edit(void);

/** @brief The plane held was changed: it is unsaved. */
void plane_ctl_edited(void);

/** @brief Its name. @return "" for a new one without. */
const char *plane_ctl_name(void);

/** @brief Whether it is new: not saved once. @return true when it is new. */
bool plane_ctl_fresh(void);

/** @brief Whether it holds changes the card does not.
 *  @return true when it holds changes the card does not. */
bool plane_ctl_dirty(void);

/**
 * @brief Save the plane held.  The answer goes to plane_screen_answer().
 * @param force Over a file another hand changed since it was read.
 */
void plane_ctl_ask_save(bool force);

/** @brief Whether a save is asked and not answered.
 *  @return true when a save is asked and not answered. */
bool plane_ctl_saving(void);

/**
 * @brief Give the plane held another name on the card.  The answer goes to
 *        plane_screen_answer(); plane_ctl_name() is the new name then.
 * @param to The name, one plane_dir() takes.
 */
void plane_ctl_ask_rename(const char *to);

/** @brief Take the plane held off the card.  The answer goes to
 *         plane_screen_answer(), the plane stays held; files that are left
 *         go with requests of their own. */
void plane_ctl_ask_delete(void);

/** @brief Whether a rename or a deletion is asked and not answered.
 *  @return true when a rename or a deletion is asked and not answered. */
bool plane_ctl_moving(void);

/** @brief Whether a read of a plane is asked and not answered.
 *  @return true when a read of a plane is asked and not answered. */
bool plane_ctl_opening(void);

/** @brief The plane held, by number: another one has another.
 *  @return The plane's number. */
uint32_t plane_ctl_held(void);

/**
 * @brief The plane as the card has it, back after a change that is not kept.
 * @param was It.
 */
void plane_ctl_restore(const plane_t *was);

/** @brief Drop the plane held and its changes. */
void plane_ctl_drop(void);

/* --------------------------------------------------------------- the batch */

/** @brief The batch's rows, held beside the plane: read and written by the
 *         batch (plane_batch_run.c). @return The rows, never NULL. */
plane_batch_data_t *plane_ctl_batch(void);

/**
 * @brief Read a batch's file of the plane held into plane_ctl_batch().  The
 *        answer goes to plane_screen_answer().
 * @param number The batch.
 */
void plane_ctl_ask_batch(unsigned number);

/** @brief The rows of the batch plane_ctl_ask_look() read last.
 *  @return The rows, never NULL. */
const plane_batch_data_t *plane_ctl_look(void);

/**
 * @brief Read a batch's file of the plane held into plane_ctl_look(), whatever
 *        became of the plane since.  The answer goes to
 *        plane_screen_looked().
 * @param number The batch.
 */
void plane_ctl_ask_look(unsigned number);

/**
 * @brief Write plane_ctl_batch() to its file.  The answer goes to
 *        plane_screen_answer().
 * @param fresh A new batch: its number has to be free.
 * @param force Onto a card whose plane is not the one read too.
 */
void plane_ctl_save_batch(bool fresh, bool force);

/** @brief A count of what the screens show of the driver: a change repaints
 *         them. @return The count; a new value means a change. */
uint32_t plane_ctl_revision(void);

#ifdef __cplusplus
}
#endif
