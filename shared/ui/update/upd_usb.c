/**
 * @file upd_usb.c
 * @brief UPDATES' rows for the servo node and the angle node.  See
 *        upd_usb.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "upd_usb.h"

#include <string.h>

#include "ui_text.h"

/** @brief The rows' views, one instance per image. */
static upd_usb_view_t g_view[UPD_USB_COUNT];

void upd_usb_set(upd_usb_id_t id, const upd_usb_view_t *v)
{
    if (v == NULL || (unsigned)id >= (unsigned)UPD_USB_COUNT) {
        return;
    }
    g_view[id] = *v;
}

void upd_usb_reset(void)
{
    memset(g_view, 0, sizeof(g_view));
}

const upd_usb_view_t *upd_usb_view(upd_usb_id_t id)
{
    return &g_view[(unsigned)id < (unsigned)UPD_USB_COUNT ? id : 0];
}

unsigned upd_usb_shown(upd_usb_id_t *out)
{
    unsigned n = 0u;
    for (unsigned i = 0u; i < (unsigned)UPD_USB_COUNT; ++i) {
        if (g_view[i].bound) {
            if (out != NULL) {
                out[n] = (upd_usb_id_t)i;
            }
            ++n;
        }
    }
    return n;
}

const char *upd_usb_name(upd_usb_id_t id)
{
    if (id == UPD_USB_ANGLE) {
        return TR(UPD_USB_N_ANGLE);
    }
    return g_view[UPD_USB_SERVO].board == UPD_USB_BOARD_9X
               ? TR(UPD_USB_N_SERVO9) : TR(UPD_USB_N_SERVO);
}

void upd_usb_ver(upd_usb_id_t id, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return;
    }
    const upd_usb_view_t *v = upd_usb_view(id);
    if (!v->known || !fw_version_format(v->running, out, n)) {
        (void)strncpy(out, "-", n);
        out[n - 1u] = '\0';
    }
}

const char *upd_usb_tag(void)
{
    return TR(UPD_USB_TAG);
}

const char *upd_usb_where(void)
{
    return TR(UPD_USB_WHERE);
}
