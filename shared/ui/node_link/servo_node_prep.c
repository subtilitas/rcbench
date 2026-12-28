/**
 * @file
 * @brief A servo node port set up for one run and given back; see
 *        servo_node_prep.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_node_prep.h"
#include "servo_node_prep_test.h"

#include <string.h>

#include "base_bytes.h"
#include "link_crc.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "outputs_screen.h"
#include "port_ref.h"

/** @brief The note's first byte, and its layout's number. */
#define NOTE_MAGIC 0x5Eu
#define NOTE_FORM  1u    /**< see NOTE_MAGIC */
/** @brief The second byte, and the last, of a note that is of no more use and
 *         that the flash did not erase. */
#define NOTE_DONE  0xDDu
/** @brief The pulse range of a slot made for TEST, us, and its rate, Hz. */
#define SLOT_MIN_US 1000u
#define SLOT_MAX_US 2000u /**< see SLOT_MIN_US */
#define SLOT_HZ       50u /**< see SLOT_MIN_US */
/** @brief The first register a port's own range starts at, and how many:
 *         SLEW, MIN_US, MAX_US. */
#define RANGE_REGS 3u

_Static_assert(LINK_PG_MIN_US == LINK_PG_SLEW + 1
               && LINK_PG_MAX_US == LINK_PG_SLEW + 2,
               "SLEW, MIN_US and MAX_US are one window");
_Static_assert(LINK_OS_STRIDE == RIO_BIND_BLK_REGS
               && LINK_CC_STRIDE == RIO_BIND_BLK_REGS,
               "a slot and a channel are one block each");

/* --------------------------------------------------------------- the note */

/**
 * @brief The bytes of a note of @p n blocks, its check sum with it.
 * @param n The blocks.
 * @return The bytes.
 */
static size_t note_size(unsigned n)
{
    return 4u + 4u + RNODE_ADDR_MAX + 2u
           + (size_t)n * (3u + 4u * RIO_BIND_BLK_REGS) + 2u;
}

size_t snp_note_put(const snp_note_t *note, uint8_t buf[SNP_NOTE_MAX])
{
    _Static_assert(4u + 4u + RNODE_ADDR_MAX
                       + RIO_BIND_BLKS * (3u + 4u * RIO_BIND_BLK_REGS) + 2u
                       + 2u <= SNP_NOTE_MAX, "a full note fits");
    memset(buf, 0, SNP_NOTE_MAX);
    uint8_t *b = buf;
    *b++ = NOTE_MAGIC;
    *b++ = NOTE_FORM;
    *b++ = note->k;
    *b++ = note->src;
    b = base_put_le16(b, note->mv_was);
    b = base_put_le16(b, note->mv);
    memcpy(b, note->addr, RNODE_ADDR_MAX);
    b += RNODE_ADDR_MAX;
    *b++ = note->n;
    *b++ = note->loose;
    for (unsigned i = 0u; i < note->n; ++i) {
        *b++ = note->blk[i].page;
        *b++ = note->blk[i].off;
        *b++ = note->blk[i].n;
        for (unsigned r = 0u; r < RIO_BIND_BLK_REGS; ++r) {
            b = base_put_le16(b, note->blk[i].v[r]);
            b = base_put_le16(b, note->was[i][r]);
        }
    }
    b = base_put_le16(b, link_crc(LINK_CRC_INIT, buf, (size_t)(b - buf)));
    return (size_t)(b - buf);
}

bool snp_note_get(const uint8_t *buf, size_t n, snp_note_t *out)
{
    const size_t head = 4u + 4u + RNODE_ADDR_MAX + 2u;
    if (buf == NULL || out == NULL || n < head + 2u || buf[0] != NOTE_MAGIC
        || buf[1] != NOTE_FORM || buf[head - 2u] > RIO_BIND_BLKS
        || n != note_size(buf[head - 2u])
        || base_le16(&buf[n - 2u]) != link_crc(LINK_CRC_INIT, buf, n - 2u)) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    out->k = buf[2];
    out->src = buf[3];
    out->mv_was = base_le16(&buf[4]);
    out->mv = base_le16(&buf[6]);
    memcpy(out->addr, &buf[8], RNODE_ADDR_MAX);
    out->n = buf[head - 2u];
    out->loose = buf[head - 1u];
    const uint8_t *b = &buf[head];
    for (unsigned i = 0u; i < out->n; ++i) {
        out->blk[i].page = *b++;
        out->blk[i].off = *b++;
        out->blk[i].n = *b++;
        if (out->blk[i].n == 0u || out->blk[i].n > RIO_BIND_BLK_REGS) {
            return false;
        }
        for (unsigned r = 0u; r < RIO_BIND_BLK_REGS; ++r) {
            out->blk[i].v[r] = base_le16(b);
            out->was[i][r] = base_le16(b + 2);
            b += 4;
        }
    }
    return out->addr[RNODE_ADDR_MAX - 1u] == '\0' && out->k >= 1u
           && out->k <= PORT_REF_NODE_PORTS;
}

/* --------------------------------------------------------------- the plan */

/**
 * @brief The registers a block names, in the snapshot; NULL for none.
 * @param s The pages.
 * @param b The block.
 * @return Its first register; NULL for none.
 */
static const uint16_t *regs_of(const rio_snap_t *s, const rio_bind_blk_t *b)
{
    switch (b->page) {
    case LINK_PAGE_OUTPUTS:     return &s->out[b->off];
    case LINK_PAGE_OUTPUTS_HI:  return &s->out[LINK_OS_COUNT + b->off];
    case LINK_PAGE_CHAN_CFG:    return &s->cfg[b->off];
    case LINK_PAGE_CHAN_CFG_HI: return &s->cfg[LINK_CC_COUNT + b->off];
    case LINK_PAGE_PROG:        return &s->prog[b->off];
    default:                    return NULL;
    }
}

