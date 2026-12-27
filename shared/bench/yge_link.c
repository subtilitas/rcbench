/**
 * @file
 * @brief The panel's half of the YGE_PROG and YGE_DATA pages.  See yge_link.h.
 *
 * The request, STOP and ABORT, the CLOSE after a restart and the fetch rule are
 * page_req.c's; here is what is YGE's own: its page's numbers, what its
 * operations stage, and its read copy.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_link.h"

#include <stddef.h>
#include <string.h>

#include "link_crc.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "openyge_guard.h"

/** @brief A staged register of @p l by its write offset @p reg. */
#define SG(l, reg) ((l)->req.staged[(unsigned)(reg) - (unsigned)LINK_YP_W_PORT])
/** @brief The bit of a state or an operation in a set of page_req_kind_t. */
#define BIT(n) (1ul << (unsigned)(n))

/** @brief The page. */
static const page_req_kind_t k_kind = {
    .page = LINK_PAGE_YGE_PROG,
    .data_page = LINK_PAGE_YGE_DATA,
    .regs = LINK_YP_COUNT,
    .staged = LINK_YP_W_STAGED,
    .r_reads = LINK_YP_READS,
    .r_crc = LINK_YP_READ_CRC,
    .r_amount = LINK_YP_ENTRIES,
    .st_not_back = LINK_YGE_NOT_BACK,
    .f_have_read = LINK_YP_F_HAVE_READ,
    .st_runs = BIT(LINK_YGE_STOPPING) | BIT(LINK_YGE_POWER_OFF)
               | BIT(LINK_YGE_POWER_ON) | BIT(LINK_YGE_RUN),
    .op_staged = BIT(LINK_YGE_OP_OPEN) | BIT(LINK_YGE_OP_ENTER)
                 | BIT(LINK_YGE_OP_WRITE),
    .op_keyed = BIT(LINK_YGE_OP_ENTER) | BIT(LINK_YGE_OP_WRITE),
    .key = LINK_YGE_KEY,
    .minor = LINK_MINOR_YGE,
    .run_max_ms = YGE_LINK_RUN_MAX_MS,
    .amount_min = 1u,
    .amount_max = YGE_LINK_VALUES_MAX,
    .per_block = LINK_YD_COUNT,
    .blocks_max = YGE_LINK_VALUES_MAX / LINK_YD_COUNT,
    .more = 0u,
};

_Static_assert((int)LINK_YP_STATE == (int)PAGE_REQ_R_STATE
               && (int)LINK_YP_SEQ == (int)PAGE_REQ_R_SEQ
               && (int)LINK_YP_OP == (int)PAGE_REQ_R_OP
               && (int)LINK_YP_RESULT == (int)PAGE_REQ_R_RESULT
               && (int)LINK_YP_FLAGS == (int)PAGE_REQ_R_FLAGS
               && (int)LINK_YP_LINE == (int)PAGE_REQ_R_LINE
               && (int)LINK_YP_PORT == (int)PAGE_REQ_R_PLACE
               && (int)LINK_YP_SES == (int)PAGE_REQ_R_SES, "the first registers");
_Static_assert(LINK_YP_W_CMD == 0 && LINK_YP_W_SEQ == 1 && LINK_YP_W_KEY == 2
               && LINK_YP_W_CRC == 3 && LINK_YP_W_PORT == LINK_YP_W_CMD_FRAME
               && LINK_YP_W_BLOCK == LINK_YP_W_CMD_FRAME + LINK_YP_W_STAGED,
               "a command frame, the staged registers, the block");
_Static_assert((int)LINK_YGE_OP_OPEN == (int)PAGE_REQ_OP_OPEN
               && (int)LINK_YGE_OP_CLOSE == (int)PAGE_REQ_OP_CLOSE
               && (int)LINK_YGE_OP_ABORT == (int)PAGE_REQ_OP_ABORT
               && (int)LINK_YGE_OP_STOP == (int)PAGE_REQ_OP_STOP
               && (int)LINK_YGE_OP_CLEAR == (int)PAGE_REQ_OP_CLEAR
               && (int)LINK_YGE_OP_ENTER == (int)PAGE_REQ_OP_ENTER
               && (int)LINK_YGE_OP_HAND_DONE == (int)PAGE_REQ_OP_HAND
               && (int)LINK_YGE_OP_READ == (int)PAGE_REQ_OP_READ
               && (int)LINK_YGE_OP_WRITE == (int)PAGE_REQ_OP_WRITE, "the operations");
