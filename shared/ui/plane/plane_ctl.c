/**
 * @file
 * @brief The planes' driver.  See plane_ctl.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_ctl.h"

#include <stdio.h>
#include <string.h>

#include "plane_screen.h"

/** @brief Typed and scanned ids whose folders wait for the card at most: one
 *         for each servo a plane can have. */
#define ADD_MAX ((unsigned)PLANE_SHOWN_MAX)

/** @brief The driver's state. */
typedef struct {
    bool     busy;           /**< a request is under way                  */
    bool     mounted;        /**< a card was mounted at the last frame    */
    unsigned mount;          /**< its mount's number                      */
    bool     owe_list;       /**< a list is owed                          */
    bool     owe_servos;     /**< the ids are owed                        */
    bool     owe_open;       /**< a read is owed                          */
    bool     owe_save;       /**< a save is owed                          */
    bool     owe_batch;      /**< a batch's read is owed                  */
    bool     owe_rows;       /**< a batch's save is owed                  */
    bool     owe_rename;     /**< the plane held gets another name         */
    bool     owe_delete;     /**< the plane held goes from the card        */
    bool     owe_sweep;      /**< files of a deleted plane are left        */
    bool     moving;         /**< a rename or a deletion is not answered   */
    char     to[FM_NAME_BUF];    /**< the new name                         */
    char     swept[FM_NAME_BUF]; /**< the plane deleted last               */
    bool     owe_new;        /**< the next servo id is owed                */
    bool     making;         /**< it is asked and not answered             */
    char     prefix[SERVO_ID_PREFIX_MAX + 1u]; /**< its prefix             */
    uint32_t serial;         /**< the highest serial the plane has         */
    char     add[ADD_MAX][SERVO_ID_SIZE]; /**< ids without a folder yet,
                                  the oldest first                         */
    uint8_t  adds;           /**< entries of @c add                        */
    bool     owe_look;       /**< a batch is to be looked at               */
    bool     looking;        /**< the read under way is that               */
    uint16_t look;           /**< its number                               */
    bool     fresh_rows;     /**< its number has to be free               */
    bool     force_rows;     /**< over the rows of another plane's file    */
    uint16_t batch;          /**< the batch a read is for                 */
    bool     force;          /**< the save writes over a changed file     */
    bool     opening;        /**< a read is asked and not answered        */
    bool     saving;         /**< a save is asked and not answered        */
    char     want[FM_NAME_BUF]; /**< the plane a read is for              */
    uint8_t  list;           /**< a plane_list_state_t                    */
    uint8_t  list_code;      /**< how the last list ended                 */
    uint8_t  count;          /**< entries of @c s_list                    */
    uint16_t odd;            /**< folders with a name no plane can have   */
    char     from[FM_NAME_BUF]; /**< where the page's reading goes on     */
    bool     named;          /**< the page started at a name, not at an
                                  end                                     */
    bool     incl;           /**< @c from itself too                      */
    bool     back;           /**< the page is read towards the top        */
    bool     side;           /**< planes are on the side it started from  */
    bool     before;         /**< planes are before the page              */
    bool     after;          /**< planes are after it                     */
    uint8_t  servos;         /**< a plane_list_state_t                    */
    uint8_t  servo_count;    /**< entries of @c servo                     */
    uint16_t servo_total;    /**< ids on the card                         */
    uint32_t rev;            /**< plane_ctl_revision()                    */
    /* the plane held */
    char     name[FM_NAME_BUF]; /**< its name                             */
    bool     fresh;          /**< not saved once                          */
    uint32_t crc;            /**< the CRC-32 of its file as last read or
                                  written                                 */
    uint32_t edits;          /**< the changes made to it                  */
    uint32_t saved;          /**< @c edits the card has                   */
    uint32_t going;          /**< @c edits the save under way carries     */
    uint32_t held;           /**< counts the planes held: a new one, one
                                  read, one dropped                       */
    uint32_t asked;          /**< @c held when the request went out: an
                                  answer for another plane is dropped     */
} ctl_t;

/** @brief The driver's one instance. */
static ctl_t k;
/** @brief The page of the list, and one entry more, which says that planes
 *         follow. */