/**
 * @brief A block more: @p v into @p n registers from @p at of a page pair's or
 *        page's registers.
 * @param o The note.
 * @param s The pages as they stand.
 * @param lo The page, or the lower of a pair.
 * @param hi The upper; @p lo for a page alone.
 * @param at The first register.
 * @param n How many.
 * @param v The values.
 * @param loose The block is not compared, and not written on the way there.
 */
static void add(snp_note_t *o, const rio_snap_t *s, uint8_t lo, uint8_t hi,
                unsigned at, unsigned n, const uint16_t *v, bool loose)
{
    const unsigned half = (lo == (uint8_t)LINK_PAGE_CHAN_CFG)
                              ? (unsigned)LINK_CC_COUNT
                              : (unsigned)LINK_OS_COUNT;
    rio_bind_blk_t *b = &o->blk[o->n];
    const bool up = lo != hi && at >= half;
    b->page = up ? hi : lo;
    b->off = (uint8_t)(up ? at - half : at);
    b->n = (uint8_t)n;
    const uint16_t *was = regs_of(s, b);
    for (unsigned r = 0u; r < n; ++r) {
        b->v[r] = v[r];
        o->was[o->n][r] = was[r];
    }
    o->loose |= (uint8_t)(loose ? 1u << o->n : 0u);
    ++o->n;
}

/**
 * @brief A register of PROG more.
 * @param o The note.
 * @param s The pages as they stand.
 * @param reg The register.
 * @param v Its value.
 */
static void add_prog(snp_note_t *o, const rio_snap_t *s, unsigned reg,
                     uint16_t v)
{
    add(o, s, (uint8_t)LINK_PAGE_PROG, (uint8_t)LINK_PAGE_PROG, reg, 1u, &v,
        false);
}

/**
 * @brief The slot that has a pin; LINK_OUT_SLOTS_ALL for none.
 * @param s The pages.
 * @param gpio The pin.
 * @return The slot; LINK_OUT_SLOTS_ALL for none.
 */
static unsigned slot_of(const rio_snap_t *s, uint8_t gpio)
{
    unsigned i = 0u;
    while (i < LINK_OUT_SLOTS_ALL
           && (s->out[i * LINK_OS_STRIDE + LINK_OS_DRIVER]
                   == (uint16_t)LINK_DRIVER_NONE
               || s->out[i * LINK_OS_STRIDE + LINK_OS_PIN] != gpio)) {
        ++i;
    }
    return i;
}

/**
 * @brief Whether a slot is one servo's; else what it is.
 * @param s The pages.
 * @param i The slot.
 * @return SNP_OK, SNP_THROTTLE or SNP_OTHER_DRV.
 */
static snp_why_t slot_why(const rio_snap_t *s, unsigned i)
{
    const uint16_t *r = &s->out[(size_t)i * LINK_OS_STRIDE];
    const unsigned ch = LINK_OS_FIRST(r[LINK_OS_RANGE]);
    const uint16_t drv = r[LINK_OS_DRIVER];
    if (drv == (uint16_t)LINK_DRIVER_DSHOT
        || drv == (uint16_t)LINK_DRIVER_DSHOT_BIDIR
        || (drv == (uint16_t)LINK_DRIVER_PWM && ch < LINK_OUT_CHANNELS_ALL
            && s->cfg[ch * LINK_CC_STRIDE + LINK_CC_ROLE]
                   != (uint16_t)LINK_CC_ROLE_SURFACE)) {
        return SNP_THROTTLE;
    }
    return (drv == (uint16_t)LINK_DRIVER_PWM && ch < LINK_OUT_CHANNELS_ALL
            && LINK_OS_CHANNELS(r[LINK_OS_RANGE]) == 1u)
               ? SNP_OK : SNP_OTHER_DRV;
}

/** @brief A programming port for the pin: one without a pin, a servo's
 *         before one without a function; else one whose pin another servo
 *         output has.  @param s The pages.  @return RIO_NO_PPORT for none. */
static uint8_t free_port(const rio_snap_t *s)
{
    static const struct {
        uint16_t fn;    /**< the function */
        bool     none;  /**< without a pin */
    } k_look[] = {
        { LINK_PG_FN_SERVO_PWM, true }, { LINK_PG_FN_NONE, true },
        { LINK_PG_FN_SERVO_PWM, false },
    };
    for (size_t l = 0u; l < sizeof(k_look) / sizeof(k_look[0]); ++l) {
        for (unsigned p = 0u; p < LINK_PG_PORTS_MAX
                              && p < s->prog[LINK_PG_COUNT]; ++p) {
            const uint16_t pin = s->prog[LINK_PG_REG(p, LINK_PG_PIN)];
            if (s->prog[LINK_PG_FUNC(p)] == k_look[l].fn
                && (pin == (uint16_t)LINK_PG_PIN_NONE) == k_look[l].none
                && (s->prog[LINK_PG_FLAGS] & LINK_PG_F_REFUSED(p)) == 0u) {
                return (uint8_t)p;
            }
        }
    }
    return RIO_NO_PPORT;
}

/**
 * @brief The registers that put the pin on a programming port.
 * @param s The pages.
 * @param gpio The pin.
 * @param o Receives the blocks.
 * @return SNP_OK, or why not.
 */
