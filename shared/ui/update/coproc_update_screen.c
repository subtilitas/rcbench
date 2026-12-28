/**
 * @file
 * @brief coproc_update_screen.h says what this screen is for.
 *
 * SPDX-License-Identifier: MIT
 */

#include "coproc_update_screen.h"
#include "coproc_update_screen_test.h"

#include <stdio.h>
#include <string.h>

#include "fw_version.h"
#include "iomcu_screen.h"
#include "link_pages_identity.h"
#include "link_update_host.h"
#include "link_version.h"
#include "supply_refusal.h"
#include "ui_cache.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_screen.h"
#include "upd_wiz_view.h"
#include "upd_wizard.h"

/*
 * The faces of the type scale the progress draws in:
 * CU_FONT_HEAD (20 x 36) for the title and the step, CU_FONT_BODY (12 x 24)
 * for every line read at a distance.
 */
/** @brief The title and the step: 20 x 36. */
#define CU_FONT_HEAD  (&gfx_font_20x36)
/** @brief The lines read at a distance: 12 x 24. */
#define CU_FONT_BODY  UI_FONT_BODY

/*
 * The progress, on the whole panel:
 * A 64px title bar; the step in CU_FONT_HEAD and the versions under it;
 * the bar 36px tall across the panel less 24px each side; the block count
 * under it; the three notes in CU_FONT_BODY, 28px apart.
 */
/** @brief The panel's width, px. */
#define W        UI_PANEL_W
/** @brief The progress's title bar's height, px. */
#define BAR_H    64
/** @brief The progress's left edge. */
#define COL_X    24
#define COL_W    (W - 2 * COL_X)    /**< 976px: 81 cells of CU_FONT_BODY */
#define PITCH    28                 /**< a CU_FONT_BODY line's pitch */
/** @brief The step's top. */
#define STEP_Y   (BAR_H + 20)
/** @brief The versions' top. */
#define FROM_Y   (STEP_Y + 48)
/** @brief The progress bar, 36px tall. */
#define PBAR     gfx_rect_make(COL_X, 180, COL_W, 36)
/** @brief The block count's top. */
#define COUNT_Y  228
/** @brief The first note's top. */
#define NOTE_Y   288

static struct {
    cu_version_t running;  /**< the version the IOmcu runs */
    cu_version_t carried;  /**< the version this panel carries */

    cu_step_t step;  /**< the step under way */
    uint16_t  block;  /**< the blocks committed */
    uint16_t  blocks;  /**< the blocks the update has */

    bool      opened;        /**< an offer opened UPDATES in this start   */
    ui_cache_t drawn;        /**< the static half                          */
} s;  /**< the progress's state */

void coproc_update_screen_invalidate(void) { ui_cache_forget(&s.drawn); }

/**
 * @brief The order of an rc: rc 1 to 255 by number, the final release (0)
 *        above them all.
 * @param rc the rc, 0 for the final release
 * @return the rank, 1 to 256
 */
static unsigned rc_rank(uint16_t rc)
{
    return rc == 0u ? (unsigned)FW_VERSION_RC_MAX + 1u : (unsigned)rc;
}

bool coproc_update_older(cu_version_t running, cu_version_t carried)
{
    if (carried.major != running.major) {
        return carried.major < running.major;
    }
    if (carried.minor != running.minor) {
        return carried.minor < running.minor;
    }
    if (carried.patch != running.patch) {
        return carried.patch < running.patch;
    }
    if (carried.rc == CU_RC_UNKNOWN || running.rc == CU_RC_UNKNOWN) {
        return false;
    }
    return rc_rank(carried.rc) < rc_rank(running.rc);
}

bool coproc_update_same_number(cu_version_t running, cu_version_t carried)
{
    return running.rc != CU_RC_UNKNOWN && carried.rc != CU_RC_UNKNOWN
           && running.major == carried.major
           && running.minor == carried.minor
           && running.patch == carried.patch && running.rc == carried.rc;
}

bool coproc_update_rc_served(uint16_t proto_major, uint16_t proto_minor)
{
    return proto_major == LINK_PROTOCOL_MAJOR
           && proto_minor >= LINK_MINOR_FW_RC;
}

cu_version_t coproc_update_running(uint16_t major, uint16_t minor,
                                   uint16_t patch, bool rc_read,
                                   uint16_t rc)
{
    return (cu_version_t){ major, minor, patch,
                           rc_read && rc <= FW_VERSION_RC_MAX
                               ? rc : (uint16_t)CU_RC_UNKNOWN };
}

