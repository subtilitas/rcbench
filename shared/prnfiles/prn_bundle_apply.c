/**
 * @file prn_bundle_apply.c
 * @brief The card files a bundle writes, and the job after the download
 *        (prn_bundle.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "prn_bundle.h"

#include <string.h>

/**
 * @brief Write one bundle file: `<id>.NEW`, then the rename over
 *        `<id>.prn`; a failed step removes `<id>.NEW`.
 * @param b  the bundle
 * @param f  the file
 * @param io the card
 * @return true when `<id>.prn` holds the file
 */
static bool write_one(const uint8_t *b, const prnb_file_t *f,
                      const prnb_io_t *io)
{
    char tmp[PRNB_FILE_NAME_MAX], dst[PRNB_FILE_NAME_MAX];
    if (!prnb_file_name(f->id, ".NEW", tmp, sizeof(tmp))
        || !prnb_file_name(f->id, ".prn", dst, sizeof(dst))) {
        return false;
    }
    if (io->write(io->ctx, tmp, b + f->off, f->len)
        && io->rename(io->ctx, tmp, dst)) {
        return true;
    }
    io->remove(io->ctx, tmp);
    return false;
}

void prnb_apply(const uint8_t *b, const prnb_t *bl, const prnb_io_t *io,
                prnb_sum_t *sum)
{
    memset(sum, 0, sizeof(*sum));
    for (unsigned i = 0; i < bl->n && i < PRNB_FILES_MAX; ++i) {
        const prnb_file_t *f = &bl->f[i];
        char name[PRNB_FILE_NAME_MAX];
        uint16_t have = 0u;
        prnb_card_t c = PRNB_CARD_ERROR;
        if (prnb_file_name(f->id, ".prn", name, sizeof(name))) {
            c = io->card(io->ctx, name, &have);
        }
        prnb_act_t a;
        switch (c) {
        case PRNB_CARD_NONE:
            a = write_one(b, f, io) ? PRNB_ACT_WRITTEN : PRNB_ACT_FAILED;
            break;
        case PRNB_CARD_VERSION:
            if (have < f->version) {
                a = write_one(b, f, io) ? PRNB_ACT_WRITTEN : PRNB_ACT_FAILED;
            } else {
                a = (have == f->version) ? PRNB_ACT_SAME : PRNB_ACT_NEWER;
                sum->card_ver[i] = have;
            }
            break;
        case PRNB_CARD_REFUSED:
            a = PRNB_ACT_REFUSED;
            break;
        case PRNB_CARD_ERROR:
        default:
            a = PRNB_ACT_FAILED;
            break;
        }
        sum->act[i] = (uint8_t)a;
        if (a == PRNB_ACT_WRITTEN) {
            sum->written += 1u;
        } else if (a == PRNB_ACT_FAILED) {
            sum->failed += 1u;
        } else {
            sum->kept += 1u;
        }
    }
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
