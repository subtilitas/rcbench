/**
 * @file
 * @brief The PLANE screen's controls for the M5Stack Dial: each with the
 *        words the screen draws on it.  See plane_int.h and ui_focus.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"
#include "plane_int.h"

#include <stdio.h>
#include <string.h>


/**
 * @brief A plane of the list.
 * @param row the row, from 0
 * @return its name; "" past the last
 */
static const char *row_label(int row)
{
    uint8_t n = 0u;
    const plane_entry_t *e = plane_ctl_planes(&n);
    return (row < (int)n) ? e[row].name : "";
}

/**
 * @brief A row of the list that covers the page.
 * @param row the row on the page shown, from 0
 * @param buf room for a formatted text
 * @param n its size, bytes
 * @return its text; "" past the last
 */
static const char *pop_label(int row, char *buf, size_t n)
{
    const int i = pl_v.pop_page * pl_pop_page() + row;
    switch ((plane_pop_t)pl_v.pop) {
    case PLANE_POP_PORTS:
        return (i == 0) ? TR(PL_NO_PORT)
                        : pl_port_text(plane_ctl_plane(), pl_pop_port(i), buf, n);
    case PLANE_POP_SERVOS: {
        uint8_t count = 0u;
        const char (*id)[SERVO_ID_SIZE] = plane_ctl_servos(&count, NULL);
        const int at = pl_servo_row(i);
        return (at == PL_ROW_NONE)  ? TR(PL_NO_SERVO)
               : (at == PL_ROW_NEW) ? TR(SVL_NEW_ID)
               : (at < (int)count)  ? id[at]
                                    : "";
    }
    default:
        return pl_target_row(i, buf, n);
    }
}

/**
 * @brief The words that need no argument, by plane_ctl_id_t.
 * @param id the control
 * @return its words in the language in force
 */
static const char *plain_label(plane_ctl_id_t id)
{
    static const struct {
        uint8_t      id;    /**< the control  */
        ui_text_id_t text;  /**< its words    */
    } k_text[] = {
        { PLANE_C_NEW, TX_PL_NEW },          { PLANE_C_PREV, TX_LOG_PREV },
        { PLANE_C_NEXT, TX_LOG_NEXT },       { PLANE_C_CANCEL, TX_EW_CANCEL },
        { PLANE_C_NAME, TX_PL_NAME },        { PLANE_C_TARGET, TX_PL_TARGET },
        { PLANE_C_RENAME, TX_PL_RENAME },    { PLANE_C_DELETE, TX_PL_DELETE },
        { PLANE_C_SURFACES, TX_PL_SURFACES }, { PLANE_C_SCAN, TX_PL_SCAN },
        { PLANE_C_SELECT, TX_PL_SELECT },    { PLANE_C_TYPE_ID, TX_PL_TYPE_ID },
        { PLANE_C_PORT, TX_PL_PORT },        { PLANE_C_ANGLES, TX_PL_ANGLES_ONE },
        { PLANE_C_POS_NAME, TX_PL_OWN_NAME },
        { PLANE_C_SCAN_END, TX_PL_SCAN_END }, { PLANE_C_SAVE, TX_SET_SAVE },
        { PLANE_C_DONE, TX_PL_DONE },        { PLANE_C_POP_PREV, TX_LOG_PREV },
        { PLANE_C_POP_NEXT, TX_LOG_NEXT },   { PLANE_C_POP_CLOSE, TX_EW_CANCEL },
    };
    for (size_t i = 0u; i < sizeof(k_text) / sizeof(k_text[0]); ++i) {
        if (k_text[i].id == (uint8_t)id) {
            return ui_tr(k_text[i].text);
        }
    }
    return "";
}

/**
 * @brief A control's words.
 * @param p the control
 * @param buf room for a formatted text
 * @param n its size, bytes
 * @return its words in the language in force
 */
static const char *label_of(const plane_part_t *p, char *buf, size_t n)
{
    const bool changed = pl_v.pop == (uint8_t)PLANE_POP_CHANGED;
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_ROW:
        return row_label(p->arg);
    case PLANE_C_TYPE:
        return pl_type_name((plane_type_t)p->arg);
    case PLANE_C_COUNT:
        return pl_ask_value((plane_ask_t)(p->arg / 8), (unsigned)p->arg % 8u,
                            buf, n);
    case PLANE_C_CREATE:
        return plane_ctl_fresh() ? TR(PL_CREATE) : TR(PL_DONE);
    case PLANE_C_DOT:
        return pl_pos_name(plane_ctl_plane(), (plane_key_t)p->arg, buf, n);
    case PLANE_C_NEXT_OPEN: {
        const plane_key_t next = pl_next_open(false);
        return (next == PLANE_K_NONE)
                   ? TR(PL_ALL_SET)
               : (next == pl_v.chosen)
                   ? TR(PL_ONLY_THIS)
                   : pl_pos_name(plane_ctl_plane(), next, buf, n);
    }
    case PLANE_C_GOAL:
        return pl_cell_text((plane_group_t)(p->arg / 8),
                            (plane_cell_t)(p->arg % 8), buf, n);
    case PLANE_C_POP_ROW:
        return pop_label(p->arg, buf, n);
    case PLANE_C_DISCARD:
        return changed ? TR(ED_READ_AGAIN)
               : (pl_v.pop == (uint8_t)PLANE_POP_UNSAVED) ? TR(PB_LEAVE_IT)
                                                          : TR(SET_DISCARD);
    case PLANE_C_KEEP:
        return changed ? TR(ED_OVERWRITE)
               : (pl_v.pop == (uint8_t)PLANE_POP_DELETE) ? TR(PL_DELETE)
               : (pl_v.pop == (uint8_t)PLANE_POP_LOSE)   ? TR(PL_LOSE_KEEP)
               : (pl_v.pop == (uint8_t)PLANE_POP_UNPLUG) ? TR(PL_UNPLUG_KEEP)
               : (pl_v.pop == (uint8_t)PLANE_POP_UNSAVED) ? TR(PB_SAVE_AGAIN)
                                                         : TR(SET_SAVE);
    case PLANE_C_STAY:
        return (changed || pl_v.pop == (uint8_t)PLANE_POP_LOSE
                || pl_v.pop == (uint8_t)PLANE_POP_DELETE
                || pl_v.pop == (uint8_t)PLANE_POP_UNPLUG)
                   ? TR(CANCEL) : TR(SET_STAY);
    default: {
        const char *t = plain_label((plane_ctl_id_t)p->id);
        return (t[0] != '\0') ? t : pb_label((plane_ctl_id_t)p->id, p->arg,
                                             buf, n);
    }
    }
}

bool plane_screen_focus(ui_focus_list_t *out)
{
    if (out == NULL || pl_v.pop == (uint8_t)PLANE_POP_KEYS || pl_v.press) {
        return false;
    }
    if (pl_v.pop == (uint8_t)PLANE_POP_PAD) {
        out->list = 0x504Bu;
        out->keypad = &pl_v.kp;
        return true;
    }
    out->list = 0x5000u + pl_v.page * 16u + pl_v.pop;
    plane_part_t all[PL_PARTS_MAX];
    const int n = pl_parts(all);
    for (int i = 0; i < n; ++i) {
        char buf[64];
        (void)ui_focus_add(out, all[i].r, label_of(&all[i], buf, sizeof(buf)));
    }
    return true;
}
