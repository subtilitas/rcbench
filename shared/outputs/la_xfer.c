/**
 * @file
 * @brief The panel's side of the logic analyser's pages.
 *
 * See la_xfer.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_xfer.h"

#include <stddef.h>
#include <string.h>

#include "base_crc32.h"
#include "la_page.h"
#include "link_crc.h"
#include "link_page_ids.h"

/** @brief The reason of a fetch that ran out of tries; la_fetch_resume()
 *         carries on after it. */
static const char k_lost[] = "the link was lost";

/**
 * @brief Two registers as a 32-bit value, the low word first.
 *
 * @param r  The low word's register.
 * @return   The 32 bits as one number.
 */
static uint32_t join32(const uint16_t *r)
{
    return (uint32_t)r[0] | ((uint32_t)r[1] << 16);
}

void la_ctl_decode(const uint16_t *regs, la_ctl_t *out)
{
    memset(out, 0, sizeof(*out));
    out->state = (link_la_state_t)regs[LINK_LC_STATE];
    out->seq = regs[LINK_LC_SEQ];
    out->ref = (link_la_ref_t)regs[LINK_LC_REF];
    out->cfg_err = (la_err_t)(regs[LINK_LC_CFG] & 0xFFu);
    out->cfg_gpio = (uint8_t)(regs[LINK_LC_CFG] >> 8);
    out->end = (link_la_end_t)regs[LINK_LC_END];
    out->format = (link_la_format_t)regs[LINK_LC_FORMAT];
    out->span_base = (uint8_t)(regs[LINK_LC_SPAN] & 0xFFu);
    out->span_width = (uint8_t)(regs[LINK_LC_SPAN] >> 8);
    out->mask = join32(&regs[LINK_LC_MASK_LO]);
    out->rate_hz = join32(&regs[LINK_LC_RATE_LO]);
    out->count = join32(&regs[LINK_LC_COUNT_LO]);
    out->trig = join32(&regs[LINK_LC_TRIG_LO]);
    out->bytes = join32(&regs[LINK_LC_BYTES_LO]);
    out->crc = join32(&regs[LINK_LC_CRC_LO]);
    out->blocks = regs[LINK_LC_BLOCKS];
    out->gen = regs[LINK_LC_GEN];
    out->flags = regs[LINK_LC_FLAGS];
}

la_link_t la_xfer_status(const la_transport_t *t, la_ctl_t *out)
{
    uint16_t regs[LINK_LC_COUNT];

    if (t == NULL || t->read_page == NULL || out == NULL) {
        return LA_LINK_LOST;
    }
    const la_link_t got = t->read_page(t->ctx, (uint8_t)LINK_PAGE_LA_CTL, 0u,
                                       (uint8_t)LINK_LC_COUNT, regs);
    if (got == LA_LINK_OK) {
        la_ctl_decode(regs, out);
    }
    return got;
}

la_link_t la_xfer_command(const la_transport_t *t, link_la_op_t op,
                          uint16_t seq, const la_req_t *req)
{
    uint16_t frame[LINK_LC_W_CMD_FRAME] = { (uint16_t)op, seq, 0u, 0u };

    if (t == NULL || t->write_regs == NULL) {
        return LA_LINK_LOST;
    }
    if (op == LINK_LA_OP_ARM) {
        uint16_t staged[LINK_LC_W_STAGED];
        la_page_stage(req, staged);
        const la_link_t got = t->write_regs(t->ctx, (uint8_t)LINK_PAGE_LA_CTL,
                                            (uint8_t)LINK_LC_W_STAGED0,
                                            (uint8_t)LINK_LC_W_STAGED, staged);
        if (got != LA_LINK_OK) {
            return got;
        }
        frame[LINK_LC_W_CRC] = link_regs_crc(staged, LINK_LC_W_STAGED);
    }
    return t->write_regs(t->ctx, (uint8_t)LINK_PAGE_LA_CTL, 0u,
                         (uint8_t)LINK_LC_W_CMD_FRAME, frame);
}

/**
 * @brief Mark a fetch failed.
 *
 * @param f    The fetch.
 * @param why  The reason.
 * @return     LA_FETCH_FAILED.
 */
static la_fetch_state_t fail(la_fetch_t *f, const char *why)
{
    f->state = LA_FETCH_FAILED;
    f->why = why;
    f->resumable = why == k_lost;
    return f->state;
}

/**
 * @brief Count a transaction that went unanswered, or a block that was not
 *        the one asked for; stop after LA_FETCH_TRIES in a row.
 *
 * @param f  The fetch.
 * @return   The state after it.
 */
static la_fetch_state_t lost(la_fetch_t *f)
{
    ++f->lost;
    if (++f->tries >= LA_FETCH_TRIES) {
        return fail(f, k_lost);
    }
    return f->state;
}

