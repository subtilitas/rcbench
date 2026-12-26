/**
 * @file
 * @brief The planes on the card: the list of `Planes`, one plane read,
 *        written, renamed or deleted, and the servo ids of `Servos` to pick from.
 *
 * A request (plane_req_t) is carried out by plane_store_run() on the task
 * that has the card, against the functions of plane_io_t, so the same code
 * runs on a host without a card.  Each request gets one answer
 * (plane_done_t).  The text of a file travels in a buffer of the caller's,
 * PLANE_STORE_BUF bytes: a save's before the request, a read's after it.
 *
 * - PLANE_REQ_LIST: the planes among the next PLANE_LIST_LOOK folders of
 *   `Planes` after or before a name, in the order of the names without
 *   regard to case.  A folder without a plane.csv is none of them; done.name
 *   says where to go on, done.end that no folder is left.  A file that does
 *   not read as a plane is listed with why and where, never left out.
 * - PLANE_REQ_READ: the bytes of one plane.csv.
 * - PLANE_REQ_SAVE: the text as `plane.new` first, then plane.csv goes and
 *   plane.new takes its name.  A cut between the two leaves plane.new alone:
 *   the list and a read take it for plane.csv then.  With @c fresh the name
 *   has to be free, compared without regard to case: no folder, or one with
 *   no plane.csv and no whole plane.new; without it and without
 *   @c force the file on the card has to be the one the panel read (the
 *   CRC-32, cyclic redundancy check, of its bytes), or be gone, else
 *   PLANE_ST_CHANGED and nothing is written.
 * - PLANE_REQ_BATCH_READ: the bytes of one batch's file
 *   (plane_batch_file.h).
 * - PLANE_REQ_BATCH_SAVE: a batch's text, as `batch_NNN.new` first, then it
 *   takes its name.  With @c fresh the number has to be free, else
 *   PLANE_ST_EXISTS.
 * - RENAME and DELETE want the plane the panel read, by the same CRC-32, else
 *   PLANE_ST_CHANGED: another card may have one of its name.
 * - PLANE_REQ_RENAME: the plane's folder takes the name @c to.  Its files
 *   stay in it as they are, and none holds the plane's name.  The new name
 *   has to be free as for a fresh save; the plane's own in another case is.
 *   The step that counts is the rename of the folder.  FatFs writes the new
 *   entries before it takes the old ones out, the long name first and the
 *   short one last.  A power loss in between leaves one folder under both
 *   names, the old one whole or as its short name, DISCUS~1.  So `plane.ren`
 *   with both names stands in the folder from before the rename until after
 *   it: the list shows the new name alone then, and RENAME and DELETE answer
 *   PLANE_ST_TWICE.  A list takes the note out where only one name is left.
 * - PLANE_REQ_DELETE: an empty `plane.del` is made in the folder and says
 *   that a deletion began.  Then plane.new goes and plane.csv.  That one is
 *   the step that counts, one entry in one sector: with plane.csv or
 *   plane.new in the folder the plane is whole, whatever else is there, so
 *   one that a person puts back is safe.  The batches go next, plane.del and
 *   the folder last, when nothing else is in it.  At most PLANE_SWEEP_FILES
 *   files go with one request; done.end says that none is left to take,
 *   PLANE_ST_LEFT that one does not go.
 * - PLANE_REQ_SWEEP: the next files of a deleted plane.  A list does the
 *   same for the remains it meets.
 * - A save or a rename to a name whose folder holds such remains takes
 *   PLANE_SWEEP_FILES of them and answers PLANE_ST_MORE: the same request
 *   goes on.
 * - A repair of the card on a computer can leave a folder's name without a
 *   place on the card, and FatFs opens the card's root under it.  A save, a
 *   RENAME, a DELETE and a sweep answer PLANE_ST_DAMAGED there; a list takes
 *   nothing out.
 * - PLANE_REQ_SERVOS: the ids of `Servos`, highest serial first,
 *   PLANE_SERVOS_MAX at most.
 * - PLANE_REQ_SERVO_NEW: the next id under the prefix @c name, and its empty
 *   folder in `Servos`.  Its serial is one over the highest of the card and
 *   of @c serial, whatever the prefix, as NEW ID of SERVO counts.  The card
 *   is walked anew with each request, so two of them give two ids.
 * - PLANE_REQ_SERVO_DIR: the folder of the id @c name; one that is there
 *   stays as it is.
 *
 * One caller at a time: the lists are too large for a task's stack and work
 * in the caller's plane_done_t and in static room here.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "fm_io.h"
#include "fm_name.h"
#include "plane.h"
#include "plane_batch_file.h"
#include "plane_file.h"
#include "servo_id.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Folders one LIST request looks into: a file is read for each, so
 *         the card's task is back at its other work after as many. */