static snp_why_t plan_port(const rio_snap_t *s, uint8_t gpio, snp_note_t *o)
{
    const unsigned slot = slot_of(s, gpio);
    if (slot < LINK_OUT_SLOTS_ALL) {
        const snp_why_t w = slot_why(s, slot);
        static const uint16_t k_none[LINK_OS_STRIDE];
        if (w != SNP_OK) {
            return w;
        }
        add(o, s, (uint8_t)LINK_PAGE_OUTPUTS, (uint8_t)LINK_PAGE_OUTPUTS_HI,
            slot * LINK_OS_STRIDE, LINK_OS_STRIDE, k_none, false);
    }
    uint8_t p = rio_snap_pport(s, gpio);
    const bool has = p != RIO_NO_PPORT;
    p = has ? p : free_port(s);
    if (p == RIO_NO_PPORT) {
        return SNP_FULL;
    }
    const uint16_t fn = s->prog[LINK_PG_FUNC(p)];
    if (LINK_PG_FN_IS_DSHOT(fn)) {
        return SNP_THROTTLE;
    }
    if (fn != (uint16_t)LINK_PG_FN_SERVO_PWM) {
        add_prog(o, s, LINK_PG_FUNC(p), (uint16_t)LINK_PG_FN_SERVO_PWM);
    }
    if (!has) {
        add_prog(o, s, LINK_PG_REG(p, LINK_PG_PIN), gpio);
    }
    const unsigned range = LINK_PG_REG(p, LINK_PG_SLEW);
    add(o, s, (uint8_t)LINK_PAGE_PROG, (uint8_t)LINK_PAGE_PROG, range,
        RANGE_REGS, &s->prog[range], true);
    return SNP_OK;
}

/**
 * @brief The registers that put the pin on an OUTPUTS slot of its own.
 * @param s The pages.
 * @param gpio The pin.
 * @param o Receives the blocks.
 * @return SNP_OK, or why not.
 */
static snp_why_t plan_slot(const rio_snap_t *s, uint8_t gpio, snp_note_t *o)
{
    const unsigned has = slot_of(s, gpio);
    if (has < LINK_OUT_SLOTS_ALL) {
        return slot_why(s, has);
    }
    const uint8_t p = rio_snap_pport(s, gpio);
    if (p != RIO_NO_PPORT) {
        if (LINK_PG_FN_IS_DSHOT(s->prog[LINK_PG_FUNC(p)])) {
            return SNP_THROTTLE;
        }
        add_prog(o, s, LINK_PG_REG(p, LINK_PG_PIN),
                 (uint16_t)LINK_PG_PIN_NONE);
    }
    unsigned slot = LINK_OUT_SLOTS_ALL;
    uint32_t used = 0u;             /* channels some slot renders */
    for (unsigned i = LINK_OUT_SLOTS_ALL; i-- > 0u;) {
        const uint16_t *r = &s->out[(size_t)i * LINK_OS_STRIDE];
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE) {
            slot = i;
            continue;
        }
        const unsigned from = LINK_OS_FIRST(r[LINK_OS_RANGE]);
        for (unsigned c = 0u; c < LINK_OS_CHANNELS(r[LINK_OS_RANGE]); ++c) {
            used |= from + c < 32u ? 1u << (from + c) : 0u;
        }
    }
    unsigned ch = 0u;
    while (ch < LINK_OUT_CHANNELS_ALL
           && ((used & (1u << ch)) != 0u
               || s->cfg[ch * LINK_CC_STRIDE + LINK_CC_ROLE]
                      != (uint16_t)LINK_CC_ROLE_SURFACE)) {
        ++ch;
    }
    if (slot == LINK_OUT_SLOTS_ALL || ch == LINK_OUT_CHANNELS_ALL) {
        return SNP_FULL;
    }
    const uint16_t cfg[LINK_CC_STRIDE] = { LINK_CC_ROLE_SURFACE, 0u,
                                           SLOT_MIN_US, SLOT_MAX_US };
    if (memcmp(cfg, &s->cfg[(size_t)ch * LINK_CC_STRIDE], sizeof(cfg)) != 0) {
        add(o, s, (uint8_t)LINK_PAGE_CHAN_CFG, (uint8_t)LINK_PAGE_CHAN_CFG_HI,
            ch * LINK_CC_STRIDE, LINK_CC_STRIDE, cfg, false);
    }
    const uint16_t out[LINK_OS_STRIDE] = {
        LINK_DRIVER_PWM, gpio, LINK_OS_RANGE_OF(ch, 1u), SLOT_HZ };
    add(o, s, (uint8_t)LINK_PAGE_OUTPUTS, (uint8_t)LINK_PAGE_OUTPUTS_HI,
        slot * LINK_OS_STRIDE, LINK_OS_STRIDE, out, false);
    return SNP_OK;
}

/**
 * @brief Whether the pages a plan needs are read and current.
 * @param in What it sees.
 * @return true when the pages a plan needs are read and current.
 */
static bool pages_ok(const snp_in_t *in)
{
    const rio_snap_t *s = in->snap;
    return s != NULL && (in->v->f.flags & RCNODE_SF_IOMCU) != 0u && s->complete && s->have_id && s->have_out && s->have_cfg
           && s->have_prog && rio_snap_fresh(s, in->now_ms)
           && in->v->fresh && in->v->win_fresh && in->v->pw_fresh;
}

/**
 * @brief The port's source as the stream has it; SNP_SRC_NONE from an IOmcu
 *        without PASS, and while the node has lost its IOmcu.
 * @param v The node.
 * @param k The port.
 * @return RCNODE_SSRC_*, or SNP_SRC_NONE.
 */
static uint8_t source_of(const srv_view_t *v, unsigned k)
{
    return (v->w.win.flags & RCNODE_SWF_PASS) != 0u
               ? rcnode_srv_src(v->w.win.src, k - 1u) : SNP_SRC_NONE;
}