void coproc_update_version_text(char *out, size_t n, cu_version_t v)
{
    if (v.rc == CU_RC_UNKNOWN) {
        /* The number alone, then "-rc?" where it fits. */
        if (fw_version_format((fw_version_t){ v.major, v.minor, v.patch, 0u },
                              out, n)) {
            const size_t k = strlen(out);
            if (k + sizeof("-rc?") <= n) {
                memcpy(out + k, "-rc?", sizeof("-rc?"));
            }
        }
        return;
    }
    (void)fw_version_format((fw_version_t){ v.major, v.minor, v.patch, v.rc },
                            out, n);
}

/** @brief Returns the screen to its initial state: the panel's start. */
static void reset(void)
{
    memset(&s, 0, sizeof(s));
}

void coproc_update_screen_versions(cu_version_t running,
                                   cu_version_t carried)
{
    s.running = running;
    s.carried = carried;
    ui_cache_forget(&s.drawn);
}

void coproc_update_screen_progress(cu_step_t step, uint16_t block,
                                   uint16_t blocks)
{
    if (step != s.step) {
        ui_cache_forget(&s.drawn);
    }
    s.step = step;
    s.block = (block > blocks) ? blocks : block;
    s.blocks = blocks;
}

bool coproc_update_opened(void) { return s.opened; }

/** @brief Enters the screen. */
static void enter(void)
{
    ui_cache_forget(&s.drawn);
}

/* ---------------------------------------------------------------- drawing */

/**
 * @brief Gives the progress view's text for a step.
 * @param step the step
 * @return the text, in the language showing; PREPARE's for an unknown step
 */
static const char *step_text(cu_step_t step)
{
    switch (step) {
    case CU_STEP_SEND:    return TR(CU_P_SEND);
    case CU_STEP_VERIFY:  return TR(CU_P_VERIFY);
    case CU_STEP_RESTART: return TR(CU_P_RESTART);
    case CU_STEP_BUY:     return TR(CU_P_BUY);
    case CU_STEP_PREPARE:
    default:              return TR(CU_P_PREPARE);
    }
}

/**
 * @brief The progress on the whole panel: the bar, the step and the notes
 *        once per framebuffer, the bar and the block count every frame.
 * @param c            Canvas, the whole panel.
 * @param buffer_index The framebuffer drawn into.
 */
static void render_progress(gfx_canvas_t *c, int buffer_index)
{
    const int lh = gfx_text_height(CU_FONT_BODY, 1);
    if (!ui_cache_holds(&s.drawn, buffer_index)) {
        gfx_clear(c, UI_BG);
        gfx_fill_rect(c, 0, 0, W, BAR_H, UI_ACCENT);
        const int hh = gfx_text_height(CU_FONT_HEAD, 1);
        gfx_text_in(c, gfx_rect_make(COL_X, (BAR_H - hh) / 2, COL_W, hh),
                    TR(CU_TITLE), CU_FONT_HEAD,
                    ui_fill_ink(UI_ACCENT), 1,
                    GFX_ALIGN_LEFT);
        gfx_text_in(c, gfx_rect_make(COL_X, STEP_Y, COL_W, hh),
                    step_text(s.step), CU_FONT_HEAD, UI_TEXT, 1,
                    GFX_ALIGN_LEFT);

        char run[20], car[20], line[112];
        coproc_update_version_text(run, sizeof(run), s.running);
        coproc_update_version_text(car, sizeof(car), s.carried);
        snprintf(line, sizeof(line), TR(CU_P_FROM_TO), run, car);
        gfx_text_in(c, gfx_rect_make(COL_X, FROM_Y, COL_W, lh), line,
                    CU_FONT_BODY, UI_TEXT_DIM, 1, GFX_ALIGN_LEFT);

        /* The notes, each as many lines as it takes at the pitch. */
        int y = NOTE_Y;
        y += PITCH * ui_text_wrap(c, gfx_rect_make(COL_X, y, COL_W, lh),
                                  PITCH, TR(CU_P_NOTE_OFF), CU_FONT_BODY,
                                  UI_TEXT);
        y += PITCH * ui_text_wrap(c, gfx_rect_make(COL_X, y, COL_W, lh),
                                  PITCH, TR(CU_P_NOTE_POWER), CU_FONT_BODY,
                                  UI_TEXT_DIM);
        (void)ui_text_wrap(c, gfx_rect_make(COL_X, y, COL_W, lh), PITCH,
                           TR(CU_P_NOTE_PANEL), CU_FONT_BODY, UI_TEXT_DIM);
        ui_cache_drew(&s.drawn, buffer_index, false);
    }

    /* The bar and its count every frame; the count is repainted on its
     * own background so a shorter number leaves no digits behind. */
    const float frac = (s.blocks == 0u) ? 0.0f
                                        : (float)s.block / (float)s.blocks;
    ui_bar(c, PBAR, frac, -1.0f, UI_ACCENT);
    gfx_fill_rect(c, COL_X, COUNT_Y, COL_W, lh, UI_BG);
    if (s.blocks != 0u) {
        char count[64];
        snprintf(count, sizeof(count), TR(CU_P_BLOCKS), (unsigned)s.block,
                 (unsigned)s.blocks,
                 (unsigned)((uint32_t)s.block * 100u / s.blocks));
        gfx_text_in(c, gfx_rect_make(COL_X, COUNT_Y, COL_W, lh), count,
                    CU_FONT_BODY, UI_TEXT, 1, GFX_ALIGN_LEFT);
    }
}