static plane_entry_t s_list[PLANE_LIST_PAGE + 1u];
/** @brief The last ids. */
static char s_servo[PLANE_SERVOS_MAX][SERVO_ID_SIZE];
/** @brief The plane held. */
static plane_t s_plane;
/** @brief plane_file_parse()'s room. */
static plane_t s_work;
/** @brief A save's text and a read's answer. */
static char s_buf[PLANE_STORE_BUF];
/** @brief The batch's rows. */
static plane_batch_data_t s_rows;
/** @brief The rows of a batch that is looked at. */
static plane_batch_data_t s_look;

void plane_ctl_init(void)
{
    memset(&k, 0, sizeof(k));
    (void)plane_init(&s_plane, PLANE_GLIDER);
    memset(&s_rows, 0, sizeof(s_rows));
    memset(&s_look, 0, sizeof(s_look));
}

char *plane_ctl_buffer(void) { return s_buf; }

size_t plane_ctl_buffer_size(void) { return sizeof(s_buf); }

bool plane_ctl_mounted(void) { return k.mounted; }

uint32_t plane_ctl_revision(void) { return k.rev; }

/**
 * @brief A read or a save ended: the state, then the screen.
 * @param op what was asked
 * @param st the card's answer
 * @param file how a file read parses; NULL without one
 */
static void answer(plane_req_op_t op, plane_st_t st,
                   const plane_file_res_t *file)
{
    k.opening = (op == PLANE_REQ_READ) ? false : k.opening;
    k.saving = (op == PLANE_REQ_SAVE) ? false : k.saving;
    k.moving = (op == PLANE_REQ_RENAME || op == PLANE_REQ_DELETE)
                   ? false : k.moving;
    ++k.rev;
    plane_screen_answer(op, st, file);
}

/** @brief What is owed, answered at once without a card. */
static void without_card(void)
{
    if (k.owe_list) {
        k.owe_list = false;
        k.list = (uint8_t)PLANE_LIST_READY;
        k.list_code = (uint8_t)PLANE_ST_NO_CARD;
        ++k.rev;
    }
    if (k.owe_servos) {
        k.owe_servos = false;
        k.servos = (uint8_t)PLANE_LIST_READY;
        ++k.rev;
    }
    k.adds = 0u;                /* the servo's first run makes its folder */
    if (k.owe_new) {
        k.owe_new = false;
        k.making = false;
        ++k.rev;
        plane_screen_new_id(PLANE_ST_NO_CARD, "");
    }
    if (k.owe_open) {
        k.owe_open = false;
        answer(PLANE_REQ_READ, PLANE_ST_NO_CARD, NULL);
    }
    if (k.owe_save) {
        k.owe_save = false;
        answer(PLANE_REQ_SAVE, PLANE_ST_NO_CARD, NULL);
    }
    if (k.owe_batch) {
        k.owe_batch = false;
        answer(PLANE_REQ_BATCH_READ, PLANE_ST_NO_CARD, NULL);
    }
    if (k.owe_rows) {
        k.owe_rows = false;
        answer(PLANE_REQ_BATCH_SAVE, PLANE_ST_NO_CARD, NULL);
    }
    if (k.owe_rename || k.owe_delete) {
        const plane_req_op_t op = k.owe_delete ? PLANE_REQ_DELETE
                                               : PLANE_REQ_RENAME;
        k.owe_rename = false;
        k.owe_delete = false;
        answer(op, PLANE_ST_NO_CARD, NULL);
    }
    k.owe_sweep = false;        /* the next list of that card goes on */
    if (k.owe_look) {
        k.owe_look = false;
        ++k.rev;
        plane_screen_looked(PLANE_ST_NO_CARD, NULL);
    }
}

/**
 * @brief A batch's request into @p req; whether there is one.
 * @param req receives it
 * @return false when none is owed, or the rows do not format
 */