snp_why_t snp_plan(const snp_in_t *in, unsigned k, snp_for_t what,
                   uint16_t mv, snp_note_t *out)
{
    snp_note_t o;
    memset(&o, 0, sizeof(o));
    if (out != NULL) {
        *out = o;
    }
    if (in == NULL || in->v == NULL || in->addr == NULL || !pages_ok(in)
        || k < 1u || k > PORT_REF_NODE_PORTS) {
        return SNP_NOT_READ;
    }
    const rio_snap_t *s = in->snap;
    if (s->id[LINK_ID_HARDWARE] != (uint16_t)OUTBIND_BOARD_RSN9) {
        return SNP_BOARD;
    }
    if ((in->v->pw.bec & (1u << (k - 1u))) != 0u) {
        return SNP_FED;
    }
    const uint8_t gpio = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, k);
    const snp_why_t w = (what == SNP_FOR_SLOT) ? plan_slot(s, gpio, &o)
                                               : plan_port(s, gpio, &o);
    if (w != SNP_OK) {
        return w;
    }
    strncpy(o.addr, in->addr, sizeof(o.addr) - 1u);
    o.k = (uint8_t)k;
    o.src = source_of(in->v, k);
    o.mv_was = in->v->pw.set_mv;
    o.mv = what == SNP_FOR_SLOT ? 0u : mv;          /* TEST walks its own steps */
    if (out != NULL) {
        *out = o;
    }
    return SNP_OK;
}

/* -------------------------------------------------------------- the steps */

/**
 * @brief To a step.
 * @param p The state.
 * @param st The step.
 * @param now_ms The clock, ms.
 */
static void go(snp_t *p, snp_st_t st, uint32_t now_ms)
{
    p->st = (uint8_t)st;
    p->st_ms = p->other_ms = now_ms;
    p->asked = false;
}

/**
 * @brief Whether the step has stood @p ms.
 * @param p The state.
 * @param in What it sees.
 * @param ms How long.
 * @return true when the step has stood @p ms.
 */
static bool past(const snp_t *p, const snp_in_t *in, uint32_t ms)
{
    return in->now_ms - p->st_ms >= ms;
}

/**
 * @brief Whether the node's frame is current and reads SAFE and off.
 * @param v The node.
 * @return true when the node's frame is current and reads SAFE and off.
 */
static bool reads_off(const srv_view_t *v)
{
    return v->fresh && v->f.arm == RCNODE_SRV_SAFE
           && (v->f.flags & (RCNODE_SF_RAIL | RCNODE_SF_RAIL_BUSY)) == 0u
           && v->f.port_on == 0u;
}

/**
 * @brief SAFE and every OFF, each once.
 * @param p The state.
 * @param in What it sees.
 */
static void all_off(snp_t *p, const snp_in_t *in)
{
    const uint16_t on = in->v->fresh ? in->v->f.port_on : 0u;
    const uint16_t mine = (uint16_t)(p->note.k != 0u
                                         ? 1u << (p->note.k - 1u) : 0u);
    p->io.ask(p->io.ctx, SRVN_REQ_SAFE, 0u, 0u, 0u);
    p->io.ask(p->io.ctx, SRVN_REQ_PORT, 0u, (uint16_t)(on | mine), 0u);
    p->io.ask(p->io.ctx, SRVN_REQ_RAIL, 0u, 0u, 0u);
}

/**
 * @brief Whether a snapshot began after the last write, or the last proof of
 *        OFF.
 * @param p The state.
 * @param in What it sees.
 * @return true when a snapshot began after the last write, or the last proof
 *         of OFF.
 */
static bool read_after(const snp_t *p, const snp_in_t *in)
{
    return pages_ok(in) && !p->posted
           && (int32_t)(in->snap->from_ms - p->after_ms) >= 0;
}

/**
 * @brief Whether a block stands as @p v.
 * @param s The pages.
 * @param b The block.
 * @param v The values.
 * @return true when a block stands as @p v.
 */
static bool stands(const rio_snap_t *s, const rio_bind_blk_t *b,
                   const uint16_t *v)
{
    const uint16_t *r = regs_of(s, b);
    return r != NULL && memcmp(r, v, b->n * sizeof(*v)) == 0;
}

/** @brief The blocks posted as one write.  @param p The state.
 *  @param in What it sees.  @param none Set for a job without a block.
 *  @param back As they stood, the
 *         last one first, those that differ; else as the run needs them.
 *  @return false when none is taken now; a job without a block is none. */
static bool post(snp_t *p, const snp_in_t *in, bool back, bool *none)
{
    rio_bind_job_t j;
    memset(&j, 0, sizeof(j));
    outbind_init(&j.bind);
    outbind_set_board(&j.bind, (uint16_t)OUTBIND_BOARD_RSN9);
    j.kind = (uint8_t)RIO_BIND_REGS;
    const snp_note_t *o = &p->note;
    for (unsigned i = 0u; i < o->n; ++i) {
        const unsigned at = back ? o->n - 1u - i : i;
        if (back ? stands(in->snap, &o->blk[at], o->was[at])
                 : (o->loose & (1u << at)) != 0u) {
            continue;
        }
        j.blk[j.blks] = o->blk[at];
        if (back) {
            memcpy(j.blk[j.blks].v, o->was[at], sizeof(o->was[at]));
        }
        ++j.blks;
    }
    *none = j.blks == 0u;
    p->posted = !*none && p->io.write(p->io.ctx, &j);
    return p->posted;
}