#define PLANE_LIST_LOOK 6u
/** @brief Servo ids a list holds at most. */
#define PLANE_SERVOS_MAX 96u
/** @brief The name a save writes first. */
#define PLANE_FILE_NEW "plane.new"
/** @brief In a folder: a deletion began.  Without plane.csv and plane.new
 *         beside it, what is there is the rest of a deleted plane. */
#define PLANE_FILE_DEL "plane.del"
/** @brief In a folder while it is renamed: the old name and the new one, a
 *         line each. */
#define PLANE_FILE_REN CARD_PLANE_REN
/** @brief Files of a deleted plane one request takes off the card. */
#define PLANE_SWEEP_FILES 16u

/** @brief Bytes of a request's text at least: the largest file and one more,
 *         so a larger one is seen to be larger. */
#define PLANE_STORE_BUF (PLANE_BATCH_MAX + 1u)
_Static_assert(PLANE_BATCH_MAX >= PLANE_FILE_MAX, "a plane's file fits too");

/** @brief How a request ended.  The numbers are stable. */
typedef enum {
    PLANE_ST_OK = 0,      /**< done                                        */
    PLANE_ST_ARG = 1,     /**< a NULL, no such request, no name of a folder */
    PLANE_ST_NO_CARD = 2, /**< no card                                     */
    PLANE_ST_MISSING = 3, /**< the plane is not on this card               */
    PLANE_ST_READ = 4,    /**< the card does not read                      */
    PLANE_ST_FULL = 5,    /**< the card is full                            */
    PLANE_ST_DENIED = 6,  /**< the card is write-protected                 */
    PLANE_ST_WRITE = 7,   /**< another failure of a write                  */
    PLANE_ST_EXISTS = 8,  /**< a fresh plane's name is taken               */
    PLANE_ST_CHANGED = 9, /**< the file is not the one read                */
    PLANE_ST_TWICE = 10,  /**< the plane's folder has two names on the
                               card                                        */
    PLANE_ST_MORE = 11,   /**< SAVE, BATCH_SAVE, RENAME: files of a deleted
                               plane had to go first and more are left: the
                               same request once more                      */
    PLANE_ST_LEFT = 12,   /**< a file of a deleted plane does not go; the
                               plane is deleted                            */
    PLANE_ST_UNSURE = 13, /**< RENAME, DELETE: the card failed in the step
                               that counts and does not say what it holds  */
    PLANE_ST_DAMAGED = 14, /**< the name leads to the card's root, not to a
                               folder of its own: nothing was written      */
    PLANE_ST_NO_ID = 15,  /**< SERVO_NEW: serial ZZZZZ is taken, none is
                               free                                        */
} plane_st_t;

/** @brief A request. */
typedef enum {
    PLANE_REQ_NONE = 0,   /**< none                      */
    PLANE_REQ_LIST,       /**< the planes                */
    PLANE_REQ_READ,       /**< one plane                 */
    PLANE_REQ_SAVE,       /**< one plane written         */
    PLANE_REQ_SERVOS,     /**< the servo ids             */
    PLANE_REQ_BATCH_READ, /**< one batch's file          */
    PLANE_REQ_BATCH_SAVE, /**< one batch's file written  */
    PLANE_REQ_RENAME,     /**< one plane, another name   */
    PLANE_REQ_DELETE,     /**< one plane off the card    */
    PLANE_REQ_SWEEP,      /**< a deleted plane's files   */
    PLANE_REQ_SERVO_NEW,  /**< the next servo id, made   */
    PLANE_REQ_SERVO_DIR,  /**< a servo id's folder       */
} plane_req_op_t;

/** @brief What is asked. */
typedef struct {
    uint8_t  op;                  /**< a plane_req_op_t                    */
    bool     back;                /**< LIST: the names before @c name, the
                                       nearest first; else those after it  */
    bool     incl;                /**< LIST: @c name itself too            */
    bool     fresh;               /**< SAVE: a new plane, its name free;
                                       BATCH_SAVE: a new number            */
    bool     force;               /**< SAVE, BATCH_SAVE, RENAME, DELETE: a
                                       plane that is not the one read too  */
    uint32_t crc;                 /**< with those: the CRC-32 of the plane's
                                       file as read                        */
    size_t   len;                 /**< SAVE, BATCH_SAVE: bytes of the text */
    uint16_t batch;               /**< BATCH_READ, BATCH_SAVE: its number  */
    uint32_t serial;              /**< SERVO_NEW: the highest serial the plane
                                       holds; SERVO_ID_NO_SERIAL for none  */
    char     name[FM_NAME_BUF];   /**< the plane; LIST: where to start, ""
                                       for the end; SERVO_NEW: the id's
                                       prefix; SERVO_DIR: the id           */
    char     to[FM_NAME_BUF];     /**< RENAME: the new name                */
} plane_req_t;