static bool next_batch(plane_req_t *req)
{
    if (!k.owe_rows && !k.owe_batch) {
        return false;
    }
    (void)snprintf(req->name, sizeof(req->name), "%s", k.name);
    if (!k.owe_rows) {
        k.owe_batch = false;
        req->op = (uint8_t)PLANE_REQ_BATCH_READ;
        req->batch = k.batch;
        return true;
    }
    k.owe_rows = false;
    req->len = plane_batch_format(&s_plane, &s_rows, s_buf, sizeof(s_buf));
    if (req->len == 0u) {
        answer(PLANE_REQ_BATCH_SAVE, PLANE_ST_ARG, NULL);
        return false;
    }
    req->op = (uint8_t)PLANE_REQ_BATCH_SAVE;
    req->batch = s_rows.number;
    req->fresh = k.fresh_rows;
    req->force = k.force_rows;
    req->crc = k.crc;
    return true;
}

/** @brief A rename, a deletion or the rest of one.
 *  @param req Takes it. @return Whether there is one. */
static bool next_move(plane_req_t *req)
{
    if (!k.owe_rename && !k.owe_delete && !k.owe_sweep) {
        return false;
    }
    const bool sweep = !k.owe_rename && !k.owe_delete;
    req->crc = k.crc;
    (void)snprintf(req->name, sizeof(req->name), "%s",
                   sweep ? k.swept : k.name);
    if (sweep) {
        k.owe_sweep = false;
        req->op = (uint8_t)PLANE_REQ_SWEEP;
    } else if (k.owe_delete) {
        k.owe_delete = false;
        req->op = (uint8_t)PLANE_REQ_DELETE;
    } else {
        k.owe_rename = false;
        req->op = (uint8_t)PLANE_REQ_RENAME;
        (void)snprintf(req->to, sizeof(req->to), "%s", k.to);
    }
    return true;
}

/** @brief A servo's folder: a typed or scanned id's, or
 *         the next id's with the id.
 *  @param req Takes it. @return Whether there is one. */
static bool next_servo(plane_req_t *req)
{
    if (k.adds > 0u) {
        req->op = (uint8_t)PLANE_REQ_SERVO_DIR;
        (void)snprintf(req->name, sizeof(req->name), "%s", k.add[0]);
        --k.adds;
        memmove(k.add[0], k.add[1], k.adds * sizeof(k.add[0]));
        return true;
    }
    if (!k.owe_new) {
        return false;
    }
    k.owe_new = false;
    req->op = (uint8_t)PLANE_REQ_SERVO_NEW;
    req->serial = k.serial;
    (void)snprintf(req->name, sizeof(req->name), "%s", k.prefix);
    return true;
}

/**
 * @brief The next request into @p req; whether there is one.
 * @param req receives it; cleared first
 * @return false when nothing is owed, or the plane does not format
 */
static bool next(plane_req_t *req)
{
    memset(req, 0, sizeof(*req));
    k.asked = k.held;
    k.looking = false;
    /* The batch's rows before the plane: a cut between the two leaves the
     * rows ahead, and plane_batch_catch_up() brings the plane after. */
    if (next_batch(req) || next_move(req) || next_servo(req)) {
        return true;
    }
    if (k.owe_save) {
        k.owe_save = false;
        req->len = plane_file_format(&s_plane, s_buf, sizeof(s_buf));
        if (req->len == 0u) {
            answer(PLANE_REQ_SAVE, PLANE_ST_ARG, NULL);
            return false;
        }
        req->op = (uint8_t)PLANE_REQ_SAVE;
        req->fresh = k.fresh;
        req->force = k.force;
        req->crc = k.crc;
        (void)snprintf(req->name, sizeof(req->name), "%s", k.name);
        k.going = k.edits;
        return true;
    }
    if (k.owe_look) {
        k.owe_look = false;
        k.looking = true;
        req->op = (uint8_t)PLANE_REQ_BATCH_READ;
        req->batch = k.look;
        (void)snprintf(req->name, sizeof(req->name), "%s", k.name);
        return true;
    }
    if (k.owe_open) {
        k.owe_open = false;
        req->op = (uint8_t)PLANE_REQ_READ;
        (void)snprintf(req->name, sizeof(req->name), "%s", k.want);
        return true;
    }
    if (k.owe_list) {
        k.owe_list = false;
        req->op = (uint8_t)PLANE_REQ_LIST;
        req->back = k.back;
        req->incl = k.incl;
        (void)snprintf(req->name, sizeof(req->name), "%s", k.from);
        return true;
    }
    if (k.owe_servos) {
        k.owe_servos = false;
        req->op = (uint8_t)PLANE_REQ_SERVOS;
        return true;
    }
    return false;
}

