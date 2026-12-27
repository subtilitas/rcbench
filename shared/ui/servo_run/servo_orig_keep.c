/**
 * @file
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
#include <time.h>

#include "hitec_panel.h"
#include "hitec_panel_run.h"
#include "kst_panel.h"
#include "run_span.h"
#include "servo_active.h"
#include "servo_id.h"
#include "sprog.h"
#include "ui_widgets.h"
#include "ui_wrap.h"
#include "wall_clock.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief The KST fields a run writes, in servo_orig.h's order. */
static const kst_field_id_t k_field[SERVO_ORIG_FIELDS] = {
    KST_F_LEFT_ANGLE, KST_F_RIGHT_ANGLE, KST_F_PULSE_LOWER, KST_F_PULSE_UPPER,
    KST_F_NEUTRAL,
};

/** @brief The records and their stores. */
static struct {
    servo_orig_list_t list; /**< the records                                */
    uint8_t (*mem)[SERVO_ORIG_BYTES]; /**< the two copies in memory          */
    uint8_t   slot;      /**< the newer of them                             */
    uint32_t  in_mem;    /**< the list's count in it                        */
    uint32_t  in_flash;  /**< and in the flash                              */
    uint32_t  tried_ms;  /**< the last write the flash did not take         */
    bool      failed;    /**< it did not                                    */
    bool      followed;  /**< a person's session read a servo               */
    servo_orig_read_t last; /**< the servo as last read                     */
    uint32_t  pick;      /**< the record a person chose to write back; 0
                               none                                         */
    uint8_t   page;      /**< the first record the list shows                */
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

/** @brief The active label's id.  @return it; "" for none */
static const char *label_id(void)
{
    const char *id = servo_active_id();
    return id != NULL ? id : "";
}

/** @brief The servo the KST programmer holds, as the records take it.
 *  @param r receives it  @return false without a read that stands */
static bool kst_read(servo_orig_read_t *r)
{
    const kst_prog_t *p = kst_panel_model();
    if (!kst_prog_have_servo(p) || kst_prog_in_doubt(p)
        || kst_prog_writing(p)) {
        return false;
    }
    r->who.family = SERVO_LIMRUN_FAM_KST;
    for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
        r->now[f] = kst_field_get(kst_prog_servo(p), k_field[f]);
    }
    return true;
}

/** @brief And the one the Hitec programmer holds.
 *  @param r receives it  @return false without one a run could write */
static bool hitec_read(servo_orig_read_t *r)
{
    hitec_run_servo_t h;
    servo_ident_t id;
    const hitec_prog_state_t st = hitec_prog_state(hitec_panel_model());
    memset(&id, 0, sizeof(id));
    if (st == HITEC_PROG_READING || st == HITEC_PROG_RECORDING
        || st == HITEC_PROG_WRITING || st == HITEC_PROG_BACKUP
        || !hitec_panel_run_servo(&h)) {
        return false;
    }
    lim_seam_hitec_ident(&id);
    r->who.family = h.series == (uint8_t)HITEC_D ? SERVO_LIMRUN_FAM_HITEC_D
                                                 : SERVO_LIMRUN_FAM_HITEC_C;
    r->who.cw  = h.cw;
    r->who.mid = h.mid;
    (void)snprintf(r->who.unit, sizeof(r->who.unit), "%s", id.unit);
    (void)snprintf(r->who.model, sizeof(r->who.model), "%s", id.model);
    r->now[SERVO_ORIG_F_LEFT]  = h.value[0];
    r->now[SERVO_ORIG_F_RIGHT] = h.value[1];
    return true;
}

/** @brief The servo of a family's programmer.
 *  @param fam servo_limrun_family_t  @param id its label's id
 *  @param r receives it  @return false without one */
static bool read_of(uint8_t fam, const char *id, servo_orig_read_t *r)
{
    memset(r, 0, sizeof(*r));
    if (!(fam == SERVO_LIMRUN_FAM_KST ? kst_read(r) : hitec_read(r))) {
        return false;
    }
    (void)snprintf(r->who.id, sizeof(r->who.id), "%s", id);
    return true;
}