_Static_assert((int)LINK_YGE_FREE == (int)PAGE_REQ_ST_FREE
               && (int)LINK_YGE_OPEN == (int)PAGE_REQ_ST_OPEN
               && (int)LINK_YGE_HAND_WAIT == (int)PAGE_REQ_ST_HAND_WAIT
               && (int)LINK_YGE_RUN == (int)PAGE_REQ_ST_RUN
               && (int)LINK_YGE_READY == (int)PAGE_REQ_ST_READY, "the states");
_Static_assert(LINK_YP_F_STOPPED == (unsigned)PAGE_REQ_F_STOPPED
               && LINK_YP_F_FAULT == (unsigned)PAGE_REQ_F_FAULT, "the flags");
_Static_assert(LINK_YP_COUNT <= PAGE_REQ_STATUS_MAX
               && LINK_YP_W_STAGED <= PAGE_REQ_STAGED_MAX
               && LINK_YD_COUNT == PAGE_REQ_BLOCK_REGS, "the module's room");
_Static_assert(LINK_YD_READ == 0, "the blocks of a fetch");

/**
 * @brief The request part of a module.
 * @param l The module.
 * @return It; NULL for NULL.
 */
static page_req_t *req_of(yge_link_t *l)
{
    return l != NULL ? &l->req : NULL;
}

/* --- requests ------------------------------------------------------------ */

page_req_start_t yge_link_open(yge_link_t *l, uint8_t port, uint32_t id)
{
    const page_req_start_t r = page_req_begin(req_of(l), LINK_YGE_OP_OPEN, id);

    if (r == PAGE_REQ_START_OK) {
        SG(l, LINK_YP_W_PORT) = port;
    }
    return r;
}

page_req_start_t yge_link_enter(yge_link_t *l, const yge_link_power_t *p,
                                uint32_t id)
{
    if (p == NULL) {
        return PAGE_REQ_START_ARG;
    }
    const page_req_start_t r = page_req_begin(req_of(l), LINK_YGE_OP_ENTER, id);

    if (r == PAGE_REQ_START_OK) {
        SG(l, LINK_YP_W_PORT) = (uint16_t)(l->req.status[LINK_YP_PORT] & 0xFFu);
        SG(l, LINK_YP_W_POWER) = p->power;
        SG(l, LINK_YP_W_MV) = p->mv;
        SG(l, LINK_YP_W_MA) = p->ma;
        SG(l, LINK_YP_W_BOOT_MS) = p->boot_ms;
    }
    return r;
}

page_req_start_t yge_link_write(yge_link_t *l, const uint16_t *draft,
                                uint16_t n, uint16_t reads, uint16_t read_crc,
                                uint32_t id)
{
    if (draft == NULL || n == 0u || n > YGE_LINK_VALUES_MAX) {
        return PAGE_REQ_START_ARG;
    }
    const page_req_start_t r = page_req_begin(req_of(l), LINK_YGE_OP_WRITE, id);

    if (r != PAGE_REQ_START_OK) {
        return r;
    }
    for (unsigned at = 0u; at < n; at += LINK_YD_COUNT) {
        const unsigned left = n - at;

        memcpy(page_req_block(&l->req, (uint8_t)(LINK_YD_DRAFT + at / LINK_YD_COUNT)),
               &draft[at],
               (left < LINK_YD_COUNT ? left : LINK_YD_COUNT) * sizeof(draft[0]));
    }
    SG(l, LINK_YP_W_READS) = reads;
    SG(l, LINK_YP_W_READ_CRC) = read_crc;
    SG(l, LINK_YP_W_DRAFT_CRC) = oy_guard_table_crc(draft, n);
    return r;
}

/* --- the exchanges ------------------------------------------------------- */

/**
 * @brief A block of the read copy: into the buffer, and at the last one the
 *        check against the CRC the page named.
 * @param l    The module.
 * @param regs Its registers.
 */
static void fetch_took(yge_link_t *l, const uint16_t *regs)
{
    yge_link_image_t *im = &l->image;

    memcpy(&l->fetch_buf[(size_t)page_req_fetch_block(&l->req) * LINK_YD_COUNT],
           regs, LINK_YD_COUNT * sizeof(regs[0]));
    if (!page_req_fetch_took(&l->req)) {
        return;
    }
    const page_req_mark_t *m = &l->req.fetch;
    const bool ok = oy_guard_table_crc(l->fetch_buf, m->amount) == m->crc;

    if (ok) {
        memset(im->value, 0, sizeof(im->value));
        memcpy(im->value, l->fetch_buf, (size_t)m->amount * sizeof(im->value[0]));
        im->reads = m->reads;
        im->read_crc = m->crc;
        im->entries = m->amount;
    }
    page_req_fetch_end(&l->req, ok);
}

