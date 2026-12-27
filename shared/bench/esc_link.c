/**
 * @file
 * @brief The panel's half of the ESC_WIRE and ESC_DATA pages.  See esc_link.h.
 *
 * The request, STOP and ABORT, the CLOSE after a restart and the fetch rule are
 * page_req.c's; here is what is the ESC wire's own: its page's numbers, what
 * its operations stage, and where the blocks of its read copy go.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_link.h"

#include <stddef.h>
#include <string.h>

#include "link_crc.h"
#include "link_page_ids.h"

/** @brief A staged register of @p l by its write offset @p reg. */
#define SG(l, reg) ((l)->req.staged[(unsigned)(reg) - (unsigned)LINK_EW_W_TARGET])
/** @brief The bit of a state or an operation in a set of page_req_kind_t. */
#define BIT(n) (1ul << (unsigned)(n))

/** @brief The page. */
static const page_req_kind_t k_kind = {
    .page = LINK_PAGE_ESC_WIRE,
    .data_page = LINK_PAGE_ESC_DATA,
    .regs = LINK_EW_COUNT,
    .staged = LINK_EW_W_STAGED,
    .r_reads = LINK_EW_READS,
    .r_crc = LINK_EW_READ_CRC,
    .r_amount = LINK_EW_LEN,
    .st_not_back = LINK_ESC_NOT_BACK,
    .f_have_read = LINK_EW_F_HAVE_READ,
    .st_runs = BIT(LINK_ESC_STOPPING) | BIT(LINK_ESC_POWER_OFF) | BIT(LINK_ESC_LEAD)
               | BIT(LINK_ESC_POWER_ON) | BIT(LINK_ESC_RUN),
    .op_staged = BIT(LINK_ESC_OP_OPEN) | BIT(LINK_ESC_OP_ENTER)
                 | BIT(LINK_ESC_OP_WRITE) | BIT(LINK_ESC_OP_RESTORE),
    .op_keyed = BIT(LINK_ESC_OP_WRITE) | BIT(LINK_ESC_OP_RESTORE),
    .key = LINK_ESC_WRITE_KEY,
    .minor = LINK_MINOR_ESC_WIRE,
    .run_max_ms = ESC_LINK_RUN_MAX_MS,
    /* The name and `info` of an ESC come with the page whatever its LEN says. */
    .amount_min = 0u,
    .amount_max = 0xFFFFu,
    .per_block = LINK_ED_BLOCK_BYTES,
    .blocks_max = ESC_LINK_PAGE_MAX / LINK_ED_BLOCK_BYTES,
    .more_first = LINK_ED_NAME,
    .more = LINK_ED_BACKUP - LINK_ED_NAME,
};

_Static_assert((int)LINK_EW_STATE == (int)PAGE_REQ_R_STATE
               && (int)LINK_EW_SEQ == (int)PAGE_REQ_R_SEQ
               && (int)LINK_EW_OP == (int)PAGE_REQ_R_OP
               && (int)LINK_EW_RESULT == (int)PAGE_REQ_R_RESULT
               && (int)LINK_EW_FLAGS == (int)PAGE_REQ_R_FLAGS
               && (int)LINK_EW_LINE == (int)PAGE_REQ_R_LINE
               && (int)LINK_EW_TARGET == (int)PAGE_REQ_R_PLACE
               && (int)LINK_EW_SES == (int)PAGE_REQ_R_SES, "the first registers");
_Static_assert(LINK_EW_W_CMD == 0 && LINK_EW_W_SEQ == 1 && LINK_EW_W_KEY == 2
               && LINK_EW_W_CRC == 3 && LINK_EW_W_TARGET == LINK_EW_W_CMD_FRAME
               && LINK_EW_W_BLOCK == LINK_EW_W_CMD_FRAME + LINK_EW_W_STAGED,
               "a command frame, the staged registers, the block");