/**
 * @brief Draws the screen.
 * @param c the canvas
 * @param buffer_index the framebuffer drawn into; the mask has a bit for 0 to
 *                     7
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    /* A framebuffer index the mask has no bit for is redrawn whole. */
    const unsigned bit = (buffer_index >= 0 && buffer_index < 8)
                             ? 1u << buffer_index : 0u;
    render_progress(c, bit);
}

/* ----------------------------------------------------------- the driver */

cu_sec_t coproc_update_section(const cu_driver_t *d, const cu_feed_t *f,
                               bool unsafe)
{
    if (f == NULL || !f->have_image) {
        return CU_SEC_NO_IMAGE;
    }
    if (f->active || f->check == CU_CHECK_UPDATING
        || (d != NULL && d->starts_sent != f->starts_taken)) {
        return CU_SEC_BUSY;
    }
    if (!f->reachable) {
        return CU_SEC_NO_LINK;
    }
    switch (f->check) {
    case CU_CHECK_NONE:      return CU_SEC_UNKNOWN;
    case CU_CHECK_RUNNING:   return CU_SEC_CHECKING;
    case CU_CHECK_FAILED:    return CU_SEC_FAILED;
    case CU_CHECK_USB:       return CU_SEC_USB;
    case CU_CHECK_NO_BOARD:  return CU_SEC_NO_BOARD;
    case CU_CHECK_SAME:      return CU_SEC_SAME;
    case CU_CHECK_DIFFERENT:
    case CU_CHECK_RBMOD:     break;
    case CU_CHECK_UPDATING:
    default:                 return CU_SEC_BUSY;
    }
    if (unsafe) {
        return CU_SEC_UNSAFE;
    }
    if (f->radio_up) {
        return CU_SEC_RADIO;
    }
    if (f->installing) {
        return CU_SEC_INSTALL;
    }
    return CU_SEC_READY;
}

/**
 * @brief UPDATES' hold, completed: the progress, and the START it hands
 *        over.
 * @param d   What the driver keeps.
 * @param f   This frame's update.
 * @param out What this frame hands over.
 */
static void start_from_updates(cu_driver_t *d, const cu_feed_t *f,
                               cu_hand_t *out)
{
    coproc_update_screen_versions(f->running, f->carried);
    s.step = CU_STEP_PREPARE;
    s.block = 0u;
    s.blocks = 0u;
    ++d->starts_sent;
    ++out->starts;
    out->start_gen = upd_screen_coproc_gen();
    ui_router_goto(SCREEN_COPROC_UPDATE);
}

cu_wait_t coproc_update_wait(const cu_feed_t *f, bool unsafe)
{
    if (unsafe) {
        return CU_WAIT_UNSAFE;
    }
    if (f != NULL && f->radio_up) {
        return CU_WAIT_RADIO;
    }
    if (f != NULL && f->installing) {
        return CU_WAIT_INSTALL;
    }
    return CU_WAIT_NONE;
}

cu_step_t coproc_update_step_of(uint8_t phase)
{
    switch (phase) {
    case LINK_UPH_BEGIN:
    case LINK_UPH_SEND:
    case LINK_UPH_RESYNC:
    case LINK_UPH_FINISH:      return CU_STEP_SEND;
    case LINK_UPH_VERIFY:
    case LINK_UPH_ACTIVATE:    return CU_STEP_VERIFY;
    case LINK_UPH_RESTARTING:  return CU_STEP_RESTART;
    case LINK_UPH_BUY:
    case LINK_UPH_DONE:        return CU_STEP_BUY;
    case LINK_UPH_PREPARE:
    default:                   return CU_STEP_PREPARE;
    }
}

