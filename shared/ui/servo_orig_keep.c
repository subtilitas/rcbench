/**
 * @file servo_orig_keep.c
 * @brief The records of servos' original values (servo_orig.h) between the
 *        programmers, the runs and their two stores: see servo_orig_keep.h.
 *
 * Fed by the runs through servo_limit_seam.c, and by the sessions a person
 * opens on the KST page or the HITEC page, which are followed once a frame.
 *
 * KST, Chaservo and Hitec are names or trademarks of their owners; they
 * are used here only to say which servos the records are for.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_orig_keep.h"

#include <stdio.h>
#include <string.h>

#include "hitec_panel.h"
#include "hitec_panel_run.h"
#include "kst_panel.h"
#include "run_span.h"
#include "servo_active.h"
#include "servo_id.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief The KST fields a run writes, in servo_orig.h's order. */
static const kst_field_id_t k_field[SERVO_ORIG_FIELDS] = {
    KST_F_LEFT_ANGLE, KST_F_RIGHT_ANGLE, KST_F_PULSE_LOWER, KST_F_PULSE_UPPER,
};

/** @brief Bytes of a record's name: its file, or its values. */
#define SERVO_ORIG_NAME 28u

/** @brief The records and their stores. */
static struct {
    servo_orig_list_t list; /**< the records                                */
    uint8_t (*mem)[SERVO_ORIG_BYTES]; /**< the two copies in memory          */
    uint8_t   slot;      /**< the newer of them                             */
    uint32_t  in_mem;    /**< the list's count in it                        */
    uint32_t  in_flash;  /**< and in the flash                              */
    uint32_t  tried_ms;  /**< the last write the flash did not take         */
    bool      failed;    /**< it did not                                    */
    bool      followed;  /**< a person's session is open                    */
    bool      writes;    /**< a write is under way in it                    */
    bool      of_run;    /**< one the run before sent, not the page         */
    servo_orig_read_t last; /**< the servo as last read                     */
    char      two[2][SERVO_ORIG_NAME]; /**< the two records that fit it, as
                               names; "" for none                           */
    bool      doubt;     /**< the last run's record names one in doubt      */
    bool      two_files; /**< each of them has its file                     */
    char      id[SERVO_ID_SIZE]; /**< the label's id the run began with     */
    void    (*sync)(const uint8_t *p, size_t n); /**< a copy in memory is
                               written: past the cache; NULL for none       */
    uint8_t   stored[SERVO_ORIG_BYTES]; /**< the flash's bytes              */
    size_t    stored_n;  /**< how many, 0 none                              */
} keep;                   /**< the one instance                              */

/* ------------------------------------------------------------- the stores */

/** @brief A changed list goes into the older copy in memory, so a restart in
 *         the middle leaves the other. */
static void to_memory(void)
{
    if (keep.mem != NULL && keep.in_mem != keep.list.seq) {
        keep.slot ^= 1u;
        uint8_t *to = keep.mem[keep.slot];
        const size_t n = servo_orig_put(&keep.list, to);
        if (keep.sync != NULL) {
            keep.sync(to, n);
        }
        keep.in_mem = keep.list.seq;
    }
}

void servo_orig_keep_start(uint8_t (*mem)[SERVO_ORIG_BYTES],
                           const uint8_t *flash, size_t n)
{
    memset(&keep, 0, sizeof(keep));
    keep.mem = mem;
    if (servo_orig_get(&keep.list, flash, n)) {
        keep.in_flash = keep.list.seq;
        keep.stored_n = servo_orig_put(&keep.list, keep.stored);
    }
    for (unsigned i = 0u; mem != NULL && i < 2u; ++i) {
        if (servo_orig_get(&keep.list, mem[i], SERVO_ORIG_BYTES)) {
            keep.in_mem = keep.list.seq;
            keep.slot = (uint8_t)i;
        }
    }
}

void servo_orig_keep_sync(void (*sync)(const uint8_t *p, size_t n))
{
    keep.sync = sync;
}

void servo_orig_keep_frame(bool may, uint32_t now_ms,
                           bool (*store)(const uint8_t *buf, size_t n))
{
    static uint8_t buf[SERVO_ORIG_BYTES];
    if (!may || run_span_on() || keep.in_flash == keep.list.seq
        || (keep.failed && now_ms - keep.tried_ms < SERVO_ORIG_RETRY_MS)) {
        return;
    }
    const size_t n = servo_orig_put(&keep.list, buf);
    const bool same = servo_orig_same(buf, n, keep.stored, keep.stored_n);
    if (same || store(buf, n)) {
        keep.in_flash = keep.list.seq;
        keep.failed = false;
        memcpy(keep.stored, buf, n);
        keep.stored_n = n;
        return;
    }
    if (!keep.failed) {
        ui_router_set_notice(TR(SOR_NO_FLASH));
    }
    keep.failed = true;
    keep.tried_ms = now_ms;
}