_Static_assert((int)LINK_ESC_OP_OPEN == (int)PAGE_REQ_OP_OPEN
               && (int)LINK_ESC_OP_CLOSE == (int)PAGE_REQ_OP_CLOSE
               && (int)LINK_ESC_OP_ABORT == (int)PAGE_REQ_OP_ABORT
               && (int)LINK_ESC_OP_STOP == (int)PAGE_REQ_OP_STOP
               && (int)LINK_ESC_OP_CLEAR == (int)PAGE_REQ_OP_CLEAR
               && (int)LINK_ESC_OP_ENTER == (int)PAGE_REQ_OP_ENTER
               && (int)LINK_ESC_OP_DONE == (int)PAGE_REQ_OP_HAND
               && (int)LINK_ESC_OP_READ == (int)PAGE_REQ_OP_READ
               && (int)LINK_ESC_OP_WRITE == (int)PAGE_REQ_OP_WRITE, "the operations");
_Static_assert((int)LINK_ESC_FREE == (int)PAGE_REQ_ST_FREE
               && (int)LINK_ESC_OPEN == (int)PAGE_REQ_ST_OPEN
               && (int)LINK_ESC_HAND_WAIT == (int)PAGE_REQ_ST_HAND_WAIT
               && (int)LINK_ESC_RUN == (int)PAGE_REQ_ST_RUN
               && (int)LINK_ESC_READY == (int)PAGE_REQ_ST_READY, "the states");
_Static_assert(LINK_EW_F_STOPPED == (unsigned)PAGE_REQ_F_STOPPED
               && LINK_EW_F_FAULT == (unsigned)PAGE_REQ_F_FAULT, "the flags");
_Static_assert(LINK_EW_COUNT <= PAGE_REQ_STATUS_MAX
               && LINK_EW_W_STAGED <= PAGE_REQ_STAGED_MAX
               && LINK_ED_COUNT == PAGE_REQ_BLOCK_REGS, "the module's room");
_Static_assert(LINK_ED_READ == 0 && LINK_ED_NAME + 1u == LINK_ED_INFO
               && LINK_ED_INFO + 2u == LINK_ED_MUSIC
               && LINK_ED_MUSIC + 4u == LINK_ED_BACKUP, "the blocks of a fetch");

/**
 * @brief The request part of a module.
 * @param l The module.
 * @return It; NULL for NULL.
 */
static page_req_t *req_of(esc_link_t *l)
{
    return l != NULL ? &l->req : NULL;
}

/* --- requests ------------------------------------------------------------ */

page_req_start_t esc_link_open(esc_link_t *l, uint16_t target, uint32_t id)
{
    const page_req_start_t r = page_req_begin(req_of(l), LINK_ESC_OP_OPEN, id);

    if (r == PAGE_REQ_START_OK) {
        SG(l, LINK_EW_W_TARGET) = target;
    }
    return r;
}

page_req_start_t esc_link_enter(esc_link_t *l, const esc_link_power_t *p,
                                uint32_t id)
{
    if (p == NULL) {
        return PAGE_REQ_START_ARG;
    }
    const page_req_start_t r = page_req_begin(req_of(l), LINK_ESC_OP_ENTER, id);

    if (r == PAGE_REQ_START_OK) {
        SG(l, LINK_EW_W_TARGET) = l->req.status[LINK_EW_TARGET];
        SG(l, LINK_EW_W_POWER) = p->power;
        SG(l, LINK_EW_W_MV) = p->mv;
        SG(l, LINK_EW_W_MA) = p->ma;
        SG(l, LINK_EW_W_HOLD_LO) = (uint16_t)(p->hold_ms & 0xFFFFu);
        SG(l, LINK_EW_W_HOLD_HI) = (uint16_t)(p->hold_ms >> 16);
        SG(l, LINK_EW_W_OFF_MS) = p->off_ms;
    }
    return r;
}

/**
 * @brief Bytes into the next block the request sends, 2 to a register, the low
 *        byte first.
 * @param l     The module.
 * @param block Its number.
 * @param bytes The bytes.
 * @param n     How many, LINK_ED_BLOCK_BYTES at most; 0 behind them.
 */
static void block_of(esc_link_t *l, unsigned block, const uint8_t *bytes, size_t n)
{
    uint16_t *regs = page_req_block(&l->req, (uint8_t)block);

    for (size_t i = 0u; i < n; ++i) {
        regs[i / 2u] |= (uint16_t)((unsigned)bytes[i] << (i % 2u * 8u));
    }
}