void coproc_update_why(uint8_t result, uint16_t error, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return;
    }
    ui_text_id_t id;
    switch (result) {
    case LINK_UPH_NO_ANSWER:      id = TX_CU_WHY_NO_ANSWER;   break;
    case LINK_UPH_BAD_DIGEST:     id = TX_CU_WHY_DIGEST;      break;
    case LINK_UPH_BUSY:           id = TX_CU_WHY_BUSY;        break;
    case LINK_UPH_RESTARTED_OUT:  id = TX_CU_WHY_RESTARTS;    break;
    case LINK_UPH_NOT_STARTED:    id = TX_CU_WHY_NOT_STARTED; break;
    case LINK_UPH_REFUSED:
    default:
        (void)snprintf(buf, n, TR(CU_WHY_REFUSED), (unsigned)error);
        return;
    }
    (void)snprintf(buf, n, "%s", ui_tr(id));
}

ui_text_id_t coproc_update_offer_text(cu_wait_t w)
{
    switch (w) {
    case CU_WAIT_UNSAFE:  return TX_ALERT_CU_OFFER_SAFE;
    case CU_WAIT_RADIO:   return TX_ALERT_CU_OFFER_WIFI;
    case CU_WAIT_INSTALL: return TX_ALERT_CU_OFFER_INSTALL;
    case CU_WAIT_NONE:
    default:              return TX_ALERT_CU_OFFER;
    }
}

/**
 * @brief The band line of an offer UPDATES has not shown: said once on the
 *        first frame with a band, and again when what the opening waits
 *        for changes to another reason.  While an update run waits to open
 *        UPDATES the line is the run's: the offer's counts as said.
 * @param d      What the driver keeps.
 * @param f      This frame's update.
 * @param unsafe ARMED, an arm waiting, or the supply's output on or coming.
 */
static void say_offer(cu_driver_t *d, const cu_feed_t *f, bool unsafe)
{
    if (!f->offered || f->offer_gen == d->shown_gen
        || !ui_router_stop_live()) {
        return;
    }
    const cu_wait_t w = coproc_update_wait(f, unsafe);
    const bool fresh = f->offer_gen != d->said_gen;
    if (fresh || (w != CU_WAIT_NONE && (uint8_t)w != d->said_wait)) {
        if (!f->run_waits) {
            /* The rbmod image's offer names the image to install, whatever
             * the opening waits for: the IOMCU step says that. */
            ui_router_set_alert(ui_tr(f->check == CU_CHECK_RBMOD
                                          ? TX_ALERT_CU_RBMOD
                                          : coproc_update_offer_text(w)));
        }
        d->said_gen  = f->offer_gen;
        d->said_wait = (uint8_t)w;
    }
}

/**
 * @brief UPDATES shows the offer @p gen: it counts as shown, a skipped
 *        IOmcu step comes back for it, and a hold under way on that step
 *        ends unfired, as its versions may have changed.
 * @param d   What the driver keeps.
 * @param gen The offer's offer_gen.
 */
static void show_offer(cu_driver_t *d, uint32_t gen)
{
    d->shown_gen = gen;
    upd_wiz_unskip(UPD_WIZ_IOMCU);
    upd_wiz_drop_step(UPD_WIZ_IOMCU);
}

