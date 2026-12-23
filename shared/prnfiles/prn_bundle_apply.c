/**
 * @file prn_bundle_apply.c
 * @brief The card files a bundle writes, and the job after the download
 *        (prn_bundle.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "prn_bundle.h"

#include <ctype.h>
#include <string.h>

/**
 * @brief Write one bundle file: `<id>.NEW` first; a card file of the id
 *        moves aside to `<id>.OLD`; `<id>.NEW` takes the name; then
 *        `<id>.OLD` goes.  A failed step puts `<id>.OLD` back and removes
 *        `<id>.NEW`, so the card keeps the file it had.
 * @param b    the bundle
 * @param f    the file
 * @param have the card holds `<id>.prn`
 * @param io   the card
 * @return true when `<id>.prn` holds the file
 */
static bool write_one(const uint8_t *b, const prnb_file_t *f, bool have,
                      const prnb_io_t *io)
{
    char tmp[PRNB_FILE_NAME_MAX], dst[PRNB_FILE_NAME_MAX];
    char old[PRNB_FILE_NAME_MAX];
    if (!prnb_file_name(f->id, ".NEW", tmp, sizeof(tmp))
        || !prnb_file_name(f->id, ".prn", dst, sizeof(dst))
        || !prnb_file_name(f->id, ".OLD", old, sizeof(old))) {
        return false;
    }
    /* A .OLD a cut left behind: the .prn beside it is the one to keep. */
    io->remove(io->ctx, old);
    if (!io->write(io->ctx, tmp, b + f->off, f->len)) {
        io->remove(io->ctx, tmp);
        return false;
    }
    if (have && !io->rename(io->ctx, dst, old)) {
        io->remove(io->ctx, tmp);
        return false;
    }
    if (!io->rename(io->ctx, tmp, dst)) {
        if (have) {
            (void)io->rename(io->ctx, old, dst);
        }
        io->remove(io->ctx, tmp);
        return false;
    }
    if (have) {
        io->remove(io->ctx, old);
    }
    return true;
}

bool prnb_claim_take(prnb_claim_t *c)
{
    int free_now = 0;
    return atomic_compare_exchange_strong(&c->held, &free_now, -1);
}

void prnb_claim_give(prnb_claim_t *c)
{
    int whole = -1;
    (void)atomic_compare_exchange_strong(&c->held, &whole, 0);
}

bool prnb_claim_share(prnb_claim_t *c)
{
    int n = atomic_load(&c->held);
    while (n >= 0) {
        if (atomic_compare_exchange_weak(&c->held, &n, n + 1)) {
            return true;
        }
    }
    return false;
}

void prnb_claim_unshare(prnb_claim_t *c)
{
    int n = atomic_load(&c->held);
    while (n > 0 && !atomic_compare_exchange_weak(&c->held, &n, n - 1)) {
    }
}

/**
 * @brief Whether @p inner is @p outer or a place below it, case folded.
 * @param outer a path
 * @param inner a path
 * @return true for one place or a place in it
 */
static bool within(const char *outer, const char *inner)
{
    const size_t n = strlen(outer);
    if (strlen(inner) < n) {
        return false;
    }
    for (size_t i = 0u; i < n; ++i) {
        if (tolower((unsigned char)outer[i])
            != tolower((unsigned char)inner[i])) {
            return false;
        }
    }
    return inner[n] == '\0' || inner[n] == '/' || n == 0u;
}

bool prnb_path_in_folder(const char *folder, const char *path, bool moves)
{
    if (folder == NULL || path == NULL) {
        return false;
    }
    return within(folder, path) || (moves && within(path, folder));
}

bool prnb_scan_due(atomic_bool *want, prnb_claim_t *c)
{
    if (!atomic_load(want) || !prnb_claim_take(c)) {
        return false;
    }
    /* A wish set from here on finds this read still ahead of it. */
    atomic_store(want, false);
    return true;
}

