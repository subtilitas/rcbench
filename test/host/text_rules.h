/**
 * @file
 * @brief What every string of a text table keeps to: the conversions of a
 *        translation, and the letters of the text faces.  For the suites of
 *        ui_text.def (test_text.c) and of node_text.def (test_node_text.c).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef TEXT_RULES_H
#define TEXT_RULES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "gfx.h"
#include "greatest.h"

/**
 * @brief A format's conversions, as a string: what each one takes from the
 * argument list, in order.  Flags, widths and precisions written as digits
 * change how a value looks and not what is read, so they are left out; a
 * '*' reads an int, so it is kept.
 * @param fmt The format.  @param out Receives them, "d,s,".
 * @param n   Its size.
 */
static void conversions(const char *fmt, char *out, size_t n)
{
    size_t k = 0;
    out[0] = '\0';
    for (const char *p = fmt; *p != '\0'; ++p) {
        if (*p != '%') {
            continue;
        }
        ++p;
        if (*p == '%') {
            continue;
        }
        while (*p != '\0' && strchr("-+ #0", *p) != NULL) {
            ++p;
        }
        while (*p == '*' || (*p >= '0' && *p <= '9')) {
            if (*p == '*' && k + 1 < n) {
                out[k++] = '*';
            }
            ++p;
        }
        if (*p == '.') {
            ++p;
            while (*p == '*' || (*p >= '0' && *p <= '9')) {
                if (*p == '*' && k + 1 < n) {
                    out[k++] = '*';
                }
                ++p;
            }
        }
        while (*p != '\0' && strchr("hlLzjt", *p) != NULL) {
            if (k + 1 < n) {
                out[k++] = *p;
            }
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        if (k + 2 < n) {
            out[k++] = *p;
            out[k++] = ',';
        }
    }
    out[k] = '\0';
}

/**
 * @brief Fails the case when a translation converts other arguments than
 *        its English.
 * @param what The text's name.  @param en The English.
 * @param tr   The translation.
 */
static void same_conversions(const char *what, const char *en,
                             const char *tr)
{
    char a[96], b[96];
    conversions(en, a, sizeof(a));
    conversions(tr, b, sizeof(b));
    if (strcmp(a, b) != 0) {
        T_FAIL("%s: \"%s\" converts [%s], its translation \"%s\" [%s]",
               what, en, a, tr, b);
    }
}

/**
 * @brief Whether every code point of a string has a glyph of its own in a
 *        face: the block first..last or one of the extra letters (gfx.h).
 * A byte that starts no valid sequence decodes as '?' and draws as one;
 * it is refused here, as the text it stands in has no glyph.
 * @param f The face.
 * @param s The string, UTF-8.
 * @return True when the face holds every code point of @p s and @p s is
 *         valid UTF-8.
 */
static bool in_face(const gfx_font_t *f, const char *s)
{
    const char *p = s;
    for (;;) {
        const char *at = p;
        const uint32_t c = gfx_utf8_next(&p);
        if (c == 0u) {
            break;
        }
        if (c == (uint32_t)'?' && *at != '?') {
            return false;
        }
        bool held = c >= f->first && c <= f->last;
        for (int k = 0; !held && k < f->extra_count; ++k) {
            held = f->extra[k] == c;
        }
        if (!held) {
            return false;
        }
    }
    return true;
}

/** @brief The six text faces, which hold the same letters. */
static const gfx_font_t *const k_text_faces[] = {
    &gfx_font_6x12, &gfx_font_8x16, &gfx_font_10x20, &gfx_font_12x24,
    &gfx_font_16x28, &gfx_font_20x36,
};

/** @brief Whether every text face holds every code point of @p s. */
static bool in_text_faces(const char *s)
{
    for (size_t f = 0; f < sizeof(k_text_faces) / sizeof(k_text_faces[0]);
         ++f) {
        if (!in_face(k_text_faces[f], s)) {
            return false;
        }
    }
    return true;
}

#endif /* TEXT_RULES_H */