void coproc_update_drive(cu_driver_t *d, const cu_feed_t *f, bool unsafe,
                         cu_hand_t *out)
{
    if (out != NULL) {
        out->starts = 0u;
        out->start_gen = 0u;
        out->decline = false;
    }
    if (d == NULL || f == NULL || out == NULL) {
        return;
    }
    /* UPDATES' hold first.  The section is read again here, a frame after
     * the hold completed, and a hold the state no longer allows starts
     * nothing.  Nor does one pressed on an offer replaced since: the
     * operator held for the offer then on screen (the generic image's,
     * say), and the new one (the rbmod image's) shows below for a hold of
     * its own. */
    if (upd_screen_take_coproc()
        && upd_screen_coproc_gen() == f->offer_gen
        && coproc_update_section(d, f, unsafe) == CU_SEC_READY
        && ui_router_current() == SCREEN_UPDATES) {
        start_from_updates(d, f, out);
    }

    /* SKIP THIS STEP and the home tag that left UPDATES, wherever the
     * router is now: each declines the offer UPDATES showed, and one given
     * for an offer replaced since declines nothing. */
    const bool skip = upd_screen_take_skip_coproc();
    const bool left = upd_screen_take_left_cu();
    if ((skip || left) && f->offered && f->offer_gen == d->shown_gen) {
        out->decline = true;
    }

    /* What UPDATES' IOmcu step shows, after this frame's START is
     * counted. */
    const upd_cu_view_t sec = {
        .sec        = coproc_update_section(d, f, unsafe),
        .known      = f->have_image && f->reachable
                      && f->check != CU_CHECK_NONE,
        .have_image = f->have_image,
        .running    = f->running,
        .carried    = f->carried,
        .rbmod      = f->check == CU_CHECK_RBMOD,
        .offer_gen  = f->offer_gen,
    };
    upd_screen_set_coproc(&sec);

    if (f->active) {
        coproc_update_screen_progress(f->step, f->block, f->blocks);
        if (ui_router_current() != SCREEN_COPROC_UPDATE) {
            /* IOMCU's hold; UPDATES' opened it itself. */
            (void)ui_router_goto_after(SCREEN_COPROC_UPDATE,
                                       iomcu_screen_held());
        }
        return;
    }

    if (ui_router_current() == SCREEN_COPROC_UPDATE) {
        /* Ended, or the START was spent on an offer that had gone.  A
         * snapshot that shows the START taken a moment before it shows
         * the update active lands here too, and the progress the next
         * frame opens again returns to UPDATES as well.  At once, a
         * contact on the glass or not: this screen has no STOP, UPDATES
         * has. */
        if (f->starts_taken == d->starts_sent) {
            ui_router_goto(SCREEN_UPDATES);
        }
        return;
    }

    if (!f->offered || f->offer_gen == d->shown_gen) {
        return;
    }
    if (ui_router_current() == SCREEN_UPDATES) {
        /* UPDATES shows it already: its IOmcu step is the question. */
        show_offer(d, f->offer_gen);
        return;
    }
    say_offer(d, f, unsafe);
    if (!f->run_waits && coproc_update_wait(f, unsafe) == CU_WAIT_NONE
        && ui_router_current() == SCREEN_OVERVIEW
        && ui_router_goto_self(SCREEN_UPDATES, UI_SELF_OFFER)) {
        show_offer(d, f->offer_gen);
        s.opened = true;
    }
}

/** @brief The screen's table: the progress takes no touch and has no
 *         band, so no home tag either. */
static const ui_screen_t k_screen = {
    .title  = "UPDATE",
    .reset  = reset,
    .enter  = enter,
    .render = render,
    .invalidate = coproc_update_screen_invalidate,
    .la_ok = true,
};

const ui_screen_t *coproc_update_screen(void) { return &k_screen; }

/* UPDATES' IOmcu step and SINGLE UPDATES' IOmcu section say its state. */
void upd_cu_text(const upd_cu_view_t *v, const char **line,
                 gfx_color_t *col)
{
    *col = UI_WARN;
    switch (v->sec) {
    case CU_SEC_NO_IMAGE: *line = TR(UPD_CU_NO_IMAGE); *col = UI_TEXT_DIM;
                          break;
    case CU_SEC_BUSY:     *line = TR(UPD_WAIT_COPROC);  break;
    case CU_SEC_NO_LINK:  *line = TR(UPD_CU_NO_LINK);   break;
    case CU_SEC_UNKNOWN:  *line = TR(UPD_CU_UNKNOWN); *col = UI_TEXT; break;
    case CU_SEC_CHECKING: *line = TR(UPD_CU_CHECKING); *col = UI_TEXT; break;
    case CU_SEC_FAILED:   *line = TR(UPD_CU_FAILED);    break;
    case CU_SEC_USB:      *line = TR(UPD_CU_USB);       break;
    case CU_SEC_NO_BOARD: *line = TR(UPD_CU_NO_BOARD); *col = UI_TEXT_DIM;
                          break;
    case CU_SEC_SAME:     *line = TR(UPD_CU_SAME); *col = UI_TEXT_DIM; break;
    case CU_SEC_UNSAFE:   *line = supply_refusal_gate(SUPPLY_GATE_IOMCU);
                          break;
    case CU_SEC_RADIO:    *line = TR(UPD_CU_RADIO);     break;
    case CU_SEC_INSTALL:  *line = TR(UPD_CU_INSTALL);   break;
    case CU_SEC_READY:
    default:
        if (v->rbmod) {
            /* The generic image on the carrier: the reason first. */
            *line = TR(UPD_CU_RBMOD);
            break;
        }
        /* An older image in the warning colour, the same number of
         * another build plainly, else what the update does to the
         * bench. */
        if (coproc_update_older(v->running, v->carried)) {
            *line = TR(CU_Q_OLDER);
        } else if (coproc_update_same_number(v->running, v->carried)) {
            *line = TR(CU_Q_SAME);
            *col = UI_TEXT_DIM;
        } else {
            *line = TR(CU_Q_WHAT);
            *col = UI_TEXT_DIM;
        }
        break;
    }
}