/* -------------------------------------------------------- the servo read */

/** @brief The four fields of an image of a KST servo.
 *  @param img the image  @param now receives them */
static void kst_fields(const kst_image_t *img, uint16_t now[SERVO_ORIG_FIELDS])
{
    for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
        now[f] = kst_field_get(img, k_field[f]);
    }
}

/** @brief The servo the KST programmer holds, as the records compare it.
 *  @param r receives it  @return false without a read that stands */
static bool kst_read(servo_orig_read_t *r)
{
    const kst_prog_t *p = kst_panel_model();
    memset(r, 0, sizeof(*r));
    if (!kst_prog_have_servo(p) || kst_prog_in_doubt(p)) {
        return false;
    }
    const kst_image_t *img = kst_prog_servo(p);
    kst_image_t rest;
    memset(&rest, 0, sizeof(rest));
    for (unsigned id = 0u; id < KST_F_COUNT; ++id) {
        /* The servo keeps DUTY_COPY by itself: no setting. */
        if (id != KST_F_DUTY_COPY) {
            (void)kst_field_set(&rest, (kst_field_id_t)id,
                                kst_field_get(img, (kst_field_id_t)id));
        }
    }
    r->family = SERVO_LIMRUN_FAM_KST;
    kst_fields(img, r->now);
    for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
        (void)kst_field_set(&rest, k_field[f], 0u);
    }
    _Static_assert(sizeof(rest.r) <= SERVO_ORIG_REST, "the registers fit");
    memcpy(r->rest, rest.r, sizeof(rest.r));
    return true;
}

/** @brief And the one the Hitec programmer holds: its series, DIRECTION,
 *         NEUTRAL and model; a classic one by its serial number too.
 *  @param r receives it  @return false without one a run could write */
static bool hitec_read(servo_orig_read_t *r)
{
    hitec_run_servo_t h;
    servo_ident_t id;
    memset(r, 0, sizeof(*r));
    if (!hitec_panel_run_servo(&h)) {
        return false;
    }
    memset(&id, 0, sizeof(id));
    lim_seam_hitec_ident(&id);
    r->family = h.series == (uint8_t)HITEC_D ? SERVO_LIMRUN_FAM_HITEC_D
                                             : SERVO_LIMRUN_FAM_HITEC_C;
    (void)snprintf(r->unit, sizeof(r->unit), "%s", id.unit);
    r->rest[0] = h.cw ? 1u : 0u;
    r->rest[1] = (uint8_t)h.mid;
    r->rest[2] = (uint8_t)(h.mid >> 8u);
    memcpy(&r->rest[3], id.model, sizeof(id.model));
    r->now[SERVO_ORIG_F_LEFT]  = h.value[0];
    r->now[SERVO_ORIG_F_RIGHT] = h.value[1];
    return true;
}

/** @brief Whether two reads say the same of a servo.
 *  @param a the one  @param b the other  @return true then */
static bool same_read(const servo_orig_read_t *a, const servo_orig_read_t *b)
{
    return a->family == b->family
           && memcmp(a->unit, b->unit, sizeof(a->unit)) == 0
           && memcmp(a->rest, b->rest, sizeof(a->rest)) == 0
           && memcmp(a->now, b->now, sizeof(a->now)) == 0;
}

/** @brief The servo of a family's programmer.
 *  @param fam servo_limrun_family_t  @param r receives it
 *  @return false without one */
static bool read_of(uint8_t fam, servo_orig_read_t *r)
{
    return fam == SERVO_LIMRUN_FAM_KST ? kst_read(r) : hitec_read(r);
}

/** @brief What a write from the page under way is to leave.
 *  @param kst the KST page's programmer, else the Hitec one
 *  @param to receives the four fields  @return false without one */
static bool page_writes(bool kst, uint16_t to[SERVO_ORIG_FIELDS])
{
    if (kst) {
        const kst_image_t *img = kst_prog_write_target(kst_panel_model());
        if (img != NULL) {
            kst_fields(img, to);
        }
        return img != NULL;
    }
    hitec_run_servo_t h;
    if (!hitec_prog_run_target(hitec_panel_model(), &h)) {
        return false;
    }
    memset(to, 0, sizeof(to[0]) * SERVO_ORIG_FIELDS);
    to[SERVO_ORIG_F_LEFT]  = h.value[0];
    to[SERVO_ORIG_F_RIGHT] = h.value[1];
    return true;
}

