/**
 * @file node_text.c
 * @brief The words of the display node's and the touch nodes' screens
 *        (node_text.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_text.h"

#include <stddef.h>

#include "rcnode.h"

/** @brief The texts, English then German; a German NULL shows the English. */
static const char *const k_text[NS_TX_COUNT][2] = {
/// @cond X_MACRO
#define UI_NODE_TEXT(id, en, de) [id] = { (en), (de) },
#include "node_text.def"
/// @endcond
};

const char *ns_text(uint8_t lang, int t)
{
    if (t < 0 || t >= NS_TX_COUNT) {
        return "";
    }
    const char *de = lang == RCNODE_LANG_DE ? k_text[t][1] : NULL;
    return de != NULL ? de : k_text[t][0];
}
