/**
 * @file
 * @brief The words on the display node's and the touch nodes' screens, by
 *        language: the UI_NODE_TEXT() entries of node_text.def
 *        (shared/text).  The servo node's are nss_text()
 *        (node_srv_view.h), the round faces' dial_text().
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef NODE_TEXT_H
#define NODE_TEXT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The screens' words, NS_TX_<ID> for each UI_NODE_TEXT() entry. */
typedef enum {
/// @cond X_MACRO
#define UI_NODE_TEXT(id, en, de) id,
#include "node_text.def"
/// @endcond
    NS_TX_COUNT
} ns_text_t;

/**
 * @brief A text in @p lang.
 * @param lang RCNODE_LANG_*; another value is English.
 * @param t    ns_text_t.
 * @return The text, the English where the language has none; "" out of
 *         range.
 */
const char *ns_text(uint8_t lang, int t);

/**
 * @brief The setting that cannot be read.
 * @param lang   RCNODE_LANG_*.
 * @param unread nst_unread().
 * @return "SHUNT NOT READABLE" first, then "ADDRESS UNREADABLE", or their
 *         German; NULL for none.
 */
const char *ns_text_unread(uint8_t lang, unsigned unread);

#ifdef __cplusplus
}
#endif

#endif /* NODE_TEXT_H */