/** @brief What a record's end is on the servo's page: a Hitec D series one
 *         as its register, NEUTRAL and the travel.
 *  @param o the record  @param g the end  @return the value the page shows */
static unsigned shown(const servo_orig_t *o, uint8_t g)
{
    if (o->who.family != SERVO_LIMRUN_FAM_HITEC_D) {
        return o->value[g];
    }
    const hitec_run_servo_t h = { .series = (uint8_t)HITEC_D,
                                  .mid = o->who.mid };
    return (unsigned)hitec_run_to_reg(&h, g, o->value[g]);
}

/** @brief A record of FINE CENTER alone: nothing but NEUTRAL was sent.
 *  @param o the record  @return true when only NEUTRAL was sent */
static bool center_only(const servo_orig_t *o)
{
    return o->value[SERVO_ORIG_F_NEUTRAL] != 0u
           && o->value[SERVO_ORIG_F_NEUTRAL] != o->sent[SERVO_ORIG_F_NEUTRAL]
           && memcmp(o->value, o->sent,
                     SERVO_ORIG_F_NEUTRAL * sizeof(o->value[0])) == 0;
}

/** @brief A record's values, on a KST servo with PULSE LOWER and UPPER in
 *         whole us; of FINE CENTER alone, its NEUTRAL.
 *  @param o the record  @param b where they go  @param n its size */
static void values_of(const servo_orig_t *o, char *b, size_t n)
{
    int32_t lo = 0, hi = 0;
    /* Sixteen bits: five digits at most, which the compiler counts. */
    const uint16_t l = (uint16_t)shown(o, SERVO_ORIG_F_LEFT);
    const uint16_t r = (uint16_t)shown(o, SERVO_ORIG_F_RIGHT);
    if (center_only(o)
        && kst_field_display(KST_F_NEUTRAL, o->value[SERVO_ORIG_F_NEUTRAL],
                             &lo)) {
        const uint16_t dus = (uint16_t)lo;
        (void)snprintf(b, n, "NEUTRAL %u.%uus", dus / 10u, dus % 10u);
    } else if (o->who.family == SERVO_LIMRUN_FAM_KST
        && kst_field_display(KST_F_PULSE_LOWER, o->value[SERVO_ORIG_F_LOWER],
                             &lo)
        && kst_field_display(KST_F_PULSE_UPPER, o->value[SERVO_ORIG_F_UPPER],
                             &hi)) {
        const uint16_t from = (uint16_t)((lo + 5) / 10);
        const uint16_t to = (uint16_t)((hi + 5) / 10);
        (void)snprintf(b, n, "%u/%u %u-%uus", l, r, from, to);
    } else {
        (void)snprintf(b, n, "%u/%u", l, r);
    }
}

/** @brief A record by its name, the one the card, the report, a batch and
 *         the pages use: its file, or its values.
 *  @param o the record  @param b where it goes  @param n its size */
static void name_of(const servo_orig_t *o, char *b, size_t n)
{
    if (o->file[0] != '\0') {
        (void)snprintf(b, n, "%s", o->file);
    } else {
        values_of(o, b, n);
    }
}

/* ---------------------------------------------------------------- the run */

void servo_orig_keep_begin(void)
{
    keep.followed = false;
    keep.pick = 0u;
    memset(&keep.last, 0, sizeof(keep.last));
    _Static_assert(SERVO_ID_SIZE == SERVO_ORIG_ID, "an id fits");
    (void)snprintf(keep.id, sizeof(keep.id), "%s", label_id());
}

/** @brief The record of the run's servo: the one the run writes, or the
 *         servo's own.  @return it; NULL for none */
static const servo_orig_t *of_the_run(void)
{
    const servo_orig_t *o = servo_orig_by_no(&keep.list, keep.list.run);
    return o != NULL ? o : servo_orig_of(&keep.list, &keep.last);
}