/**
 * @brief What WRITE and RESTORE share: the draft and the staged registers.
 * @param l        The module.
 * @param op       The operation.
 * @param identity RESTORE: the identity, sent ahead of the draft; else NULL.
 * @param draft    The draft.
 * @param len      Its bytes.
 * @param reads    LINK_EW_READS.
 * @param read_crc LINK_EW_READ_CRC.
 * @param id       The caller's number of the request.
 * @return PAGE_REQ_START_OK, or why not.
 */
static page_req_start_t keyed(esc_link_t *l, link_esc_op_t op,
                              const uint8_t *identity, const uint8_t *draft,
                              uint16_t len, uint16_t reads, uint16_t read_crc,
                              uint32_t id)
{
    if (draft == NULL || len == 0u || len > ESC_LINK_PAGE_MAX) {
        return PAGE_REQ_START_ARG;
    }
    const page_req_start_t r = page_req_begin(req_of(l), (uint8_t)op, id);

    if (r != PAGE_REQ_START_OK) {
        return r;
    }
    if (identity != NULL) {
        block_of(l, LINK_ED_BACKUP, identity, LINK_ED_BLOCK_BYTES);
    }
    for (size_t at = 0u; at < len; at += LINK_ED_BLOCK_BYTES) {
        const size_t left = len - at;

        block_of(l, LINK_ED_DRAFT + (unsigned)(at / LINK_ED_BLOCK_BYTES), &draft[at],
                 left < LINK_ED_BLOCK_BYTES ? left : LINK_ED_BLOCK_BYTES);
    }
    SG(l, LINK_EW_W_READS) = reads;
    SG(l, LINK_EW_W_READ_CRC) = read_crc;
    SG(l, LINK_EW_W_DRAFT_CRC) = link_crc(LINK_CRC_INIT, draft, len);
    return r;
}

page_req_start_t esc_link_write(esc_link_t *l, const uint8_t *draft,
                                uint16_t len, uint16_t reads,
                                uint16_t read_crc, uint32_t id)
{
    return keyed(l, LINK_ESC_OP_WRITE, NULL, draft, len, reads, read_crc, id);
}

page_req_start_t esc_link_restore(esc_link_t *l, const uint8_t *draft,
                                  uint16_t len, const uint8_t *identity,
                                  uint16_t reads, uint16_t read_crc,
                                  uint32_t id)
{
    if (identity == NULL) {
        return PAGE_REQ_START_ARG;
    }
    return keyed(l, LINK_ESC_OP_RESTORE, identity, draft, len, reads, read_crc, id);
}

/* --- the exchanges ------------------------------------------------------- */

/**
 * @brief A block of the read copy: into the copy, and at the last one the
 *        check.
 * @param l    The module.
 * @param regs Its registers.
 */
static void fetch_took(esc_link_t *l, const uint16_t *regs)
{
    esc_link_image_t *im = &l->image;
    const unsigned block = page_req_fetch_block(&l->req);
    uint8_t b[LINK_ED_BLOCK_BYTES];

    for (unsigned i = 0u; i < LINK_ED_COUNT; ++i) {
        b[(size_t)i * 2u] = (uint8_t)(regs[i] & 0xFFu);
        b[(size_t)i * 2u + 1u] = (uint8_t)(regs[i] >> 8);
    }
    if (block < LINK_ED_DRAFT) {
        memcpy(&im->page[(size_t)block * LINK_ED_BLOCK_BYTES], b, sizeof(b));
    } else if (block == LINK_ED_NAME) {
        memcpy(im->name, b, sizeof(b));
    } else if (block < LINK_ED_MUSIC) {
        memcpy(&im->info[(size_t)(block - LINK_ED_INFO) * LINK_ED_BLOCK_BYTES], b,
               sizeof(b));
    } else if (block < LINK_ED_BACKUP) {
        memcpy(&im->music[(size_t)(block - LINK_ED_MUSIC) * LINK_ED_BLOCK_BYTES], b,
               sizeof(b));
    }
    if (!page_req_fetch_took(&l->req)) {
        return;
    }
    /* The whole copy, as the page says it is. */
    const page_req_mark_t *m = &l->req.fetch;
    const uint16_t len = m->amount <= ESC_LINK_PAGE_MAX ? m->amount : 0u;
    const bool ok = link_crc(LINK_CRC_INIT, im->page, len) == m->crc;

    im->name[sizeof(im->name) - 1u] = '\0';
    im->music[sizeof(im->music) - 1u] = '\0';
    if (ok) {
        im->reads = m->reads;
        im->read_crc = m->crc;
        im->len = len;
    }
    page_req_fetch_end(&l->req, ok);
}