/** @brief The flash emptied; where it does not erase, its note marked, so that
 *         it is not given back a second time after a restart.
 *  @param p The state.  @param now_ms The clock, ms. */
static void clean(snp_t *p, uint32_t now_ms)
{
    static const uint8_t k_done[2] = { NOTE_MAGIC, NOTE_DONE };
    p->clean_ms = now_ms;
    p->stale = !p->io.keep(p->io.ctx, NULL, 0u);
    if (p->stale && !p->marked) {
        p->marked = p->io.keep(p->io.ctx, k_done, sizeof(k_done));
    }
}

/**
 * @brief The note is of no more use: out of the flash.
 * @param p The state.
 * @param now_ms The clock, ms.
 */
static void forget(snp_t *p, uint32_t now_ms)
{
    clean(p, now_ms);
    memset(&p->note, 0, sizeof(p->note));
    p->kept = false;
    p->owed = false;
    p->bad = false;
    p->pause = false;
    p->drop = false;
    p->tries = 0u;
}

/**
 * @brief The way back is over.
 * @param p The state.
 * @param in What it sees.
 * @param say What a person is told.
 */
static void back_done(snp_t *p, const snp_in_t *in, snp_say_t say)
{
    if (say == SNP_SAY_NONE && p->say_off) {
        say = SNP_SAY_BACK;
    }
    if (say != SNP_SAY_NONE) {
        p->say = (uint8_t)say;
        p->say_k = p->note.k;
        p->say_was = p->note.mv_was;
    }
    forget(p, in->now_ms);
    go(p, SNP_IDLE, in->now_ms);
}

/**
 * @brief The way back stops here; the note waits for the next try.
 * @param p The state.
 * @param in What it sees.
 */
static void back_later(snp_t *p, const snp_in_t *in)
{
    p->owed = p->kept;
    if (!p->kept) {                 /* nothing was changed yet */
        memset(&p->note, 0, sizeof(p->note));
    }
    go(p, SNP_IDLE, in->now_ms);
}

/**
 * @brief A try of the way back was refused: after SNP_TRIES it is left, and
 *        said.
 * @param p The state.
 * @param in What it sees.
 */
static void back_refused(snp_t *p, const snp_in_t *in)
{
    p->tries = (uint8_t)(p->tries + 1u);
    if (p->tries >= SNP_TRIES) {
        back_done(p, in, SNP_SAY_STUCK);
    } else {
        back_later(p, in);
        p->pause = true;
    }
}

/**
 * @brief Whether the way back may go: the note's own node, linked, accepted,
 *        off, and nobody else at its tunnel.
 * @param p The state.
 * @param in What it sees.
 * @return true when the way back may go.
 */
static bool may_back(const snp_t *p, const snp_in_t *in)
{
    return in->addr != NULL && strcmp(in->addr, p->note.addr) == 0
           && in->v->win_fresh && !in->busy && !in->stopped
           && (in->v->f.flags & RCNODE_SF_ACCEPTED) != 0u
           && reads_off(in->v);
}

/* ---------------------------------------------------------- the way there */

/**
 * @brief The note into the flash.
 * @param p The state.
 * @return whether it is there.
 */
static bool keep(snp_t *p)
{
    uint8_t b[SNP_NOTE_MAX];
    const size_t n = snp_note_put(&p->note, b);
    p->kept = p->io.keep(p->io.ctx, b, n);
    p->stale = p->stale && !p->kept;
    p->marked = p->stale && p->marked;
    return p->kept;
}

/**
 * @brief The binding stands: the voltage, or for TEST the end.
 * @param p The state.
 * @param in What it sees.
 */
static void bound(snp_t *p, const snp_in_t *in)
{
    go(p, p->what == (uint8_t)SNP_FOR_SLOT ? SNP_READY : SNP_VOLT,
       in->now_ms);
}

/**
 * @brief OFF, SOURCE, WRITE and READ.
 * @param p The state.
 * @param in What it sees.
 */
static void step_bind(snp_t *p, const snp_in_t *in)
{
    const srv_view_t *v = in->v;
    const snp_note_t *o = &p->note;
    switch ((snp_st_t)p->st) {
    case SNP_OFF:
        if (reads_off(v)) {
            if (!keep(p)) {
                snp_end(p, in, SNP_NO_NOTE);
                return;
            }
            go(p, SNP_SOURCE, in->now_ms);
        } else if (past(p, in, SNP_VIEW_MS)) {
            snp_end(p, in, SNP_NOT_OFF);
        }
        return;
    case SNP_SOURCE: {
        const uint8_t src = source_of(v, o->k);
        if (o->src == SNP_SRC_NONE || src == RCNODE_SSRC_BENCH) {
            go(p, SNP_WRITE, in->now_ms);
        } else if (!p->asked && src != SNP_SRC_NONE) {
            p->asked = true;
            p->io.ask(p->io.ctx, SRVN_REQ_SOURCE, RCNODE_SSRC_BENCH,
                      (uint16_t)(1u << (o->k - 1u)), 0u);
        } else if (past(p, in, SNP_VIEW_MS)) {
            snp_end(p, in, SNP_NO_SOURCE);
        }
        return;
    }
    case SNP_WRITE: {
        bool none = false;
        if (p->asked) {
            return;                     /* its end comes by snp_written() */
        }
        if (post(p, in, false, &none)) {
            p->asked = true;
        } else if (none) {
            bound(p, in);
        } else if (past(p, in, SNP_VIEW_MS)) {
            snp_end(p, in, SNP_REFUSED);
        }
        return;
    }
    default: {
        bool ok = read_after(p, in);
        for (unsigned i = 0u; ok && i < o->n; ++i) {
            ok = (o->loose & (1u << i)) != 0u
                 || stands(in->snap, &o->blk[i], o->blk[i].v);
        }
        if (ok) {
            bound(p, in);
        } else if (past(p, in, SNP_READ_MS)) {
            snp_end(p, in, SNP_REFUSED);
        }
        return;
    }
    }
}