/** @brief The card is gone, or another is in its place: both lists were the
 *         old one's.  The plane held stays. */
static void card_changed(void)
{
    k.count = 0u;
    k.odd = 0u;
    k.before = false;
    k.after = false;
    k.servo_count = 0u;
    k.servo_total = 0u;
    k.servos = (uint8_t)PLANE_LIST_NONE;
    k.list = (uint8_t)PLANE_LIST_NONE;
    ++k.rev;
    plane_screen_card_changed();
}

bool plane_ctl_tick(const plane_feed_t *f, plane_req_t *req)
{
    if (f == NULL || req == NULL) {
        return false;
    }
    const bool changed = f->mounted != k.mounted
                         || (f->mounted && f->mount != k.mount);
    k.mounted = f->mounted;
    k.mount = f->mount;
    if (changed) {
        card_changed();
    }
    if (k.busy) {
        return false;
    }
    if (!f->mounted) {
        without_card();
        return false;
    }
    k.busy = next(req);
    return k.busy;
}

/**
 * @brief A read's answer: the plane held is replaced only by a whole one.
 * @param d the answer; the file is in s_buf
 */
static void take_read(const plane_done_t *d)
{
    if (d->result != (uint8_t)PLANE_ST_OK) {
        answer(PLANE_REQ_READ, (plane_st_t)d->result, NULL);
        return;
    }
    const plane_file_res_t r = plane_file_parse(s_buf, d->len, &s_plane,
                                                &s_work);
    if (r.err == PLANE_FILE_OK) {
        (void)snprintf(k.name, sizeof(k.name), "%s", d->name);
        k.fresh = false;
        k.crc = d->crc;
        k.saved = ++k.edits;
        ++k.held;
    }
    answer(PLANE_REQ_READ, PLANE_ST_OK, &r);
}

/**
 * @brief A save's answer.
 * @param d the answer: the result, the name and the file's checksum
 */
static void take_save(const plane_done_t *d)
{
    if (d->result == (uint8_t)PLANE_ST_OK) {
        /* The file that was written is the plane's from now on. */
        (void)snprintf(k.name, sizeof(k.name), "%s", d->name);
        k.fresh = false;
        k.crc = d->crc;
        k.saved = k.going;
        if (k.edits == k.going) {       /* memory as the card has it */
            plane_drop_hidden(&s_plane);
        }
    }
    answer(PLANE_REQ_SAVE, (plane_st_t)d->result, NULL);
}

/** @brief Files of a deleted plane were in the way and more are left: the same
 *         request goes out again.  @param d The answer.
 *  @return true for one that does. */
static bool again(const plane_done_t *d)
{
    if (d->result != (uint8_t)PLANE_ST_MORE || k.asked != k.held) {
        return false;
    }
    k.owe_save = k.owe_save || d->op == (uint8_t)PLANE_REQ_SAVE;
    k.owe_rows = k.owe_rows || d->op == (uint8_t)PLANE_REQ_BATCH_SAVE;
    k.owe_rename = k.owe_rename || d->op == (uint8_t)PLANE_REQ_RENAME;
    return true;
}

/** @brief A rename's or a deletion's answer for the plane held.
 *  @param d The store's answer. */
static void take_move(const plane_done_t *d)
{
    if (d->op == (uint8_t)PLANE_REQ_RENAME
        && d->result == (uint8_t)PLANE_ST_OK) {
        (void)snprintf(k.name, sizeof(k.name), "%s", d->name);
    }
    answer((plane_req_op_t)d->op, (plane_st_t)d->result, NULL);
}

/** @brief Files of a deleted plane may be left: the next of them.
 *  @param d The answer to the last ones. */