/** @brief A plane of the list. */
typedef struct {
    char     name[FM_NAME_BUF];   /**< the plane, its folder's name        */
    uint8_t  err;                 /**< a plane_file_err_t; the rest of a
                                       refused file is 0 but its line      */
    uint16_t line;                /**< the line it is refused at           */
    uint8_t  type;                /**< a plane_type_t                      */
    uint8_t  positions;           /**< its positions                       */
    uint8_t  servos;              /**< those with a servo                  */
    bool     on_node;             /**< its target is a servo node          */
    char     node[PLANE_NODE_NAME_SIZE]; /**< the node's name; "" for none */
} plane_entry_t;

/** @brief An answer. */
typedef struct {
    uint8_t  op;                  /**< the request's                       */
    uint8_t  result;              /**< a plane_st_t                        */
    uint32_t crc;                 /**< READ, SAVE: the CRC-32 of the file  */
    size_t   len;                 /**< READ, BATCH_READ: bytes in the
                                       buffer                              */
    uint16_t batch;               /**< the request's                       */
    char     name[FM_NAME_BUF];   /**< READ, SAVE: the plane; LIST: the last
                                       folder looked into; RENAME: the name
                                       the plane has now; SERVO_NEW,
                                       SERVO_DIR: the id                   */
    bool     end;                 /**< LIST: no folder is past @c name;
                                       DELETE, SWEEP: no file is left      */
    uint16_t total;               /**< SERVOS: how many the card has; LIST:
                                       folders with a name no plane can
                                       have, which are left out            */
    uint8_t  count;               /**< LIST, SERVOS: how many are held     */
    plane_entry_t plane[PLANE_LIST_LOOK];         /**< LIST                */
    char     servo[PLANE_SERVOS_MAX][SERVO_ID_SIZE]; /**< SERVOS           */
} plane_done_t;

/** @brief How a card function ended. */
typedef enum {
    PLANE_IO_OK = 0,      /**< done                      */
    PLANE_IO_MISSING,     /**< no such file              */
    PLANE_IO_FULL,        /**< no room                   */
    PLANE_IO_DENIED,      /**< write-protected           */
    PLANE_IO_ERROR,       /**< anything else             */
} plane_io_res_t;

/**
 * @brief An entry of a folder.
 * @param ctx    plane_io_t.walk's @c vctx.
 * @param name   The entry's name.
 * @param is_dir Whether it is a folder.
 */
typedef void (*plane_visit_fn)(void *ctx, const char *name, bool is_dir);

/** @brief The card's functions; every path is from the card's root. */
typedef struct {
    void *ctx;                    /**< handed to each function             */
    bool (*mounted)(void *ctx);   /**< whether the request's card is held  */
    /** @brief Hand every entry of @p dir to @p visit; a folder that is not
     *         there has none.  false when the card does not read. */
    bool (*walk)(void *ctx, const char *dir, plane_visit_fn visit,
                 void *vctx);
    /** @brief Up to @p cap bytes of @p path; -1 for no file, -2 for one
     *         that does not read. */
    int32_t (*read)(void *ctx, const char *path, char *buf, size_t cap);
    /** @brief @p path made or emptied, written and on the card. */
    plane_io_res_t (*write)(void *ctx, const char *path, const char *data,
                            size_t len);
    /** @brief The file or the folder @p from takes the name @p to, which is
     *         free or its own in another case. */
    plane_io_res_t (*rename)(void *ctx, const char *from, const char *to);
    /** @brief The file @p path goes. */
    plane_io_res_t (*remove)(void *ctx, const char *path);
    /** @brief The folder @p dir goes when it is empty; one with an entry in
     *         it and a file of that name stay and are an error. */
    plane_io_res_t (*remove_dir)(void *ctx, const char *dir);
    /** @brief The folder @p dir made, its parent there; OK when it was. */
    plane_io_res_t (*make_dir)(void *ctx, const char *dir);
} plane_io_t;

/**
 * @brief Carry out a request.
 * @param io   The card.
 * @param req  The request.
 * @param text The text of a save, the bytes of a read, room for the list's
 *             reads.
 * @param cap  Its size, at least PLANE_STORE_BUF bytes.
 * @param done Receives the answer.
 */
void plane_store_run(const plane_io_t *io, const plane_req_t *req, char *text,
                     size_t cap, plane_done_t *done);

#ifdef __cplusplus
}
#endif