/** @brief KST's RESTORE writes the originals of the servo's record.  Without
 *         one, and with two that fit, it has nothing to write: the picture of
 *         a servo before would go into this one. */
static void to_programmer(void)
{
    const servo_orig_t *o = servo_orig_of(&keep.list);
    if (o != NULL && o->family == SERVO_LIMRUN_FAM_KST) {
        kst_prog_run_original(kst_panel_model(), o->value);
    } else {
        kst_prog_run_original(kst_panel_model(), NULL);
    }
}

/* ------------------------------------------------------- the two that fit */

/** @brief An end as the servo's page shows it: a Hitec D series one as its
 *         register, NEUTRAL and the travel (hitec_read()'s rest).
 *  @param o the record  @param g the end  @return it */
static unsigned shown(const servo_orig_t *o, uint8_t g)
{
    if (o->family == SERVO_LIMRUN_FAM_KST) {
        return o->value[g];
    }
    const hitec_run_servo_t h = {
        .series = o->family == SERVO_LIMRUN_FAM_HITEC_D
                      ? (uint8_t)HITEC_D : (uint8_t)HITEC_CLASSIC,
        .mid = (uint16_t)(o->rest[1] | ((unsigned)o->rest[2] << 8u)),
    };
    return (unsigned)hitec_run_to_reg(&h, g, o->value[g]);
}

/** @brief A record as a person finds it: its file, or its two ends, on a KST
 *         servo with PULSE LOWER and UPPER in whole us.
 *  @param o the record  @param b where it goes  @param n its size */
static void name_of(const servo_orig_t *o, char *b, size_t n)
{
    if (o->file[0] != '\0') {
        (void)snprintf(b, n, "%s", o->file);
        return;
    }
    const unsigned left = shown(o, SERVO_ORIG_F_LEFT);
    const unsigned right = shown(o, SERVO_ORIG_F_RIGHT);
    int32_t lo = 0, hi = 0;
    if (o->family == SERVO_LIMRUN_FAM_KST
        && kst_field_display(KST_F_PULSE_LOWER, o->value[SERVO_ORIG_F_LOWER],
                             &lo)
        && kst_field_display(KST_F_PULSE_UPPER, o->value[SERVO_ORIG_F_UPPER],
                             &hi)) {
        /* An end has three digits and a pulse four: the registers hold no
         * more, and the remainder tells the compiler. */
        (void)snprintf(b, n, "%u/%u %u-%uus", left % 1000u, right % 1000u,
                       (((unsigned)lo + 5u) / 10u) % 10000u,
                       (((unsigned)hi + 5u) / 10u) % 10000u);
    } else {
        (void)snprintf(b, n, "%u/%u", left, right);
    }
}

/** @brief The names of the two that fit the servo just read, or none.
 *  @return whether two do */
static bool two_noted(void)
{
    const servo_orig_t *o[2] = { NULL, NULL };
    const bool two = servo_orig_conflict(&keep.list, &o[0], &o[1]);
    for (unsigned i = 0u; i < 2u; ++i) {
        keep.two[i][0] = '\0';
        if (two) {
            name_of(o[i], keep.two[i], sizeof(keep.two[i]));
        }
    }
    keep.two_files = two && o[0]->file[0] != '\0' && o[1]->file[0] != '\0';
    return two;
}

bool servo_orig_keep_two(char *buf, size_t n)
{
    if (keep.two[0][0] == '\0') {
        return false;
    }
    if (keep.two_files) {
        (void)snprintf(buf, n, TR(SOR_TWO), keep.two[0], keep.two[1]);
    } else {
        (void)snprintf(buf, n, TR(SOR_TWO_VAL), keep.two[0], keep.two[1]);
    }
    return true;
}

void servo_orig_keep_how(char *buf, size_t n, bool kst)
{
    const char *page = kst ? TR(SVH_KST) : TR(SVH_HITEC);
    if (keep.two_files) {
        (void)snprintf(buf, n, TR(SOR_TWO_HOW), page);
    } else {
        (void)snprintf(buf, n, TR(SOR_TWO_SET), page);
    }
}

/* ---------------------------------------------------------------- the run */

void servo_orig_keep_begin(void)
{
    servo_orig_leave(&keep.list);
    keep.followed = false;
    keep.writes = false;
    keep.doubt = false;
    _Static_assert(SERVO_ID_SIZE == SERVO_ORIG_ID, "an id fits");
    (void)snprintf(keep.id, sizeof(keep.id), "%s", servo_active_id());
}