void yge_link_done(yge_link_t *l, int result, const uint16_t *regs)
{
    if (l == NULL) {
        return;
    }
    if (page_req_done(&l->req, result, regs) && regs != NULL) {
        fetch_took(l, regs);
    }
    l->image.gen = l->req.copy_gen;
}

unsigned yge_link_service(yge_link_t *l, uint32_t now_ms, page_req_xchg_fn xchg,
                          void *ctx)
{
    static uint16_t s_regs[LINK_MAX_REGS];
    unsigned made = 0u;
    page_req_xfer_t x;

    if (xchg == NULL) {
        return 0u;
    }
    while (made < PAGE_REQ_PASS_MAX && page_req_next(req_of(l), now_ms, &x)) {
        const int r = xchg(ctx, &x, x.write ? NULL : s_regs);

        yge_link_done(l, r, (!x.write && r == PAGE_REQ_ACK) ? s_regs : NULL);
        ++made;
        if (r == PAGE_REQ_NO_ANSWER) {
            break;
        }
    }
    return made;
}

/* --- set-up and copies --------------------------------------------------- */

void yge_link_init(yge_link_t *l)
{
    if (l != NULL) {
        memset(l, 0, sizeof(*l));
        page_req_init(&l->req, &k_kind);
    }
}

void yge_link_lost(yge_link_t *l)
{
    if (l != NULL) {
        page_req_lost(&l->req);
        l->image.gen = 0u;
    }
}

void yge_link_came_up(yge_link_t *l, uint16_t minor)
{
    page_req_came_up(req_of(l), minor);
}

void yge_link_readout(const yge_link_t *l, yge_link_readout_t *r)
{
    if (l == NULL || r == NULL) {
        return;
    }
    const uint16_t *s = l->req.status;

    memset(r, 0, sizeof(*r));
    r->phase = page_req_phase(&l->req);
    r->minor = l->req.minor;
    r->known = l->req.known != 0u;
    r->gpio = 0xFFu;
    r->port = 0xFFu;
    r->writing = 0xFFu;
    if (!r->known) {
        return;
    }
    r->state = (uint8_t)s[LINK_YP_STATE];
    r->flags = s[LINK_YP_FLAGS];
    r->held = s[LINK_YP_STATE] != (uint16_t)LINK_YGE_FREE;
    r->ours = l->req.ours != 0u;
    r->port = (uint8_t)(s[LINK_YP_PORT] & 0xFFu);
    r->line = (uint8_t)(s[LINK_YP_LINE] & 0xFFu);
    r->gpio = (uint8_t)(s[LINK_YP_LINE] >> 8);
    r->op = (uint8_t)s[LINK_YP_OP];
    r->result = (uint8_t)(s[LINK_YP_RESULT] & 0xFFu);
    r->refusal = (uint8_t)(s[LINK_YP_RESULT] >> 8);
    r->ses = (uint8_t)(s[LINK_YP_SES] & 0xFFu);
    r->guard = (uint8_t)(s[LINK_YP_SES] >> 8);
    r->bad_index = s[LINK_YP_BAD_INDEX];
    r->type = s[LINK_YP_TYPE];
    r->firmware = (uint32_t)s[LINK_YP_FW_LO] | ((uint32_t)s[LINK_YP_FW_HI] << 16);
    r->serial = (uint32_t)s[LINK_YP_SERIAL_LO]
                | ((uint32_t)s[LINK_YP_SERIAL_HI] << 16);
    r->entries = s[LINK_YP_ENTRIES];
    r->reads = s[LINK_YP_READS];
    r->read_crc = s[LINK_YP_READ_CRC];
    r->seen = (uint8_t)(s[LINK_YP_PROGRESS] & 0xFFu);
    r->writing = (uint8_t)(s[LINK_YP_PROGRESS] >> 8);
    r->t_ms = s[LINK_YP_T_MS];
    r->ses_state = (uint8_t)(s[LINK_YP_SES_STATE] & 0xFFu);
    r->ro_why = (uint8_t)(s[LINK_YP_SES_STATE] >> 8);
    r->misses = s[LINK_YP_MISSES];
    r->dropped = s[LINK_YP_DROPPED];
}

const yge_link_image_t *yge_link_image(const yge_link_t *l)
{
    return l != NULL ? &l->image : NULL;
}