/**
 * @brief VOLT, RAIL and PORT.
 * @param p The state.
 * @param in What it sees.
 */
static void step_power(snp_t *p, const snp_in_t *in)
{
    const srv_view_t *v = in->v;
    const uint16_t bit = (uint16_t)(1u << (p->note.k - 1u));
    const uint16_t mv = p->note.mv;
    snp_why_t late = SNP_NO_PORT;
    bool ok;
    if (p->st == (uint8_t)SNP_VOLT) {
        ok = v->pw_fresh && v->pw.set_mv == mv;
        late = SNP_NO_VOLT;
        if (!ok && !p->asked) {
            p->io.ask(p->io.ctx, SRVN_REQ_SETMV, 0u, mv, 0u);
            p->last_mv = mv;
        }
    } else if (p->st == (uint8_t)SNP_RAIL) {
        const uint16_t is = v->f.rail_mv;
        ok = (v->f.flags & RCNODE_SF_RAIL) != 0u
             && (is > mv ? is - mv : mv - is) <= (int)SNP_TOL_MV;
        late = SNP_NO_RAIL;
        if (!p->asked) {
            p->io.ask(p->io.ctx, SRVN_REQ_RAIL, 1u, 0u, 0u);
        }
    } else {
        ok = (v->f.fitted & bit) == 0u || (v->f.port_on & bit) != 0u;
        if (!ok && !p->asked) {
            p->io.ask(p->io.ctx, SRVN_REQ_PORT, 1u, bit, 0u);
        }
    }
    p->asked = true;
    if (ok) {
        go(p, (snp_st_t)(p->st + 1u), in->now_ms);
    } else if (past(p, in, SNP_VIEW_MS)) {
        snp_end(p, in, late);
    }
}

/* ----------------------------------------------------------- the way back */

/**
 * @brief END: off is read, never assumed.
 * @param p The state.
 * @param in What it sees.
 */
static void step_end(snp_t *p, const snp_in_t *in)
{
    if (!in->v->fresh) {
        back_later(p, in);          /* a node without its panel goes off */
        return;
    }
    /* An ON on its way when the OFFs were asked can still show, so off has
     * to stand, with every OFF taken.  A late one is srv_node.h's error. */
    if (!reads_off(in->v) || in->v->off_open) {
        p->st_ms = in->now_ms;
        return;
    }
    if (!past(p, in, SNP_SETTLE_MS)) {
        return;
    }
    p->proven = true;
    p->after_ms = in->now_ms;
    if (!p->kept) {
        memset(&p->note, 0, sizeof(p->note));
        go(p, SNP_IDLE, in->now_ms);
        return;
    }
    go(p, SNP_B_READ, in->now_ms);
}

/** @brief What holds a pin: 0 nothing, 1 on an OUTPUTS slot, from HOLD_PORT on
 *         a programming port. */
#define HOLD_PORT 0x100u

/** @brief What holds the note's pin now.  @param s The pages.
 *  @param gpio The pin.  @return see HOLD_PORT. */
static unsigned holder_now(const rio_snap_t *s, uint8_t gpio)
{
    const unsigned slot = slot_of(s, gpio);
    const uint8_t p = rio_snap_pport(s, gpio);
    return slot < LINK_OUT_SLOTS_ALL ? 1u + slot
           : p != RIO_NO_PPORT       ? HOLD_PORT + p : 0u;
}

/** @brief Whether the note knows a holder of its pin: before the run, or as
 *         the run needed it.  @param o The note.  @param gpio The pin.
 *  @param is The holder.  @return true then, and for none. */
static bool holder_known(const snp_note_t *o, uint8_t gpio, unsigned is)
{
    bool ok = is == 0u;
    for (unsigned i = 0u; i < o->n; ++i) {
        const rio_bind_blk_t *b = &o->blk[i];
        if (b->page == (uint8_t)LINK_PAGE_OUTPUTS
            || b->page == (uint8_t)LINK_PAGE_OUTPUTS_HI) {
            const unsigned at = b->off
                + (b->page == (uint8_t)LINK_PAGE_OUTPUTS_HI ? LINK_OS_COUNT
                                                            : 0u);
            ok = ok || (is == 1u + at / LINK_OS_STRIDE
                        && (b->v[LINK_OS_PIN] == gpio
                            || o->was[i][LINK_OS_PIN] == gpio));
        } else if (b->page == (uint8_t)LINK_PAGE_PROG && is >= HOLD_PORT) {
            const unsigned p = is - HOLD_PORT;
            ok = ok || b->off == LINK_PG_REG(p, LINK_PG_SLEW)
                 || (b->off == LINK_PG_REG(p, LINK_PG_PIN)
                     && (b->v[0] == gpio || o->was[i][0] == gpio));
        }
    }
    return ok || o->n == 0u;
}

/**
 * @brief B_READ: what stands against what was written.
 * @param p The state.
 * @param in What it sees.
 */