bool la_fetch_begin(la_fetch_t *f, const la_ctl_t *ctl, uint8_t *buf,
                    uint32_t cap)
{
    if (f == NULL) {
        return false;
    }
    memset(f, 0, sizeof(*f));
    f->why = "";
    if (ctl == NULL || buf == NULL) {
        (void)fail(f, "there is nothing to fetch into");
        return false;
    }
    if (ctl->state != LINK_LA_DONE) {
        (void)fail(f, "no capture is held");
        return false;
    }
    if (ctl->bytes > LINK_LA_BYTES_MAX
        || (uint32_t)ctl->blocks
               != (ctl->bytes + LINK_LD_BYTES - 1u) / LINK_LD_BYTES) {
        (void)fail(f, "the capture's length and blocks disagree");
        return false;
    }
    if (ctl->bytes > cap) {
        (void)fail(f, "the capture does not fit");
        return false;
    }
    f->ctl = *ctl;
    f->buf = buf;
    f->cap = cap;
    f->state = LA_FETCH_RUNNING;
    return true;
}

/**
 * @brief The end: LA_CTL again, then the CRC over the whole.
 *
 * @param f  The fetch.
 * @param t  The transport.
 * @return   The state after it.
 */
static la_fetch_state_t check_end(la_fetch_t *f, const la_transport_t *t)
{
    la_ctl_t now;
    const la_link_t got = la_xfer_status(t, &now);

    if (got == LA_LINK_LOST) {
        return lost(f);
    }
    if (got != LA_LINK_OK) {
        return fail(f, "the IOmcu refused LA_CTL");
    }
    f->tries = 0u;
    if (now.state != LINK_LA_DONE || now.gen != f->ctl.gen
        || now.bytes != f->ctl.bytes || now.crc != f->ctl.crc) {
        /* Blocks of two captures are no capture. */
        return fail(f, "the capture changed during the fetch");
    }
    if (base_crc32_small(0u, f->buf, (size_t)f->ctl.bytes) == f->ctl.crc) {
        f->state = LA_FETCH_DONE;
        return f->state;
    }
    if (++f->passes >= LA_FETCH_PASSES) {
        return fail(f, "it did not match its CRC");
    }
    /* No block can be told apart as the bad one: all of it again. */
    f->at = 0u;
    f->next = 0u;
    return f->state;
}

/**
 * @brief One block: name it, read it, place it.
 *
 * @param f  The fetch.
 * @param t  The transport.
 * @return   The state after it.
 */
static la_fetch_state_t one_block(la_fetch_t *f, const la_transport_t *t)
{
    const uint16_t want = f->next;
    la_link_t got = t->write_regs(t->ctx, (uint8_t)LINK_PAGE_LA_DATA,
                                  (uint8_t)LINK_LD_BLOCK, 1u, &want);
    if (got == LA_LINK_LOST) {
        return lost(f);
    }
    if (got != LA_LINK_OK) {
        return fail(f, "the IOmcu refused the block: the capture is gone");
    }
    uint16_t regs[LINK_LD_COUNT];
    got = t->read_page(t->ctx, (uint8_t)LINK_PAGE_LA_DATA, 0u,
                       (uint8_t)LINK_LD_COUNT, regs);
    if (got == LA_LINK_LOST) {
        return lost(f);
    }
    if (got != LA_LINK_OK || regs[LINK_LD_BLOCK] == LINK_LD_NONE) {
        return fail(f, "the IOmcu refused the block: the capture is gone");
    }
    if (regs[LINK_LD_BLOCK] != want) {
        /* A reply to a question not asked: placing it would fill a hole
         * with the wrong bytes.  Asked again. */
        return lost(f);
    }
    uint32_t left = f->ctl.bytes - f->at;
    if (left > LINK_LD_BYTES) {
        left = LINK_LD_BYTES;
    }
    for (uint32_t i = 0; i < left; ++i) {
        const uint16_t w = regs[LINK_LD_DATA + i / 2u];
        f->buf[f->at + i] = (uint8_t)((i & 1u) != 0u ? (w >> 8) : (w & 0xFFu));
    }
    f->at += left;
    ++f->next;
    ++f->blocks_read;
    f->tries = 0u;
    return f->state;
}

la_fetch_state_t la_fetch_step(la_fetch_t *f, const la_transport_t *t,
                               unsigned blocks)
{
    if (f == NULL) {
        return LA_FETCH_FAILED;
    }
    if (f->state != LA_FETCH_RUNNING) {
        return f->state;
    }
    if (t == NULL || t->read_page == NULL || t->write_regs == NULL) {
        return fail(f, "there is no link to ask on");
    }
    for (unsigned i = 0; i < blocks && f->state == LA_FETCH_RUNNING; ++i) {
        if (f->at >= f->ctl.bytes) {
            (void)check_end(f, t);
        } else {
            (void)one_block(f, t);
        }
    }
    return f->state;
}

bool la_fetch_resume(la_fetch_t *f)
{
    if (f == NULL || f->state != LA_FETCH_FAILED || !f->resumable) {
        return false;
    }
    f->state = LA_FETCH_RUNNING;
    f->why = "";
    f->tries = 0u;
    f->resumable = false;
    return true;
}

const char *la_fetch_why(const la_fetch_t *f)
{
    return (f != NULL && f->why != NULL) ? f->why : "";
}