bool servo_orig_keep_first(uint8_t fam, servo_limrun_servo_t *sv)
{
    sv->base[0] = sv->base[1] = 0u;
    sv->wide[0] = sv->wide[1] = 0u;
    sv->record[0] = '\0';
    if (!read_of(fam, keep.id, &keep.last)) {
        return false;
    }
    if (!keep.list.begun) {
        servo_orig_begin(&keep.list, &keep.last);
    }
    servo_orig_wide(&keep.list, &keep.last, sv->wide);
    const servo_orig_t *o = of_the_run();
    if (o == NULL) {
        return true;
    }
    name_of(o, sv->record, sizeof(sv->record));
    for (unsigned g = 0u; g < 2u; ++g) {
        sv->base[g]      = o->value[g];
        sv->base_side[g] = o->side[g];
    }
    return true;
}

void servo_orig_keep_landed(uint8_t fam)
{
    if (read_of(fam, keep.id, &keep.last)) {
        servo_orig_landed(&keep.list, keep.last.now);
        to_memory();
    }
}

bool servo_orig_keep_write(uint8_t fam, const uint16_t v[2], bool pulses)
{
    uint16_t want[SERVO_ORIG_FIELDS];
    if (!read_of(fam, keep.id, &keep.last)) {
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
    const time_t now = time(NULL);
    servo_orig_write(&keep.list, &keep.last, want,
                     wall_valid((int64_t)now) ? (uint32_t)now : 0u);
    to_memory();
    return true;
}

bool servo_orig_keep_center(uint16_t dus)
{
    uint16_t want[SERVO_ORIG_FIELDS];
    if (!read_of(SERVO_LIMRUN_FAM_KST, keep.id, &keep.last)) {
        return false;
    }
    memcpy(want, keep.last.now, sizeof(want));
    if (!kst_field_raw_from_display(KST_F_NEUTRAL, (int32_t)dus,
                                    &want[SERVO_ORIG_F_NEUTRAL])) {
        return false;
    }
    const time_t now = time(NULL);
    servo_orig_write(&keep.list, &keep.last, want,
                     wall_valid((int64_t)now) ? (uint32_t)now : 0u);
    to_memory();
    return true;
}

void servo_orig_keep_end_center(bool accepted, bool open)
{
    servo_orig_end_center(&keep.list, accepted, open);
    to_memory();
}

const char *servo_orig_keep_file(const char *name)
{
    servo_orig_file(&keep.list, name);
    to_memory();
    const servo_orig_t *o = of_the_run();
    return keep.list.run != 0u && !keep.list.opened && o != NULL ? o->file
                                                                 : name;
}

void servo_orig_keep_name(char *buf, size_t n)
{
    const servo_orig_t *o = of_the_run();
    buf[0] = '\0';
    if (o != NULL) {
        name_of(o, buf, n);
    }
}

bool servo_orig_keep_held(servo_orig_t *out)
{
    const servo_orig_t *o = of_the_run();
    if (o == NULL) {
        return false;
    }
    *out = *o;
    return true;
}

bool servo_run_put_back(const char *id, const uint16_t value[2])
{
    return servo_orig_closed(&keep.list, id, value);
}

uint16_t servo_run_center_back(const char *id)
{
    int32_t dus = 0;
    const uint16_t raw = servo_orig_closed_center(&keep.list, id);
    return raw != 0u && kst_field_display(KST_F_NEUTRAL, raw, &dus)
               ? (uint16_t)dus : 0u;
}

void servo_orig_keep_end(bool passed, bool open, const int8_t side[2])
{
    servo_orig_end(&keep.list, passed, open, side);
    to_memory();
}

/* ---------------------------------------------------- a person's sessions */

/** @brief KST's RESTORE writes the record picked, else servo_orig_of()'s.
 *         Without one it has nothing to write: the picture of a servo before
 *         would go into this one. */
static void to_programmer(void)
{
    const servo_orig_t *o = servo_orig_by_no(&keep.list, keep.pick);
    if (o == NULL) {
        o = servo_orig_of(&keep.list, &keep.last);
    }
    kst_prog_run_original(kst_panel_model(),
                          o != NULL && o->who.family == SERVO_LIMRUN_FAM_KST
                              ? o->value : NULL);
}

/** @brief Whether the servo read holds the values of a record.
 *  @param o the record
 *  @return true when the servo read holds the values of a record */
static bool holds(const servo_orig_t *o)
{
    const servo_orig_read_t *r = &keep.last;
    if (o->who.family == SERVO_LIMRUN_FAM_KST) {
        /* A NEUTRAL that no run wrote is not put back. */
        return memcmp(r->now, o->value,
                      SERVO_ORIG_F_NEUTRAL * sizeof(r->now[0])) == 0
               && (o->value[SERVO_ORIG_F_NEUTRAL] == 0u
                   || o->value[SERVO_ORIG_F_NEUTRAL]
                          == r->now[SERVO_ORIG_F_NEUTRAL]);
    }
    for (uint8_t g = 0u; g < 2u; ++g) {
        servo_orig_t is = { .who = r->who };
        is.value[g] = r->now[g];
        const unsigned a = shown(&is, g), b = shown(o, g);
        if ((a > b ? a - b : b - a) > 1u) { /* it can read one beside */
            return false;
        }
    }
    return true;
}

/** @brief Two reads of one servo with the same values.
 *  @param a the one  @param b the other
 *  @return true when the servo and the values agree */
static bool same_read(const servo_orig_read_t *a, const servo_orig_read_t *b)
{
    return a->who.family == b->who.family && a->who.mid == b->who.mid
           && a->who.cw == b->who.cw
           && strcmp(a->who.unit, b->who.unit) == 0
           && strcmp(a->who.id, b->who.id) == 0
           && strcmp(a->who.model, b->who.model) == 0
           && memcmp(a->now, b->now, sizeof(a->now)) == 0;
}

void servo_orig_keep_follow(void)
{
    servo_orig_read_t r;
    if (servo_limrun_running(&s.lim) || servo_rauto_running(&s.ra.run)) {
        return;
    }
    const bool kst = kst_panel_holds_port();
    if (!kst && !hitec_panel_holds_port()) {
        keep.followed = false;
        keep.pick = 0u;
        return;
    }
    if (!read_of(kst ? SERVO_LIMRUN_FAM_KST : SERVO_LIMRUN_FAM_HITEC_D,
                 label_id(), &r)
        || (keep.followed && same_read(&r, &keep.last))) {
        return;
    }
    keep.followed = true;
    keep.last = r;
    const servo_orig_t *o = servo_orig_by_no(&keep.list, keep.pick);
    if (o != NULL && holds(o)) {
        servo_orig_restored(&keep.list, keep.pick);
        keep.pick = 0u;
        to_memory();
    }
    if (kst) {
        to_programmer();
    }
}

/* --------------------------------------------------- the list to pick from */

/** @brief The records of the servo on a page, as the list has them.
 *  @param kst the KST page, else the HITEC one  @param at receives their
 *  places  @return how many; 0 without a servo read */
static unsigned order(bool kst, uint8_t at[SERVO_ORIG_MAX])
{
    if (!keep.followed
        || (keep.last.who.family == SERVO_LIMRUN_FAM_KST) != kst) {
        return 0u;
    }
    return servo_orig_order(&keep.list, &keep.last, at);
}

unsigned servo_orig_keep_count(bool kst)
{
    uint8_t at[SERVO_ORIG_MAX];
    return order(kst, at);
}

/** @brief An entry's second line: the label, the date and the record it is
 *         after.  @param i its place  @param b where it goes  @param n its size
 */
static void line_two(unsigned i, char *b, size_t n)
{
    const servo_orig_t *o = &keep.list.rec[i];
    const int after = servo_orig_after(&keep.list, i);
    char day[32] = "", who[SERVO_ORIG_ID + 2u] = "";
    char tail[SPROG_LIST_LABEL] = "";
    if (o->when != 0u) {
        (void)wall_utc_text(day, sizeof(day), wall_local_s((int64_t)o->when));
        day[10] = '\0';
    }
    if (after >= 0) {
        char name[SERVO_ORIG_NAME];
        name_of(&keep.list.rec[after], name, sizeof(name));
        (void)snprintf(tail, sizeof(tail), TR(SOR_AFTER), name);
    }
    /* The label gives way: its start and its end stay. */
    const unsigned used = (unsigned)(strlen(day) + strlen(tail)) + 2u;
    const unsigned room = used + 8u < SPROG_LIST_CELLS
                              ? SPROG_LIST_CELLS - used : 8u;
    if (o->who.id[0] != '\0') {
        ui_name_cut(o->who.id, room, who, sizeof(who));
    }
    (void)snprintf(b, n, "%s%s%s%s%s", who,
                   who[0] != '\0' && day[0] != '\0' ? " " : "", day,
                   (who[0] != '\0' || day[0] != '\0') && tail[0] != '\0'
                       ? " " : "", tail);
}

void servo_orig_keep_list(sprog_t *f, int16_t what, bool kst, bool more)
{
    uint8_t at[SERVO_ORIG_MAX];
    const unsigned n = order(kst, at);
    const unsigned page = n > SPROG_LIST_ROWS ? SPROG_LIST_ROWS - 1u
                                              : SPROG_LIST_ROWS;
    keep.pick = 0u;
    /* Behind the last one the list starts again. */
    keep.page = more && keep.page + page < n ? (uint8_t)(keep.page + page)
                                             : 0u;
    sprog_list_open(f, what, TR(SOR_TITLE), false);
    sprog_list_drops(f, TR(SOR_DROP), TX_HOLD_HINT_DISMISS);
    for (unsigned k = keep.page; k < n && k < keep.page + page; ++k) {
        const servo_orig_t *o = &keep.list.rec[at[k]];
        char v[SERVO_ORIG_NAME], one[SPROG_LIST_LABEL], two[SPROG_LIST_LABEL];
        values_of(o, v, sizeof(v));
        const bool fits = servo_orig_fits(o, &keep.last);
        (void)snprintf(one, sizeof(one), "%s %s%s%s", v,
                       o->file[0] != '\0' ? o->file : TR(SOR_NO_FILE),
                       fits ? "  " : "", fits ? TR(SOR_FITS) : "");
        line_two(at[k], two, sizeof(two));
        (void)sprog_list_add(f, one, two, (int32_t)o->no);
    }
    if (n > page) {
        (void)sprog_list_add(f, TR(SOR_MORE), NULL, SERVO_ORIG_LIST_MORE);
    }
}

bool servo_orig_keep_pick(uint32_t no)
{
    const servo_orig_t *o =
        no != 0u ? servo_orig_by_no(&keep.list, no)
                 : servo_orig_of(&keep.list, &keep.last);
    keep.pick = keep.followed && o != NULL ? o->no : 0u;
    if (keep.last.who.family == SERVO_LIMRUN_FAM_KST) {
        to_programmer();
    }
    return keep.pick != 0u;
}

void servo_orig_keep_restoring(void)
{
    servo_orig_restoring(&keep.list, keep.pick, keep.last.now);
    to_memory();
}

void servo_orig_keep_unpick(void)
{
    (void)servo_orig_keep_pick(UINT32_MAX);
}

void servo_orig_keep_drop(uint32_t no)
{
    servo_orig_drop(&keep.list, no);
    to_memory();
    servo_orig_keep_unpick();
}

bool servo_orig_keep_said(unsigned line, char *buf, size_t n)
{
    const servo_orig_t *o = servo_orig_by_no(&keep.list, keep.pick);
    if (o == NULL || line > 1u
        || (line == 1u && servo_orig_sure(o, &keep.last))) {
        return false;
    }
    if (line == 0u) {
        char name[SERVO_ORIG_NAME];
        name_of(o, name, sizeof(name));
        if (o->who.id[0] != '\0') {
            (void)snprintf(buf, n, TR(SOR_FROM_LABEL), name, o->who.id);
        } else {
            (void)snprintf(buf, n, TR(SOR_FROM), name);
        }
    } else {
        (void)snprintf(buf, n, "%s", TR(SOR_NOT_SURE));
    }
    return true;
}

bool servo_orig_keep_ends(uint16_t reg[2])
{
    const servo_orig_t *o = servo_orig_by_no(&keep.list, keep.pick);
    for (uint8_t g = 0u; o != NULL && g < 2u; ++g) {
        reg[g] = (uint16_t)shown(o, g);
    }
    return o != NULL;
}