static void sweep_on(const plane_done_t *d)
{
    if (d->result == (uint8_t)PLANE_ST_OK && !d->end) {
        (void)snprintf(k.swept, sizeof(k.swept), "%s", d->name);
        k.owe_sweep = true;
    }
}

/**
 * @brief A batch's file: its rows, or none and why.
 * @param d the answer; the file is in s_buf
 */
static void take_batch(const plane_done_t *d)
{
    if (d->result != (uint8_t)PLANE_ST_OK) {
        answer(PLANE_REQ_BATCH_READ, (plane_st_t)d->result, NULL);
        return;
    }
    const plane_file_res_t r = plane_batch_parse(s_buf, d->len, &s_plane,
                                                 &s_rows);
    answer(PLANE_REQ_BATCH_READ, PLANE_ST_OK, &r);
}

/** @brief The file of a batch that is looked at: its rows, whatever became of
 *         the plane, or none and why.  @param d The store's answer. */
static void take_look(const plane_done_t *d)
{
    plane_file_res_t r;
    memset(&r, 0, sizeof(r));
    ++k.rev;
    if (d->result != (uint8_t)PLANE_ST_OK) {
        memset(&s_look, 0, sizeof(s_look));
        plane_screen_looked((plane_st_t)d->result, NULL);
        return;
    }
    r = plane_batch_parse(s_buf, d->len, NULL, &s_look);
    plane_screen_looked(PLANE_ST_OK, &r);
}

/**
 * @brief Ask for a page of the list. The rows of before are gone.
 * @param from the name it starts from; "" for the list's end on that side
 * @param incl that name too
 * @param back towards the top
 * @param side planes are on the side it starts from
 */
static void begin_page(const char *from, bool incl, bool back, bool side)
{
    (void)snprintf(k.from, sizeof(k.from), "%s", from);
    k.named = from[0] != '\0';
    k.incl = incl;
    k.back = back;
    k.side = side;
    k.count = 0u;
    k.owe_list = true;
    k.list = (uint8_t)PLANE_LIST_READING;
    ++k.rev;
}

/** @brief The page is read as far as it goes: its order and what is beside
 *         it. */
static void end_page(void)
{
    const bool more = k.count > PLANE_LIST_PAGE;
    k.count = more ? (uint8_t)PLANE_LIST_PAGE : k.count;
    /* A page cut at the top, or a start whose planes are gone: from the
     * top. */
    if (k.back ? (!more && k.side && k.count < PLANE_LIST_PAGE)
               : (k.count == 0u && k.named)) {
        begin_page("", false, false, false);
        return;
    }
    for (uint8_t i = 0u; k.back && i < k.count / 2u; ++i) {
        const plane_entry_t e = s_list[i];
        s_list[i] = s_list[k.count - 1u - i];
        s_list[k.count - 1u - i] = e;
    }
    k.before = k.back ? more : k.side;
    k.after = k.back ? k.side : more;
    k.list = (uint8_t)PLANE_LIST_READY;
}

/**
 * @brief A list's answer: the page goes on until it is full and one more
 *         is seen, or the card has no other.
 * @param d the answer: some of the planes, and the last name looked at
 */
static void take_list(const plane_done_t *d)
{
    if (k.owe_list) {
        return;                 /* another page is asked since */
    }
    k.list_code = d->result;
    if (d->result != (uint8_t)PLANE_ST_OK) {
        k.count = 0u;
        k.before = false;
        k.after = false;
        k.list = (uint8_t)PLANE_LIST_READY;
        return;
    }
    k.odd = d->total;
    for (uint8_t i = 0u; i < d->count && i < PLANE_LIST_LOOK
                         && k.count <= PLANE_LIST_PAGE; ++i) {
        s_list[k.count++] = d->plane[i];
    }
    if (k.count <= PLANE_LIST_PAGE && !d->end) {
        (void)snprintf(k.from, sizeof(k.from), "%s", d->name);
        k.incl = false;
        k.owe_list = true;
        return;
    }
    end_page();
}