prnb_card_t prnb_recover(const char *id, const prnb_io_t *io,
                         uint16_t *version)
{
    char dst[PRNB_FILE_NAME_MAX], old[PRNB_FILE_NAME_MAX];
    char tmp[PRNB_FILE_NAME_MAX];
    if (!prnb_file_name(id, ".prn", dst, sizeof(dst))
        || !prnb_file_name(id, ".OLD", old, sizeof(old))
        || !prnb_file_name(id, ".NEW", tmp, sizeof(tmp))) {
        return PRNB_CARD_ERROR;
    }
    prnb_card_t c = io->card(io->ctx, dst, version);
    if (c == PRNB_CARD_NONE) {
        /* A cut between the move aside and the new file's rename: the
         * old file is the one the card had. */
        uint16_t v = 0u;
        const prnb_card_t o = io->card(io->ctx, old, &v);
        if (o != PRNB_CARD_NONE) {
            /* A backup stands: it gets its name back, or nothing is
             * written over it. */
            c = (o != PRNB_CARD_ERROR && io->rename(io->ctx, old, dst))
                    ? io->card(io->ctx, dst, version)
                    : PRNB_CARD_BACKUP;
        }
    }
    /* A `.NEW` a cut left is never a file of record. */
    io->remove(io->ctx, tmp);
    return c;
}

void prnb_apply(const uint8_t *b, const prnb_t *bl, const prnb_io_t *io,
                prnb_sum_t *sum)
{
    memset(sum, 0, sizeof(*sum));
    for (unsigned i = 0; i < bl->n && i < PRNB_FILES_MAX; ++i) {
        const prnb_file_t *f = &bl->f[i];
        uint16_t have = 0u;
        const prnb_card_t c = prnb_recover(f->id, io, &have);
        prnb_act_t a;
        switch (c) {
        case PRNB_CARD_NONE:
            a = write_one(b, f, false, io) ? PRNB_ACT_WRITTEN
                                           : PRNB_ACT_FAILED;
            break;
        case PRNB_CARD_VERSION:
            if (have < f->version) {
                a = write_one(b, f, true, io) ? PRNB_ACT_WRITTEN
                                              : PRNB_ACT_FAILED;
            } else {
                a = (have == f->version) ? PRNB_ACT_SAME : PRNB_ACT_NEWER;
                sum->card_ver[i] = have;
            }
            break;
        case PRNB_CARD_REFUSED:
            a = PRNB_ACT_REFUSED;
            break;
        case PRNB_CARD_BACKUP:
            a = PRNB_ACT_BACKUP;
            break;
        case PRNB_CARD_ERROR:
        default:
            a = PRNB_ACT_FAILED;
            break;
        }
        sum->act[i] = (uint8_t)a;
        if (a == PRNB_ACT_WRITTEN) {
            sum->written += 1u;
        } else if (a == PRNB_ACT_FAILED || a == PRNB_ACT_BACKUP) {
            sum->failed += 1u;
        } else {
            sum->kept += 1u;
        }
    }
}

bool prnb_sum_good(const prnb_sum_t *sum)
{
    for (unsigned i = 0; i < PRNB_FILES_MAX; ++i) {
        if (sum->act[i] == PRNB_ACT_REFUSED || sum->act[i] == PRNB_ACT_FAILED
            || sum->act[i] == PRNB_ACT_BACKUP) {
            return false;
        }
    }
    return true;
}

bool prnb_take(const uint8_t *b, size_t n, fw_version_t rel, fw_sig_t sig,
               prn_spec_t *scratch, const prnb_io_t *io, prnb_t *bl,
               prnb_res_t *res, prnb_sum_t *sum)
{
    memset(sum, 0, sizeof(*sum));
    if (sig != FW_SIG_OK) {
        memset(bl, 0, sizeof(*bl));
        memset(res, 0, sizeof(*res));
        res->err = (sig == FW_SIG_NONE) ? PRNB_E_UNSIGNED : PRNB_E_SIG;
        res->file = PRNB_FILES_MAX;
        return false;
    }
    if (!prnb_read(b, n, rel, scratch, bl, res)) {
        return false;
    }
    prnb_apply(b, bl, io, sum);
    return true;
}