bool servo_orig_keep_first(uint8_t fam, servo_limrun_servo_t *sv)
{
    sv->base[0] = sv->base[1] = 0u;
    sv->base_backup[0] = '\0';
    sv->two_fit = false;
    if (!read_of(fam, &keep.last)) {
        return false;
    }
    servo_orig_leave(&keep.list);
    servo_orig_read(&keep.list, &keep.last);
    to_memory();
    sv->two_fit = two_noted();
    const servo_orig_t *o = servo_orig_of(&keep.list);
    if (o == NULL) {
        return true;
    }
    for (unsigned g = 0u; g < 2u; ++g) {
        sv->base[g]      = o->value[g];
        sv->base_side[g] = o->side[g];
    }
    (void)snprintf(sv->base_backup, sizeof(sv->base_backup), "%s", o->file);
    return true;
}

void servo_orig_keep_landed(uint8_t fam)
{
    if (read_of(fam, &keep.last)) {
        servo_orig_landed(&keep.list, keep.last.now);
        to_memory();
    }
}

bool servo_orig_keep_write(uint8_t fam, const uint16_t v[2], bool pulses)
{
    uint16_t want[SERVO_ORIG_FIELDS];
    if (!read_of(fam, &keep.last)) {
        return false;
    }
    memcpy(want, keep.last.now, sizeof(want));
    const unsigned at = pulses ? (unsigned)SERVO_ORIG_F_LOWER : 0u;
    for (unsigned g = 0u; g < 2u; ++g) {
        want[at + g] = v[g];
        if (pulses
            && !kst_field_raw_from_display(k_field[at + g], (int32_t)v[g],
                                           &want[at + g])) {
            return false;
        }
    }
    if (!servo_orig_write(&keep.list, &keep.last, want)) {
        return false;
    }
    servo_orig_label(&keep.list, keep.id);
    to_memory();
    return true;
}

void servo_orig_keep_sent(void)
{
    to_programmer();
}

const char *servo_orig_keep_file(const char *name)
{
    servo_orig_file(&keep.list, name);
    to_memory();
    const servo_orig_t *o = servo_orig_of(&keep.list);
    return keep.list.run && !keep.list.opened && o != NULL ? o->file : name;
}

bool servo_orig_keep_held(servo_orig_t *out)
{
    const servo_orig_t *o = servo_orig_of(&keep.list);
    if (o == NULL) {
        o = servo_orig_doubted(&keep.list);
    }
    if (o == NULL) {
        return false;
    }
    *out = *o;
    return true;
}

bool servo_orig_keep_doubt(void)
{
    return keep.doubt;
}

bool servo_run_put_back(const char *id, const uint16_t value[2])
{
    return servo_orig_closed(&keep.list, id, value);
}

void servo_orig_keep_end(bool passed, bool open, const int8_t side[2])
{
    servo_orig_label(&keep.list, keep.id);
    keep.doubt = servo_orig_doubted(&keep.list) != NULL;
    servo_orig_end(&keep.list, passed, open, side);
    to_memory();
}

/* ---------------------------------------------------- a person's sessions */

void servo_orig_keep_follow(void)
{
    servo_orig_read_t r;
    if (servo_limrun_running(&s.lim) || servo_rauto_running(&s.ra.run)) {
        return;
    }
    const bool kst = kst_panel_holds_port();
    if (!kst && !hitec_panel_holds_port()) {
        if (keep.followed) {
            keep.followed = false;
            keep.writes = false;
            servo_orig_leave(&keep.list);
        }
        return;
    }
    uint16_t to[SERVO_ORIG_FIELDS];
    const bool writes = page_writes(kst, to);
    if (keep.followed && writes) {
        if (!keep.of_run) {
            servo_orig_sent(&keep.list, keep.last.now, to);
            to_memory();
        }
        keep.writes = true;
        return;
    }
    keep.of_run = writes;       /* a stopped run's own, still on its way */
    if (!(kst ? kst_read(&r) : hitec_read(&r))
        || (keep.followed && !keep.writes && same_read(&r, &keep.last))) {
        return;
    }
    keep.writes = false;
    const bool first = !keep.followed;
    keep.followed = true;
    keep.last = r;
    servo_orig_read(&keep.list, &r);
    to_memory();
    to_programmer();
    (void)two_noted();
    char t[128];
    const servo_orig_t *o = servo_orig_of(&keep.list);
    if (!first) {
        return;
    }
    if (servo_orig_keep_two(t, sizeof(t))) {
        ui_router_set_notice(t);
    } else if (o != NULL && !kst) {
        /* The HITEC page has no RESTORE: it loads the file. */
        char x[SERVO_ORIG_NAME];
        name_of(o, x, sizeof(x));
        (void)snprintf(t, sizeof(t), TR(SOR_BEFORE), x);
        ui_router_set_notice(t);
    }
}