static void step_compare(snp_t *p, const snp_in_t *in)
{
    if (!read_after(p, in)) {
        if (past(p, in, SNP_READ_MS)) {
            back_later(p, in);
        }
        return;
    }
    const snp_note_t *o = &p->note;
    const uint8_t gpio = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, o->k);
    /* Every register can stand as it was and the pin be on another slot. */
    bool ours = holder_known(o, gpio, holder_now(in->snap, gpio));
    for (unsigned i = 0u; ours && i < o->n; ++i) {
        ours = (o->loose & (1u << i)) != 0u
               || stands(in->snap, &o->blk[i], o->blk[i].v)
               || stands(in->snap, &o->blk[i], o->was[i]);
    }
    if (!ours) {
        back_done(p, in, SNP_SAY_CHANGED);
        return;
    }
    go(p, SNP_B_WRITE, in->now_ms);
}

/**
 * @brief B_WRITE and B_CHECK.
 * @param p The state.
 * @param in What it sees.
 */
static void step_restore(snp_t *p, const snp_in_t *in)
{
    if (p->st == (uint8_t)SNP_B_WRITE) {
        bool none = false;
        if (p->asked) {
            return;                 /* its end comes by snp_written() */
        }
        if (in->snap != NULL && post(p, in, true, &none)) {
            p->asked = true;
        } else if (none) {
            go(p, SNP_B_SOURCE, in->now_ms);
        } else if (past(p, in, SNP_VIEW_MS)) {
            back_later(p, in);
        }
        return;
    }
    bool ok = read_after(p, in);
    for (unsigned i = 0u; ok && i < p->note.n; ++i) {
        ok = stands(in->snap, &p->note.blk[i], p->note.was[i]);
    }
    if (ok) {
        go(p, SNP_B_SOURCE, in->now_ms);
    } else if (past(p, in, SNP_READ_MS)) {
        back_later(p, in);
    }
}

/**
 * @brief B_SOURCE: put back where the run's BENCH stands. A port that was OFF
 *        goes OFF from anything: the node puts a free port on PASS-THROUGH by
 *        itself, and an OFF switches nothing on.
 * @param p The state.
 * @param in What it sees.
 */
static void step_source(snp_t *p, const snp_in_t *in)
{
    const snp_note_t *o = &p->note;
    const uint8_t src = source_of(in->v, o->k);
    const bool was_off = o->src == RCNODE_SSRC_OFF;
    if (src != o->src) {
        p->other_ms = in->now_ms;
    } else {
        p->asked = false;           /* it can change once more */
    }
    if (src == SNP_SRC_NONE && o->src != SNP_SRC_NONE) {
        if (past(p, in, SNP_VIEW_MS)) {     /* the IOmcu is lost */
            back_later(p, in);
        }
        return;
    }
    if (o->src == SNP_SRC_NONE || (src == o->src && !was_off)
        || (src != RCNODE_SSRC_BENCH && !was_off)
        || (src == o->src && in->now_ms - p->other_ms >= SNP_RULE_MS)) {
        go(p, SNP_B_VOLT, in->now_ms);
        return;
    }
    if (src == o->src) {
        return;                     /* OFF: it has to stand */
    }
    if (!p->asked) {
        p->asked = true;
        p->st_ms = in->now_ms;
        p->say_off = p->say_off || src == RCNODE_SSRC_PASS;
        p->io.ask(p->io.ctx, SRVN_REQ_SOURCE, o->src,
                  (uint16_t)(1u << (o->k - 1u)), 0u);
    } else if (past(p, in, SNP_VIEW_MS)) {
        back_refused(p, in);
    }
}

/**
 * @brief B_VOLT: the end of the run itself puts the set point back where its
 *        own last step stands. Later nobody knows whose value stands: a note
 *        that was owed lowers it or leaves it, never raises it.
 * @param p The state.
 * @param in What it sees.
 */
static void step_volt(snp_t *p, const snp_in_t *in)
{
    const snp_note_t *o = &p->note;
    const uint16_t is = in->v->pw.set_mv;
    if (!in->v->pw_fresh) {                 /* nothing to compare with */
        if (past(p, in, SNP_VIEW_MS)) {
            back_later(p, in);
        }
        return;
    }
    if (o->mv_was == 0u || o->mv_was == is) {
        back_done(p, in, !p->owed    ? SNP_SAY_NONE
                         : p->asked ? SNP_SAY_MV_DOWN : SNP_SAY_BACK);
        return;
    }
    const bool runs = o->mv == 0u || is == o->mv;
    if (!runs || (p->owed ? is < o->mv_was : is != p->last_mv)) {
        p->say_is = is;
        back_done(p, in, SNP_SAY_MV_LEFT);
        return;
    }
    if (!p->asked) {
        p->asked = true;
        p->say_is = is;
        p->io.ask(p->io.ctx, SRVN_REQ_SETMV, 0u, o->mv_was, 0u);
    } else if (past(p, in, SNP_VIEW_MS)) {
        back_refused(p, in);
    }
}

/* ------------------------------------------------------------ the outside */

void snp_init(snp_t *p, const snp_io_t *io, const uint8_t *note, size_t n)
{
    memset(p, 0, sizeof(*p));
    p->io = *io;
    if (note != NULL && n == 2u && note[0] == NOTE_MAGIC
        && note[1] == NOTE_DONE) {
        p->stale = p->marked = true;
    } else if (note != NULL && n != 0u) {
        p->kept = snp_note_get(note, n, &p->note);
        p->bad = !p->kept;
        p->owed = p->kept;
        if (!p->kept) {
            memset(&p->note, 0, sizeof(p->note));
        }
    }
}

