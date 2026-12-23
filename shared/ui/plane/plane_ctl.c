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

/** @brief The driver's state. */
typedef struct {
    bool     busy;           /**< a request is under way                  */
    bool     mounted;        /**< a card was mounted at the last frame    */
    unsigned mount;          /**< its mount's number                      */
    bool     owe_list;       /**< a list is owed                          */
    bool     owe_servos;     /**< the ids are owed                        */
    bool     owe_open;       /**< a read is owed                          */
    bool     owe_save;       /**< a save is owed                          */
    bool     force;          /**< the save writes over a changed file     */
    bool     opening;        /**< a read is asked and not answered        */
    bool     saving;         /**< a save is asked and not answered        */
    char     want[FM_NAME_BUF]; /**< the plane a read is for              */
    uint8_t  list;           /**< a plane_list_state_t                    */
    uint8_t  list_code;      /**< how the last list ended                 */
    uint8_t  count;          /**< entries of @c plane                     */
    uint16_t total;          /**< planes on the card                      */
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
/** @brief The last list. */
static plane_entry_t s_list[PLANE_LIST_MAX];
/** @brief The last ids. */
static char s_servo[PLANE_SERVOS_MAX][SERVO_ID_SIZE];
/** @brief The plane held. */
static plane_t s_plane;
/** @brief plane_file_parse()'s room. */
static plane_t s_work;
/** @brief A save's text and a read's answer. */
static char s_buf[PLANE_FILE_MAX + 1u];

void plane_ctl_init(void)
{
    memset(&k, 0, sizeof(k));
    (void)plane_init(&s_plane, PLANE_GLIDER);
}

char *plane_ctl_buffer(void) { return s_buf; }

size_t plane_ctl_buffer_size(void) { return sizeof(s_buf); }

bool plane_ctl_mounted(void) { return k.mounted; }

uint32_t plane_ctl_revision(void) { return k.rev; }

/** @brief A read or a save ended: the state, then the screen. */
static void answer(plane_req_op_t op, plane_st_t st,
                   const plane_file_res_t *file)
{
    k.opening = (op == PLANE_REQ_READ) ? false : k.opening;
    k.saving = (op == PLANE_REQ_SAVE) ? false : k.saving;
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
    if (k.owe_open) {
        k.owe_open = false;
        answer(PLANE_REQ_READ, PLANE_ST_NO_CARD, NULL);
    }
    if (k.owe_save) {
        k.owe_save = false;
        answer(PLANE_REQ_SAVE, PLANE_ST_NO_CARD, NULL);
    }
}

/** @brief The next request into @p req; whether there is one. */
static bool next(plane_req_t *req)
{
    memset(req, 0, sizeof(*req));
    k.asked = k.held;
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
    if (k.owe_open) {
        k.owe_open = false;
        req->op = (uint8_t)PLANE_REQ_READ;
        (void)snprintf(req->name, sizeof(req->name), "%s", k.want);
        return true;
    }
    if (k.owe_list) {
        k.owe_list = false;
        req->op = (uint8_t)PLANE_REQ_LIST;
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
    k.total = 0u;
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

/** @brief A read's answer: the plane held is replaced only by a whole one. */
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

/** @brief A save's answer. */
static void take_save(const plane_done_t *d)
{
    if (d->result == (uint8_t)PLANE_ST_OK) {
        k.fresh = false;
        k.crc = d->crc;
        k.saved = k.going;
    }
    answer(PLANE_REQ_SAVE, (plane_st_t)d->result, NULL);
}

void plane_ctl_done(const plane_done_t *d)
{
    k.busy = false;
    if (d == NULL) {
        return;
    }
    ++k.rev;
    switch ((plane_req_op_t)d->op) {
    case PLANE_REQ_LIST:
        k.list = (uint8_t)PLANE_LIST_READY;
        k.list_code = d->result;
        k.count = (d->count <= PLANE_LIST_MAX) ? d->count : 0u;
        k.total = d->total;
        memcpy(s_list, d->plane, sizeof(s_list));
        break;
    case PLANE_REQ_SERVOS:
        k.servos = (uint8_t)PLANE_LIST_READY;
        k.servo_count = (d->count <= PLANE_SERVOS_MAX) ? d->count : 0u;
        k.servo_total = d->total;
        memcpy(s_servo, d->servo, sizeof(s_servo));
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
    case PLANE_REQ_NONE:
    default:
        break;
    }
}

/* --------------------------------------------------------------- the lists */

void plane_ctl_ask_list(void)
{
    k.owe_list = true;
    k.list = (uint8_t)PLANE_LIST_READING;
    ++k.rev;
}

plane_list_state_t plane_ctl_list_state(void)
{
    return (plane_list_state_t)k.list;
}

uint8_t plane_ctl_list_code(void) { return k.list_code; }

const plane_entry_t *plane_ctl_planes(uint8_t *count, uint16_t *total)
{
    if (count != NULL) {
        *count = k.count;
    }
    if (total != NULL) {
        *total = k.total;
    }
    return s_list;
}

void plane_ctl_ask_servos(void)
{
    k.owe_servos = true;
    k.servos = (uint8_t)PLANE_LIST_READING;
    ++k.rev;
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

bool plane_ctl_saving(void) { return k.saving; }

bool plane_ctl_opening(void) { return k.opening; }

void plane_ctl_drop(void)
{
    other_plane();
    k.saved = k.edits;
    k.fresh = false;
    k.name[0] = '\0';
}