void plane_ctl_done(const plane_done_t *d)
{
    k.busy = false;
    if (d == NULL) {
        return;
    }
    if (again(d)) {
        return;
    }
    ++k.rev;
    switch ((plane_req_op_t)d->op) {
    case PLANE_REQ_LIST:
        take_list(d);
        plane_screen_listed();
        break;
    case PLANE_REQ_SERVOS:
        if (k.owe_servos) {
            break;              /* asked again since: that answer counts */
        }
        k.servos = (uint8_t)PLANE_LIST_READY;
        k.servo_count = (d->count <= PLANE_SERVOS_MAX) ? d->count : 0u;
        k.servo_total = d->total;
        memcpy(s_servo, d->servo, sizeof(s_servo));
        plane_screen_listed();
        break;
    case PLANE_REQ_READ:
        if (k.asked == k.held) {
            take_read(d);
        }
        break;
    case PLANE_REQ_SAVE:
        if (k.asked == k.held) {
            take_save(d);
        }
        break;
    case PLANE_REQ_BATCH_READ:
        if (k.asked == k.held) {
            (k.looking ? take_look : take_batch)(d);
        }
        break;
    case PLANE_REQ_RENAME:
    case PLANE_REQ_DELETE:
    case PLANE_REQ_SWEEP:
        if (d->op != (uint8_t)PLANE_REQ_RENAME) {
            sweep_on(d);
        }
        if (d->op == (uint8_t)PLANE_REQ_SWEEP) {
            if (d->result == (uint8_t)PLANE_ST_LEFT) {
                answer(PLANE_REQ_SWEEP, PLANE_ST_LEFT, NULL);
            }
        } else if (k.asked == k.held) {
            take_move(d);
        }
        break;
    case PLANE_REQ_BATCH_SAVE:
        if (k.asked == k.held) {
            answer(PLANE_REQ_BATCH_SAVE, (plane_st_t)d->result, NULL);
        }
        break;
    case PLANE_REQ_SERVO_NEW:
        if (k.asked == k.held) {
            k.making = false;
            plane_screen_new_id((plane_st_t)d->result, d->name);
        }
        break;
    case PLANE_REQ_SERVO_DIR:   /* the id is the plane's with or without */
    case PLANE_REQ_NONE:
    default:
        break;
    }
}

/* --------------------------------------------------------------- the lists */

void plane_ctl_ask_list(void)
{
    char first[FM_NAME_BUF] = "";
    if (k.count > 0u) {
        memcpy(first, s_list[0].name, sizeof(first));
    }
    begin_page(first, true, false, k.count > 0u && k.before);
}

void plane_ctl_turn_list(bool next)
{
    if (k.list != (uint8_t)PLANE_LIST_READY || k.count == 0u) {
        return;
    }
    if (next && k.after) {
        begin_page(s_list[k.count - 1u].name, false, false, true);
    } else if (!next && k.before) {
        begin_page(s_list[0].name, false, true, true);
    } else {                    /* round: the top, or the last page */
        begin_page("", false, !next, false);
    }
}

bool plane_ctl_list_turns(void) { return k.before || k.after; }

uint16_t plane_ctl_list_odd(void) { return k.odd; }

plane_list_state_t plane_ctl_list_state(void)
{
    return (plane_list_state_t)k.list;
}

uint8_t plane_ctl_list_code(void) { return k.list_code; }

const plane_entry_t *plane_ctl_planes(uint8_t *count)
{
    if (count != NULL) {
        /* None while a page is read: a row of before would open another
         * plane than the one under the finger. */
        *count = (k.list == (uint8_t)PLANE_LIST_READY) ? k.count : 0u;
    }
    return s_list;
}

void plane_ctl_ask_servos(void)
{
    k.owe_servos = true;
    k.servo_count = 0u;         /* no row of the last list to tap */
    k.servo_total = 0u;
    k.servos = (uint8_t)PLANE_LIST_READING;
    ++k.rev;
}

void plane_ctl_ask_new_id(const char *prefix, uint32_t serial)
{
    (void)snprintf(k.prefix, sizeof(k.prefix), "%s", prefix);
    k.serial = serial;
    k.owe_new = true;
    k.making = true;
    ++k.rev;
}