snp_why_t snp_begin(snp_t *p, const snp_in_t *in, unsigned k,
                    snp_for_t what, uint16_t mv)
{
    if (p->st != (uint8_t)SNP_IDLE || p->note.k != 0u || p->bad) {
        return SNP_OWED;
    }
    const snp_why_t w = in->stopped || in->halted ? SNP_STOPPED
                                    : snp_plan(in, k, what, mv, &p->note);
    if (w != SNP_OK) {
        memset(&p->note, 0, sizeof(p->note));
        return w;
    }
    p->what = (uint8_t)what;
    p->why = (uint8_t)SNP_OK;
    p->owed = false;
    p->proven = false;
    p->kept = false;
    p->say_off = false;
    p->last_mv = p->note.mv_was;
    p->trips = in->v->trips;
    go(p, SNP_OFF, in->now_ms);
    if (!reads_off(in->v)) {
        all_off(p, in);
    }
    return SNP_OK;
}

void snp_end(snp_t *p, const snp_in_t *in, snp_why_t why)
{
    if (p->st == (uint8_t)SNP_IDLE || p->st >= (uint8_t)SNP_END) {
        return;
    }
    p->why = (uint8_t)why;
    all_off(p, in);
    go(p, SNP_END, in->now_ms);
}

void snp_step(snp_t *p, const snp_in_t *in)
{
    if (p->what == (uint8_t)SNP_FOR_SLOT && p->st < (uint8_t)SNP_END
        && in->v->pw_fresh) {
        p->last_mv = in->v->pw.set_mv;  /* TEST's step; frozen by the end */
    }
    if (p->st == (uint8_t)SNP_IDLE) {
        if (p->stale && in->now_ms - p->clean_ms >= SNP_AGAIN_MS) {
            clean(p, in->now_ms);
        }
        if (p->owed && past(p, in, p->pause ? SNP_AGAIN_MS : 0u)
            && may_back(p, in)) {
            p->pause = false;
            p->after_ms = in->now_ms;
            go(p, SNP_B_READ, in->now_ms);
        }
        return;
    }
    if (p->st < (uint8_t)SNP_END) {
        const snp_why_t cut = in->stopped || in->halted        ? SNP_STOPPED
                              : !in->v->fresh || !in->v->win_fresh ? SNP_LINK
                              : in->v->trips != p->trips       ? SNP_TRIPPED
                                                               : SNP_OK;
        if (cut != SNP_OK && p->st != (uint8_t)SNP_READY) {
            snp_end(p, in, cut);    /* a run has its own guard */
            return;
        }
        if (p->st <= (uint8_t)SNP_READ) {
            step_bind(p, in);
        } else if (p->st < (uint8_t)SNP_READY) {
            step_power(p, in);
        }
        return;
    }
    if (p->st == (uint8_t)SNP_END) {
        step_end(p, in);
        return;
    }
    if (p->drop && !p->posted) {
        forget(p, in->now_ms);
        go(p, SNP_IDLE, in->now_ms);
        return;
    }
    if (!may_back(p, in)) {
        if (!p->posted) {
            back_later(p, in);
        }
        return;
    }
    if (p->st == (uint8_t)SNP_B_READ) {
        step_compare(p, in);
    } else if (p->st <= (uint8_t)SNP_B_CHECK) {
        step_restore(p, in);
    } else if (p->st == (uint8_t)SNP_B_SOURCE) {
        step_source(p, in);
    } else {
        step_volt(p, in);
    }
}

void snp_written(snp_t *p, const rio_bind_res_t *res)
{
    if (!p->posted) {
        return;
    }
    p->posted = false;
    p->after_ms = res->end_ms;
    const bool ok = res->result == (uint8_t)OUTPUTS_OK;
    if (p->st == (uint8_t)SNP_WRITE) {
        /* Refused: the snapshot never shows it, which READ says at once. */
        p->st = (uint8_t)SNP_READ;
        p->asked = false;
        p->st_ms = ok ? res->end_ms : res->end_ms - SNP_READ_MS;
    } else if (p->st == (uint8_t)SNP_B_WRITE) {
        if (ok) {
            p->st = (uint8_t)SNP_B_CHECK;
            p->st_ms = res->end_ms;
            return;
        }
        p->owed = p->pause = true;
        p->st = (uint8_t)SNP_IDLE;
        p->st_ms = res->end_ms;
        /* Only an answer of the IOmcu is a refusal: a session at its tunnel
         * or no answer says nothing of the registers. */
        const bool no = res->result == (uint8_t)OUTPUTS_REFUSED
                        && res->gate == (uint8_t)RIO_BIND_SENT;
        p->tries = (uint8_t)(p->tries + (no ? 1u : 0u));
        if (p->tries >= SNP_TRIES) {
            p->say = (uint8_t)SNP_SAY_STUCK;
            p->say_k = p->note.k;
            forget(p, res->end_ms);
        }
    }
}

bool snp_preparing(const snp_t *p)
{
    return p->st != (uint8_t)SNP_IDLE && p->st < (uint8_t)SNP_READY;
}

bool snp_working(const snp_t *p)
{
    return p->st != (uint8_t)SNP_IDLE;
}

bool snp_owed(const snp_t *p)
{
    return p->note.k != 0u && !p->drop
           && (p->st == (uint8_t)SNP_IDLE
               || (p->owed && p->st > (uint8_t)SNP_END));
}

bool snp_returns(const snp_t *p)
{
    return p->st >= (uint8_t)SNP_END && !snp_owed(p);
}

void snp_leave(snp_t *p)
{
    if (snp_owed(p) && p->st != (uint8_t)SNP_IDLE) {
        p->drop = true;             /* once the write on its way has ended */
    } else if (snp_owed(p) || (p->bad && p->st == (uint8_t)SNP_IDLE)) {
        forget(p, p->st_ms);
    }
}

snp_say_t snp_take_say(snp_t *p)
{
    const snp_say_t s = (snp_say_t)p->say;
    p->say = (uint8_t)SNP_SAY_NONE;
    return s;
}