void esc_link_done(esc_link_t *l, int result, const uint16_t *regs)
{
    if (l == NULL) {
        return;
    }
    if (page_req_done(&l->req, result, regs) && regs != NULL) {
        fetch_took(l, regs);
    }
    l->image.gen = l->req.copy_gen;
}

unsigned esc_link_service(esc_link_t *l, uint32_t now_ms, page_req_xchg_fn xchg,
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

        esc_link_done(l, r, (!x.write && r == PAGE_REQ_ACK) ? s_regs : NULL);
        ++made;
        if (r == PAGE_REQ_NO_ANSWER) {
            break;
        }
    }
    return made;
}

/* --- set-up and copies --------------------------------------------------- */

void esc_link_init(esc_link_t *l)
{
    if (l != NULL) {
        memset(l, 0, sizeof(*l));
        page_req_init(&l->req, &k_kind);
    }
}

void esc_link_lost(esc_link_t *l)
{
    if (l != NULL) {
        page_req_lost(&l->req);
        l->image.gen = 0u;
    }
}

void esc_link_came_up(esc_link_t *l, uint16_t minor)
{
    page_req_came_up(req_of(l), minor);
}

void esc_link_readout(const esc_link_t *l, esc_link_readout_t *r)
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
    if (!r->known) {
        return;
    }
    r->state = (uint8_t)s[LINK_EW_STATE];
    r->flags = s[LINK_EW_FLAGS];
    r->held = s[LINK_EW_STATE] != (uint16_t)LINK_ESC_FREE;
    r->ours = l->req.ours != 0u;
    r->target = s[LINK_EW_TARGET];
    r->line = (uint8_t)(s[LINK_EW_LINE] & 0xFFu);
    r->gpio = (uint8_t)(s[LINK_EW_LINE] >> 8);
    r->op = (uint8_t)s[LINK_EW_OP];
    r->result = (uint8_t)(s[LINK_EW_RESULT] & 0xFFu);
    r->refusal = (uint8_t)(s[LINK_EW_RESULT] >> 8);
    r->ses = (uint8_t)(s[LINK_EW_SES] & 0xFFu);
    r->guard = (uint8_t)(s[LINK_EW_SES] >> 8);
    r->fw = (uint8_t)(s[LINK_EW_ID] & 0xFFu);
    r->layout = (uint8_t)(s[LINK_EW_ID] >> 8);
    r->why = (uint8_t)(s[LINK_EW_WHY] & 0xFFu);
    r->cpu = (uint8_t)(s[LINK_EW_WHY] >> 8);
    r->signature = s[LINK_EW_SIGNATURE];
    r->len = s[LINK_EW_LEN];
    r->bad_off = s[LINK_EW_BAD_OFF];
    r->clipped = s[LINK_EW_CLIPPED];
    r->tries = s[LINK_EW_TRIES];
    r->reads = s[LINK_EW_READS];
    r->read_crc = s[LINK_EW_READ_CRC];
    r->t_ms = s[LINK_EW_T_MS];
    r->pin_code = (uint8_t)(s[LINK_EW_CONTACT] & 0xFFu);
    r->flash_code = (uint8_t)(s[LINK_EW_CONTACT] >> 8);
    r->protocol = (uint8_t)s[LINK_EW_PROTOCOL];
}

const esc_link_image_t *esc_link_image(const esc_link_t *l)
{
    return l != NULL ? &l->image : NULL;
}
