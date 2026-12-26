/**
 * @file nobodys_off.c
 * @brief See nobodys_off.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nobodys_off.h"

#include "run_span.h"
#include "rx_pass_map.h"
#include "ui_screen.h"
#include "ui_text.h"

static unsigned s_asked; /**< nobodys_t bits whose OFF has not read off */
static unsigned s_off;   /**< those that did since the last had none open */

bool nobodys_in_use(void)
{
    const rx_pass_feed_t *pass = rxp_ui_state();

    return run_span_on() || pass->enabled || pass->fed_may != 0u;
}

void nobodys_off_asked(nobodys_t which)
{
    if (s_asked == 0u) {
        s_off = 0u;
    }
    s_asked |= (unsigned)which;
}

void nobodys_reads_off(nobodys_t which)
{
    if ((s_asked & (unsigned)which) == 0u) {
        return;
    }
    s_asked &= ~(unsigned)which;
    s_off |= (unsigned)which;
    const ui_text_id_t line = s_off == (unsigned)NOBODYS_PDMINI
                                  ? TX_SUP_NOBODYS_OFF
                              : s_off == (unsigned)NOBODYS_PROG5V
                                  ? TX_P5_NOBODYS_OFF : TX_SUP_P5_NOBODYS_OFF;
    ui_router_set_notice(ui_tr(line));
}

void nobodys_off_forget(void)
{
    s_asked = 0u;
    s_off = 0u;
}