bool plane_ctl_new_id_busy(void) { return k.making; }

void plane_ctl_add_id(const char *id)
{
    for (uint8_t i = 0u; i < k.adds; ++i) {
        if (strcmp(k.add[i], id) == 0) {
            return;
        }
    }
    if (k.adds < ADD_MAX) {
        (void)snprintf(k.add[k.adds], sizeof(k.add[0]), "%s", id);
        ++k.adds;
    }
}

plane_list_state_t plane_ctl_servos_state(void)
{
    return (plane_list_state_t)k.servos;
}

const char (*plane_ctl_servos(uint8_t *count, uint16_t *total))[SERVO_ID_SIZE]
{
    if (count != NULL) {
        *count = k.servo_count;
    }
    if (total != NULL) {
        *total = k.servo_total;
    }
    return (const char (*)[SERVO_ID_SIZE])s_servo;
}

/* --------------------------------------------------------------- the plane */

void plane_ctl_ask_open(const char *name)
{
    (void)snprintf(k.want, sizeof(k.want), "%s", (name != NULL) ? name : "");
    k.owe_open = true;
    k.opening = true;
    ++k.rev;
}

/** @brief Another plane is held from now on: what was asked for the last one
 *         is off. */
static void other_plane(void)
{
    ++k.held;
    k.owe_open = false;
    k.opening = false;
    k.owe_save = false;
    k.saving = false;
    k.owe_batch = false;
    k.owe_rows = false;
    k.owe_look = false;
    k.owe_rename = false;
    k.owe_delete = false;
    k.moving = false;
    k.owe_new = false;
    k.making = false;
    ++k.rev;
}

void plane_ctl_new(plane_type_t type)
{
    other_plane();
    (void)plane_init(&s_plane, type);
    k.name[0] = '\0';
    k.fresh = true;
    k.crc = 0u;
    k.saved = k.edits;
    ++k.edits;
}

void plane_ctl_set_name(const char *name)
{
    (void)snprintf(k.name, sizeof(k.name), "%s", (name != NULL) ? name : "");
    ++k.rev;
}

const plane_t *plane_ctl_plane(void) { return &s_plane; }

plane_t *plane_ctl_edit(void) { return &s_plane; }

void plane_ctl_edited(void)
{
    ++k.edits;
    ++k.rev;
}

const char *plane_ctl_name(void) { return k.name; }

bool plane_ctl_fresh(void) { return k.fresh; }

bool plane_ctl_dirty(void) { return k.edits != k.saved; }

void plane_ctl_ask_save(bool force)
{
    k.owe_save = true;
    k.saving = true;
    k.force = force;
    ++k.rev;
}

void plane_ctl_ask_rename(const char *to)
{
    (void)snprintf(k.to, sizeof(k.to), "%s", (to != NULL) ? to : "");
    k.owe_rename = true;
    k.moving = true;
    ++k.rev;
}

void plane_ctl_ask_delete(void)
{
    k.owe_delete = true;
    k.moving = true;
    ++k.rev;
}

bool plane_ctl_moving(void) { return k.moving; }

plane_batch_data_t *plane_ctl_batch(void) { return &s_rows; }

void plane_ctl_ask_batch(unsigned number)
{
    k.batch = (uint16_t)number;
    k.owe_batch = true;
}

const plane_batch_data_t *plane_ctl_look(void) { return &s_look; }

void plane_ctl_ask_look(unsigned number)
{
    k.look = (uint16_t)number;
    k.owe_look = true;
}

void plane_ctl_save_batch(bool fresh, bool force)
{
    k.fresh_rows = fresh;
    k.force_rows = force;
    k.owe_rows = true;
}

bool plane_ctl_saving(void) { return k.saving; }

bool plane_ctl_opening(void) { return k.opening; }

uint32_t plane_ctl_held(void) { return k.held; }

void plane_ctl_restore(const plane_t *was)
{
    s_plane = *was;
    k.saved = ++k.edits;
    ++k.rev;
}

void plane_ctl_drop(void)
{
    other_plane();
    k.saved = k.edits;
    k.fresh = false;
    k.name[0] = '\0';
}
