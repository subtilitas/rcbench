/**
 * @file
 * @brief The names of the files LOGS shows side by side.  See log_label.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_label.h"

#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "settings.h"
#include "ui_wrap.h"

/** @brief Bytes of a name at most: DUT NAME, a space and RUN NOTE. */
#define LABEL_SIZE (2u * LOG_INFO_TEXT_MAX + 1u)

/** @brief The kinds of a name, the one that says most first. */
typedef enum {
    KIND_DUT = 0, /**< DUT NAME and RUN NOTE */
    KIND_NOTE,    /**< RUN NOTE alone        */
    KIND_ID,      /**< the servo's id        */
    KINDS,        /**< their count           */
} kind_t;

/**
 * @brief Take whole letters off a text's end, and spaces, until it fits.
 * @param txt   The text, UTF-8.
 * @param cells The cells it may take.
 */
static void cut_end(char *txt, int cells)
{
    size_t n = strlen(txt);
    while (n > 0u && (gfx_text_cells(txt) > cells || txt[n - 1u] == ' ')) {
        do {
            --n;
        } while (n > 0u && ((unsigned char)txt[n] & 0xC0u) == 0x80u);
        txt[n] = '\0';
    }
}

/**
 * @brief A file's name of a kind, cut to the cells there are.
 * @param f     The file.
 * @param kind  The kind.
 * @param cells The cells.
 * @param out   Receives it, "" for a file without.
 */
static void of_kind(const log_label_file_t *f, kind_t kind, int cells,
                    char out[LABEL_SIZE])
{
    out[0] = '\0';
    if (f->name == NULL || f->name[0] == '\0' || f->info == NULL) {
        return;
    }
    if (kind == KIND_ID) {
        if (f->info->id[0] != '\0') {
            ui_name_cut(f->info->id, cells, out, LABEL_SIZE);
        }
        return;
    }
    const char *dut = f->info->dut, *note = f->info->note;
    if (note[0] == '\0'
        && strcmp(dut, settings_text_default(SET_TEXT_DUT_NAME)) == 0) {
        return;
    }
    if (kind == KIND_NOTE) {
        dut = "";
    }
    (void)snprintf(out, LABEL_SIZE, "%s%s%s", dut,
                   (dut[0] != '\0' && note[0] != '\0') ? " " : "", note);
    cut_end(out, cells);
}

/**
 * @brief Whether a kind tells a file from every other.
 * @param f     The files.
 * @param n     How many.
 * @param at    The file.
 * @param kind  The kind.
 * @param cells The cells.
 * @param out   Receives its name of the kind.
 * @return false for one another file has too, and for none
 */
static bool tells(const log_label_file_t *f, int n, int at, kind_t kind,
                  int cells, char out[LABEL_SIZE])
{
    of_kind(&f[at], kind, cells, out);
    for (int i = 0; i < n && out[0] != '\0'; ++i) {
        char other[LABEL_SIZE];
        of_kind(&f[i], kind, cells, other);
        if (i != at && strcmp(out, other) == 0) {
            return false;
        }
    }
    return out[0] != '\0';
}

bool log_label(const log_label_file_t *f, int n, int at, int cells, char *out,
               size_t size)
{
    for (int k = 0; k < (int)KINDS; ++k) {
        char text[LABEL_SIZE];
        if (tells(f, n, at, (kind_t)k, cells, text)) {
            (void)snprintf(out, size, "%s", text);
            return true;
        }
    }
    const char *name = f[at].name != NULL ? f[at].name : "";
    const char *slash = strrchr(name, '/');
    name = slash != NULL ? slash + 1 : name;
    size_t len = strlen(name);
    if (len > 4u && (strcmp(name + len - 4u, ".csv") == 0
                     || strcmp(name + len - 4u, ".CSV") == 0)) {
        len -= 4u;
    }
    char bare[96];
    (void)snprintf(bare, sizeof(bare), "%.*s", (int)len, name);
    ui_name_cut(bare, cells, out, size);
    return false;
}
