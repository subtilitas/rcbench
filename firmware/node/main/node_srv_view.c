/**
 * @file node_srv_view.c
 * @brief The servo node's screen without hardware: model, traces, layout
 *        and texts (node_srv_view.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_view.h"

#include <stdio.h>
#include <string.h>

#include "link_pages.h"
#include "node_srv_poll.h"
#include "node_srv_rail.h"
#include "rcnode.h"

_Static_assert(NSB_OUTS <= 2u * LINK_SX_PER_PAGE,
               "SENSE_WIN_A and SENSE_WIN_B carry every output's window");

void node_srv_rc_text(char *out, size_t n, uint16_t rc)
{
    if (out == NULL || n == 0u) {
        return;
    }
    if (rc == 0u) {
        out[0] = '\0';
    } else if (rc == NODE_SRV_RC_UNKNOWN) {
        (void)snprintf(out, n, "-rc?");
    } else {
        (void)snprintf(out, n, "-rc%u", (unsigned)rc);
    }
}

/** @brief The words, English then German. */
static const char *const k_text[NSS_T_COUNT][2] = {
    [NSS_T_TITLE]       = { "REMOTE SERVO", "REMOTE SERVO" },
    [NSS_T_LINKED]      = { "LINKED", "VERBUNDEN" },
    [NSS_T_STANDALONE]  = { "STANDALONE", "STANDALONE" },
    [NSS_T_PANEL_LOST]  = { "PANEL LOST", "PANEL WEG" },
    [NSS_T_STOP]        = { "STOP", "STOP" },
    [NSS_T_IOMCU_LOST]  = { "IOMCU LOST", "IOMCU WEG" },
    [NSS_T_SAFE]        = { "SAFE", "SAFE" },
    [NSS_T_ARMED]       = { "ARMED", "ARMED" },
    [NSS_T_FAILSAFE]    = { "FAILSAFE", "FAILSAFE" },
    [NSS_T_NO_OUTPUT]   = { "NO ACTIVE OUTPUT", "KEIN AKTIVER AUSGANG" },
    [NSS_T_WAIT]        = { "WAITING FOR THE IOMCU", "WARTE AUF DEN IOMCU" },
    [NSS_T_LOST_AREA]   = { "IOMCU LOST: NO READINGS", "IOMCU VERLOREN: KEINE WERTE" },
    [NSS_T_PWR_OFF]     = { "PWR OFF", "PORT AUS" },
    [NSS_T_PWR_OFF_SHORT] = { "OFF", "AUS" },
    [NSS_T_PROG]        = { "PROGRAMMING PORT", "PROGRAMMIERPORT" },
    [NSS_T_SKIPPED]     = { "SKIPPED", "FEHLEN" },
    [NSS_T_RX_LOST]     = { "RX LOST", "RX WEG" },
    [NSS_T_RESET_PEAKS] = { "RESET PEAKS", "SPITZENWERTE ZURÜCKSETZEN" },
    [NSS_T_PASS]        = { "PASS-THROUGH", "PASS-THROUGH" },
    [NSS_T_BENCH]       = { "BENCH", "BENCH" },
    [NSS_T_PULSE_IN]    = { "PULSE IN", "PULS EIN" },
    [NSS_T_PULSE_OUT]   = { "PULSE OUT", "PULS AUS" },
    [NSS_T_FRAME_RATE]  = { "FRAME RATE", "PULSRATE" },
    [NSS_T_MISSED]      = { "MISSED", "VERPASST" },
    [NSS_T_CURRENT]     = { "CURRENT", "STROM" },
    [NSS_T_PEAK]        = { "PEAK", "SPITZE" },
    [NSS_T_VOLTAGE]     = { "VOLTAGE", "SPANNUNG" },
    [NSS_T_PORT]        = { "PORT POWER", "PORT-VERSORGUNG" },
    [NSS_T_ON]          = { "ON", "EIN" },
    [NSS_T_OFF]         = { "OFF", "AUS" },
    [NSS_T_THROTTLE]    = { "THROTTLE", "GAS" },
    [NSS_T_SPEED]       = { "SPEED", "DREHZAHL" },
    [NSS_T_RAIL_ON]     = { "HOLD 2s: RAIL ON", "2s: SCHIENE EIN" },
    [NSS_T_RAIL_OFF]    = { "RAIL OFF", "SCHIENE AUS" },
    [NSS_T_PORT_ON]     = { "HOLD 2s: PORT ON", "2s: PORT EIN" },
    [NSS_T_PORT_OFF]    = { "PORT OFF", "PORT AUS" },
    [NSS_T_NO_SWITCH]   = { "NO PORT SWITCH", "KEIN PORTSCHALTER" },
    [NSS_T_R_OFF]       = { "RAIL OFF", "SCHIENE AUS" },
    [NSS_T_R_STARTING]  = { "RAIL STARTING", "SCHIENE STARTET" },
    [NSS_T_R_ON]        = { "RAIL ON", "SCHIENE EIN" },
    [NSS_T_R_FAULT]     = { "RAIL FAULT", "SCHIENE FEHLER" },
    [NSS_T_PD_OFF]      = { "PD MINI OFF", "PD MINI AUS" },
    [NSS_T_RAIL]        = { "RAIL", "SCHIENE" },
    [NSS_T_ASK_TITLE]   = { "ARM REQUEST", "ARM-ANFRAGE" },
    [NSS_T_ASK_FROM]    = { "FROM", "VON" },
    [NSS_T_ASK_ALL]     = { "ARMS EVERY OUTPUT", "ALLE AUSGÄNGE SCHARF" },
    [NSS_T_ASK_THR]     = { "ARMS THE MOTOR OUTPUTS", "MOTORAUSGÄNGE SCHARF" },
    [NSS_T_ASK_SURF]    = { "ARMS THE SERVO OUTPUTS", "SERVOAUSGÄNGE SCHARF" },
    [NSS_T_ASK_BOTH]    = { "ARMS MOTOR AND SERVO OUTPUTS", "MOTOR- UND SERVOAUSGÄNGE SCHARF" },
    [NSS_T_ASK_HOLD]    = { "HOLD 2s: ARM", "2s HALTEN: ARM" },
    [NSS_T_ASK_CANCEL]  = { "LET GO: CANCEL", "LOSLASSEN: ABBRUCH" },
    [NSS_T_ACC_TITLE]   = { "ACCEPT THIS PANEL", "PANEL ANNEHMEN" },
    [NSS_T_ACC_WHAT]    = { "ARMS NOTHING", "SCHALTET NICHTS SCHARF" },
    [NSS_T_ACC_HOLD]    = { "HOLD 2s: ACCEPT", "2s HALTEN: ANNEHMEN" },
    [NSS_T_BONDED]      = { "BONDED", "BONDED" },
    [NSS_T_APP_LINK]    = { "APP LINK", "APP LINK" },
    [NSS_T_ASK_BONDED]  = { "BONDED PANEL", "PANEL MIT BOND" },
    [NSS_T_ASK_OPEN]    = { "UNBONDED CENTRAL", "GERÄT OHNE BOND" },
    [NSS_T_B_TITLE]     = { "BOND", "BOND" },
    [NSS_T_B_BONDS]     = { "PANEL BONDS", "BONDS" },
    [NSS_T_B_LINK]      = { "THIS LINK", "DIESER LINK" },
    [NSS_T_B_NONE]      = { "NONE", "KEINER" },
    [NSS_T_B_OPEN]      = { "UNBONDED", "OHNE BOND" },
    [NSS_T_B_APP]       = { "APP MODE", "APP MODE" },
    [NSS_T_B_APP_ON]    = { "ON: APP ARMS WITH THE CARD", "EIN: APP ARMT MIT DER KARTE" },
    [NSS_T_B_APP_OFF]   = { "OFF: APP READS AND STOPS", "AUS: APP LIEST UND STOPPT" },
    [NSS_T_B_PAIR]      = { "PAIR", "KOPPELN" },
    [NSS_T_B_FORGET]    = { "FORGET ALL", "ALLE LÖSCHEN" },
    [NSS_T_B_SW_OFF]    = { "SWITCH APP MODE OFF", "APP MODE AUSSCHALTEN" },
    [NSS_T_B_SW_ON]     = { "SWITCH APP MODE ON", "APP MODE EINSCHALTEN" },
    [NSS_T_B_HOLD]      = { "HOLD 2s", "2s HALTEN" },
    [NSS_T_B_WINDOW]    = { "PAIRING OPEN: PAIR NODE ON THE PANEL", "KOPPELN OFFEN: AM PANEL MODUL KOPPELN" },
    [NSS_T_B_SAME_Q]    = { "SAME NUMBER ON THE PANEL?", "GLEICHE ZAHL AM PANEL?" },
    [NSS_T_B_SAME]      = { "SAME NUMBER", "GLEICHE ZAHL" },
    [NSS_T_B_NO]        = { "NO", "NEIN" },
    [NSS_T_B_WAIT]      = { "CONFIRMED: WAITING FOR THE PANEL", "BESTÄTIGT: WARTE AUF DAS PANEL" },
    [NSS_T_B_PAIRED]    = { "PAIRED", "GEKOPPELT" },
    [NSS_T_B_FAILED]    = { "PAIRING FAILED", "KOPPELN FEHLGESCHLAGEN" },
    [NSS_T_B_FULL]      = { "BONDS FULL: FORGET ALL FIRST", "BONDS VOLL: ERST ALLE LÖSCHEN" },
    [NSS_T_MENU]        = { "MENU", "MENÜ" },
    [NSS_T_BACK]        = { "BACK", "ZURÜCK" },
    [NSS_T_M_INFO]      = { "NODE INFO", "MODUL-INFO" },
    [NSS_T_M_LANG]      = { "LANGUAGE", "SPRACHE" },
    [NSS_T_M_BRIGHT]    = { "BRIGHTNESS", "HELLIGKEIT" },
    [NSS_T_M_RESTART]   = { "RESTART", "NEUSTART" },
    [NSS_T_M_NO_RESTART] = { "SAFE, ALL OFF FIRST", "ERST SAFE, ALLES AUS" },
    [NSS_T_L_PANEL]     = { "FROM THE PANEL", "VOM PANEL" },
    [NSS_T_L_EN]        = { "ENGLISH", "ENGLISH" },
    [NSS_T_L_DE]        = { "DEUTSCH", "DEUTSCH" },
    [NSS_T_L_NOW_DE]    = { "THE PANEL'S LANGUAGE: DEUTSCH", "SPRACHE DES PANELS: DEUTSCH" },
    [NSS_T_L_NOW_EN]    = { "THE PANEL'S LANGUAGE: ENGLISH", "SPRACHE DES PANELS: ENGLISH" },
    [NSS_T_L_NO_PANEL]  = { "NO PANEL LINKED: ENGLISH", "KEIN PANEL VERBUNDEN: ENGLISH" },
    [NSS_T_I_NAME]      = { "NAME", "NAME" },
    [NSS_T_I_FW]        = { "FIRMWARE", "FIRMWARE" },
    [NSS_T_I_BOARD]     = { "BOARD", "BOARD" },
    [NSS_T_I_ADDR]      = { "ADDRESS", "ADRESSE" },
    [NSS_T_I_IOMCU]     = { "IOMCU", "IOMCU" },
    [NSS_T_I_LINK]      = { "LINK", "VERBINDUNG" },
    [NSS_T_I_PROTO]     = { "PROTOCOL", "PROTOKOLL" },
    [NSS_T_I_NONE]      = { "NOT KNOWN", "UNBEKANNT" },
    [NSS_T_I_HB]        = { "IOMCU HEARTBEAT", "IOMCU-HEARTBEAT" },
    [NSS_T_I_HB_SEEN]   = { "SEEN", "ERKANNT" },
    [NSS_T_I_HB_NOT]    = { "NOT SEEN", "NICHT ERKANNT" },
    [NSS_T_I_HB_NONE]   = { "---", "---" },
    [NSS_T_B_ALL_OFF]   = { "ALL OFF", "ALLES AUS" },
    [NSS_T_RUN_TITLE]   = { "ARM FOR ONE RUN", "ARM FÜR EINEN LAUF" },
    [NSS_T_ROLE]        = { "SERVO NODE", "SERVO-MODUL" },
};

const char *nss_text(int id, uint8_t lang)
{
    if (id < 0 || id >= (int)NSS_T_COUNT) {
        return "";
    }
    return k_text[id][lang == RCNODE_LANG_DE ? 1 : 0];
}

/* ------------------------------------------------------------ the traces */

void nss_trace_init(nss_trace_t *t)
{
    memset(t, 0, sizeof *t);
}

void nss_trace_reset_peaks(nss_trace_t *t)
{
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        t->peak[k] = 0;
    }
    t->skipped = 0u;
}

/**
 * @brief Output @p k's entry register @p r on the sense windows.
 * @param v The view.  @param k The output.  @param r LINK_SX_E_*.
 * @return The register.
 */
static uint16_t sx(const node_srv_view_t *v, unsigned k, unsigned r)
{
    const uint16_t *page = k < LINK_SX_PER_PAGE ? v->win_a : v->win_b;
    return page[LINK_SX_E(k % LINK_SX_PER_PAGE, r)];
}

bool nss_trace_take(nss_trace_t *t, const node_srv_view_t *v)
{
    if (t->id_gen != v->id_gen) {
        /* A new IDENTITY: the IOmcu's window numbers start again. */
        nss_trace_init(t);
        t->id_gen = v->id_gen;
    }
    if ((v->win_a[LINK_SX_FLAGS] & LINK_SX_HAVE) == 0u) {
        return false;
    }
    const uint16_t win = v->win_a[LINK_SX_WINDOW];
    if (t->seen && win == t->win) {
        return false;
    }
    /* Windows the poll did not read between two that it did: counted, and
     * the trace holds this sample across them, so it keeps its 10s. */
    unsigned fill = 1u;
    if (t->seen) {
        const uint16_t gap = (uint16_t)(win - t->win);
        fill = gap > NSS_TRACE_N ? NSS_TRACE_N : gap;
        t->skipped += gap > 1u ? (uint32_t)(gap - 1u) : 0u;
    }
    t->seen = true;
    t->win = win;
    for (unsigned f = 1u; f < fill; ++f) {
        for (unsigned k = 0; k < NSB_OUTS; ++k) {
            const bool cur = (sx(v, k, LINK_SX_E_FLAGS) & LINK_SX_E_CURRENT) != 0u;
            t->ma[k][t->head] = cur ? (int16_t)sx(v, k, LINK_SX_E_MEAN_MA) : 0;
        }
        t->head = (uint16_t)((t->head + 1u) % NSS_TRACE_N);
        if (t->count < NSS_TRACE_N) {
            ++t->count;
        }
    }
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        const bool cur = (sx(v, k, LINK_SX_E_FLAGS) & LINK_SX_E_CURRENT) != 0u;
        const int16_t mean = cur ? (int16_t)sx(v, k, LINK_SX_E_MEAN_MA) : 0;
        t->ma[k][t->head] = mean;
        if (cur) {
            const int32_t hi = (int16_t)sx(v, k, LINK_SX_E_MAX_MA);
            if (hi > t->peak[k]) {
                t->peak[k] = hi;
            }
        }
    }
    t->head = (uint16_t)((t->head + 1u) % NSS_TRACE_N);
    if (t->count < NSS_TRACE_N) {
        ++t->count;
    }
    return true;
}

int32_t nss_trace_at(const nss_trace_t *t, unsigned k, unsigned i)
{
    if (k >= NSB_OUTS || i >= t->count) {
        return 0;
    }
    const unsigned first = (t->head + NSS_TRACE_N - t->count) % NSS_TRACE_N;
    return t->ma[k][(first + i) % NSS_TRACE_N];
}

/* ------------------------------------------------------------- the model */

/**
 * @brief The band's word for the link.
 * @param v The view.
 * @return nss_link_t.
 */
static uint8_t link_of(const node_srv_view_t *v)
{
    if (v->pol.iomcu_lost) {
        return NSS_LINK_IOMCU_LOST;
    }
    switch (v->pol.panel) {
    case NODE_SRV_LINKED:     return NSS_LINK_LINKED;
    case NODE_SRV_PANEL_LOST: return NSS_LINK_PANEL_LOST;
    case NODE_SRV_STOPPED:    return NSS_LINK_STOP;
    default:                  return NSS_LINK_STANDALONE;
    }
}

/**
 * @brief The state pill.
 * @param v The view.
 * @return nss_pill_t.
 */
static uint8_t pill_of(const node_srv_view_t *v)
{
    const uint16_t st = v->linked ? v->status[LINK_ST_STATE] : (uint16_t)LINK_STATE_IDLE;
    if (v->pol.arm == NODE_SRV_ARMED || st == (uint16_t)LINK_STATE_ARMED) {
        return NSS_PILL_ARMED;
    }
    return st == (uint16_t)LINK_STATE_FAILSAFE ? NSS_PILL_FAILSAFE : NSS_PILL_SAFE;
}

/**
 * @brief One active channel.
 * @param c    Receives it.
 * @param v    The view.
 * @param t    The peaks.
 * @param k    The output.
 * @param src  nss_src_t.
 * @param o    Its slot.
 * @param armed The pill reads ARMED.
 */
static void chan_of(nss_chan_t *c, const node_srv_view_t *v,
                    const nss_trace_t *t, unsigned k, uint8_t src,
                    const nsb_out_t *o, bool armed)
{
    memset(c, 0, sizeof *c);
    const uint16_t bit = (uint16_t)(1u << k);
    const bool pass = node_srv_view_pass(v);
    const uint16_t fl = sx(v, k, LINK_SX_E_FLAGS);
    c->k = (uint8_t)k;
    c->src = src;
    c->gpio = nsb_pin(v->board, k);
    c->pwr_off = (v->power[LINK_PW_PORT_ON] & bit) == 0u;
    c->sw = (v->power[LINK_PW_FITTED] & bit) != 0u;
    c->want = (v->power[LINK_PW_PORT_WANT] & bit) != 0u;
    c->rx_lost = src == NSS_SRC_PASS && (v->pass[LINK_PA_LOST] & bit) != 0u;
    c->have_i = (fl & LINK_SX_E_CURRENT) != 0u;
    c->have_v = (fl & LINK_SX_E_VOLTAGE) != 0u;
    c->ma = c->have_i ? (int16_t)sx(v, k, LINK_SX_E_MEAN_MA) : 0;
    c->mv = c->have_v ? sx(v, k, LINK_SX_E_MEAN_MV) : 0u;
    c->peak_ma = t->peak[k];
    if (pass) {
        c->out_us = v->pass[LINK_PA_OUT_US(k)];
        c->in_us = v->pass[LINK_PA_IN_US(k)];
        c->period_us = v->pass_stat[LINK_PT_PERIOD0 + k];
        c->missed = v->pass_stat[LINK_PT_MISSED0 + k];
    } else if (armed) {
        c->out_us = nsb_pulse_us(o, v->channels, v->chan_cfg);
    }
    if (src == NSS_SRC_THROTTLE) {
        (void)nsb_proto(o, c->proto, sizeof c->proto);
        const unsigned thr = v->throttle > LINK_THROTTLE_MAX ? LINK_THROTTLE_MAX
                                                             : v->throttle;
        c->thr_pct = (uint8_t)((thr * 100u + LINK_THROTTLE_MAX / 2u) / LINK_THROTTLE_MAX);
        c->rpm_ok = (v->bench[LINK_BN_FLAGS] & LINK_BN_RPM_OK) != 0u;
        c->rpm = v->bench[LINK_BN_RPM];
    }
}

/**
 * @brief RAIL OFF is offered: RAIL reads 1, a RAIL ON is under way, or the
 *        PD mini the screen switched on is on.
 * @param v The view.
 * @return true when the rail is on or asked.
 */
static bool rail_asked_of(const node_srv_view_t *v)
{
    return v->power[LINK_PW_RAIL] != 0u || v->pw_rail_busy
           || (v->pw_sup_mine
               && (v->supply[LINK_SP_OUTPUT] != 0u
                   || (v->supply[LINK_SP_FLAGS] & LINK_SP_ON) != 0u));
}

/**
 * @brief Whether POWER's PORT_ON has a port on.
 * @param v The view.
 * @return true when one is.
 */
static bool ports_on_of(const node_srv_view_t *v)
{
    return (v->power[LINK_PW_PORT_ON] & LINK_PW_PORT_ALL) != 0u;
}

/**
 * @brief Why the tile area holds no tile.
 * @param v The view.
 * @return nss_data_t.
 */
static uint8_t data_of(const node_srv_view_t *v)
{
    return v->pol.iomcu_lost ? NSS_DATA_LOST
           : !v->linked || (v->read_rows & v->need_rows) != v->need_rows ? NSS_DATA_WAIT
                                                                        : NSS_DATA_OK;
}

nss_rs_t nss_restart_check(const node_srv_view_t *v)
{
    if (pill_of(v) != NSS_PILL_SAFE) {
        return NSS_RS_NOT_SAFE;
    }
    if (data_of(v) != NSS_DATA_OK) {
        return NSS_RS_DATA;
    }
    if (nsr_state(v) != NSR_OFF || rail_asked_of(v)) {
        return NSS_RS_RAIL;
    }
    if (ports_on_of(v)) {
        return NSS_RS_PORT;
    }
    return v->ask.open ? NSS_RS_CARD : NSS_RS_OK;
}

const char *nss_restart_why(nss_rs_t r)
{
    static const char *const k_why[] = {
        [NSS_RS_OK] = "ok", [NSS_RS_NOT_SAFE] = "not SAFE",
        [NSS_RS_DATA] = "the IOmcu's pages are not read",
        [NSS_RS_RAIL] = "the rail is on or asked", [NSS_RS_PORT] = "a port is on",
        [NSS_RS_CARD] = "an ARM card is open",
    };
    return (unsigned)r < sizeof k_why / sizeof k_why[0] ? k_why[r] : "?";
}

/**
 * @brief The rail's part of the model.
 * @param m The model.
 * @param v The view.
 */
static void rail_of(nss_model_t *m, const node_srv_view_t *v)
{
    const bool sp_on = (v->supply[LINK_SP_FLAGS] & LINK_SP_ONLINE) != 0u;
    m->rail = nsr_state(v);
    /* RAIL OFF is offered while RAIL reads 1, while the screen's RAIL ON
     * is under way, and while the PD mini the screen switched on is on. */
    m->rail_asked = rail_asked_of(v);
    m->on_ok = m->link == NSS_LINK_LINKED && v->pol.accepted;
    (void)nsr_why(v, m->rail_why, sizeof m->rail_why);
    if (nsr_rsn9(v)) {
        m->rail_mv_ok = true;
        m->rail_mv = v->power[LINK_PW_RAIL_V_MV];
        m->vin_ok = true;
        m->vin_mv = v->power[LINK_PW_VIN_MV];
    } else if (v->board == NODE_SRV_IOMCU_BOARD) {
        m->rail_mv_ok = sp_on;
        m->rail_mv = v->supply[LINK_SP_V_MV];
        m->vin_ok = sp_on;
        m->vin_mv = v->supply[LINK_SP_VIN_MV];
        if (m->rail_why[0] == '\0' && v->power[LINK_PW_RAIL] != 0u
            && (v->supply[LINK_SP_FLAGS] & LINK_SP_ON) == 0u) {
            (void)snprintf(m->rail_why, sizeof m->rail_why, "%s",
                           nss_text(NSS_T_PD_OFF, m->lang));
        }
    }
}

uint8_t nss_lang_pick(uint8_t set, bool linked, uint8_t panel)
{
    switch (set) {
    case NSS_LANG_EN:
        return RCNODE_LANG_EN;
    case NSS_LANG_DE:
        return RCNODE_LANG_DE;
    default:
        return linked && panel == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN;
    }
}

uint32_t nss_link_key(const node_srv_view_t *v)
{
    return (uint32_t)v->pol.panel | ((uint32_t)v->pol.iomcu_lost << 4)
           | ((uint32_t)v->linked << 5) | ((uint32_t)v->pol.ka_stop << 6)
           | ((uint32_t)v->id_gen << 16);
}

void nss_build(nss_model_t *m, const node_srv_view_t *v,
               const nss_trace_t *t, uint8_t lang)
{
    const int8_t view = m->view;
    const uint16_t hold = m->hold_pm;
    const uint8_t hold_on = m->hold_on;
    const int8_t hold_k = m->hold_k;
    const uint8_t hold_seq = m->hold_seq;
    const nss_ui_t ui = m->ui;
    const node_bond_view_t bond = m->bond;
    char note[sizeof m->note];
    memcpy(note, m->note, sizeof note);
    memset(m, 0, sizeof *m);
    m->ui = ui;
    m->bond = bond;
    m->ask_bonded = bond.link == NODE_BOND_LINK_BONDED;
    m->view = -1;
    m->hold_pm = hold;
    m->hold_on = hold_on;
    m->hold_k = hold_k;
    m->hold_seq = hold_seq;
    memcpy(m->note, note, sizeof note);
    m->link = link_of(v);
    m->lang_panel = lang == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN;
    m->lang = nss_lang_pick(ui.lang_set, m->link == NSS_LINK_LINKED, lang);
    if (v->board != 0u) {
        m->io_major = (uint8_t)v->identity[LINK_ID_PROTOCOL_MAJOR];
        m->io_minor = (uint8_t)v->identity[LINK_ID_PROTOCOL_MINOR];
        m->io_fw[0] = (uint8_t)v->identity[LINK_ID_FIRMWARE_MAJOR];
        m->io_fw[1] = (uint8_t)v->identity[LINK_ID_FIRMWARE_MINOR];
        m->io_fw[2] = (uint8_t)v->identity[LINK_ID_FIRMWARE_PATCH];
        m->io_rc = v->identity[LINK_ID_FIRMWARE_RC];
    }
    m->io_hb = (uint8_t)node_srv_hb_seen(v);
    m->pill = pill_of(v);
    m->ask = v->ask.open;
    m->ask_seq = v->ask.seq;
    m->ask_roles = v->ask.roles;
    m->ask_accept = v->ask.accept;
    m->ask_run = v->ask.run;
    memcpy(m->ask_addr, v->ask.addr, sizeof m->ask_addr);
    m->ask_left_s = v->ask_left_s;
    m->ports_on = ports_on_of(v);
    m->data = data_of(v);
    m->power_live = (v->read_rows & (1u << NODE_SRV_ROW_POWER)) != 0u
                    && (rail_asked_of(v) || m->ports_on);
    m->board = (uint8_t)v->board;
    m->measured = node_srv_view_pass(v);
    m->skipped = t->skipped;
    if (m->data != NSS_DATA_OK) {
        /* No ON while the pages wait or the IOmcu is lost; RAIL OFF while
         * POWER reads RAIL 1, a RAIL ON is under way, or POWER is unread. */
        m->rail_asked = (v->read_rows & (1u << NODE_SRV_ROW_POWER)) == 0u
                        || v->power[LINK_PW_RAIL] != 0u || v->pw_rail_busy;
        return;
    }
    rail_of(m, v);
    nsb_out_t outs[NSB_OUTS];
    nsb_outputs(v->board, v->outputs, v->chan_cfg, nsb_cfg_read(v->read_rows), outs);
    const bool b3 = v->board == NODE_SRV_IOMCU_BOARD;
    const bool has_pass = node_srv_view_pass(v);
    const uint16_t progs = nsb_prog_outputs(v->board, v->prog);
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        /* The IOmcu's rule (active_ports()): PASS-THROUGH, a bound slot, or
         * a programming port with a function. */
        const bool bound = outs[k].driver != (uint8_t)LINK_DRIVER_NONE;
        const bool pass = has_pass
                          && v->pass[LINK_PA_SOURCE(k)] == (uint16_t)LINK_PA_SRC_PASS;
        uint8_t src;
        if (pass) {
            src = NSS_SRC_PASS;
        } else if (bound) {
            src = outs[k].throttle ? NSS_SRC_THROTTLE : NSS_SRC_BENCH;
        } else if ((progs & (1u << k)) != 0u) {
            src = NSS_SRC_PROG;
        } else {
            continue;
        }
        nss_chan_t *c = &m->ch[m->n];
        chan_of(c, v, t, k, src, &outs[k], m->pill == NSS_PILL_ARMED);
        if ((int)k == view) {
            m->view = (int8_t)k;
        }
        if (src != NSS_SRC_THROTTLE && c->have_i) {
            m->top_ma += c->ma;
        }
        ++m->n;
    }
    if (b3) {
        m->top_ok = (v->supply[LINK_SP_FLAGS] & LINK_SP_ONLINE) != 0u;
        m->top_mv = v->supply[LINK_SP_V_MV];
    } else {
        m->top_ok = v->identity[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_RSN9_RAIL;
        m->top_mv = v->power[LINK_PW_RAIL_V_MV];
    }
}

/* ------------------------------------------------------------ the layout */

/**
 * @brief The rows of tiles and a tile's height.
 * @param n The active channels.
 * @param h Receives the height.
 * @return The rows.
 */
static unsigned rows_of(unsigned n, int *h)
{
    *h = n <= 3u ? NSS_TILE_BIG : NSS_TILE_SMALL;
    return n == 0u ? 1u : (n + 2u) / 3u;
}

gfx_rect_t nss_tiles_rect(unsigned n)
{
    int h;
    const unsigned rows = rows_of(n > NSB_OUTS ? NSB_OUTS : n, &h);
    const int grid = (int)rows * h + ((int)rows - 1) * NSS_GAP;
    return gfx_rect_make(NSS_GX, NSS_H - NSS_FOOT - grid, NSS_GW, grid);
}

gfx_rect_t nss_graph_rect(unsigned n)
{
    const gfx_rect_t tiles = nss_tiles_rect(n);
    return gfx_rect_make(NSS_GX, NSS_GY, NSS_GW, tiles.y - NSS_FOOT - NSS_GY);
}

gfx_rect_t nss_tile_rect(unsigned n, unsigned i)
{
    if (n == 0u || n > NSB_OUTS || i >= n) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    int h;
    (void)rows_of(n, &h);
    const unsigned per = n < 3u ? n : 3u;
    const unsigned col = i % 3u;
    const unsigned row = i / 3u;
    /* The row's 312px and its gaps split as the mock-up's
     * (312 - 3(per - 1)) / per, the fractions to the later tiles. */
    const int span = NSS_GW + NSS_GAP;
    const int left = NSS_GX + (int)(col * (unsigned)span / per);
    const int right = NSS_GX + (int)((col + 1u) * (unsigned)span / per) - NSS_GAP;
    const gfx_rect_t area = nss_tiles_rect(n);
    return gfx_rect_make(left, area.y + (int)row * (h + NSS_GAP), right - left, h);
}

int nss_hit_tile(unsigned n, int x, int y)
{
    for (unsigned i = 0; i < n && i < NSB_OUTS; ++i) {
        if (gfx_rect_contains(nss_tile_rect(n, i), x, y)) {
            return (int)i;
        }
    }
    return -1;
}

gfx_rect_t nss_rail_rect(bool chan)
{
    return chan ? gfx_rect_make(NSS_CV_RAIL_X, NSS_CV_BTN_Y, NSS_CV_BTN_W, NSS_CV_BTN_H)
                : gfx_rect_make(NSS_RAIL_X, NSS_RAIL_Y, NSS_RAIL_W, NSS_RAIL_H);
}

gfx_rect_t nss_port_rect(void)
{
    return gfx_rect_make(NSS_CV_PORT_X, NSS_CV_BTN_Y, NSS_CV_BTN_W, NSS_CV_BTN_H);
}

gfx_rect_t nss_back_rect(void)
{
    return nui_foot_rect(0, NSS_FOOT_H);
}

gfx_rect_t nss_ask_hold_rect(void)
{
    return gfx_rect_make(20, 118, 280, 56);
}

gfx_rect_t nss_ask_rail_rect(void)
{
    return gfx_rect_make(100, 202, 120, 28);
}

bool nss_in_zone(gfx_rect_t r, int x, int y)
{
    return y >= NSS_BAND_H && x >= r.x - NSS_ZONE_PAD && x < r.x + r.w + NSS_ZONE_PAD
           && y >= r.y - NSS_ZONE_PAD && y < r.y + r.h + NSS_ZONE_PAD;
}

int32_t nss_scale_ma(int32_t ma)
{
    static const int32_t k_top[] = { 1000, 2000, 3000, 5000, 10000, 20000, 30000 };
    for (size_t i = 0; i < sizeof k_top / sizeof k_top[0]; ++i) {
        if (ma <= k_top[i]) {
            return k_top[i];
        }
    }
    return 30000;
}

/* ------------------------------------------------------------ the texts */

size_t nss_fmt_us(uint16_t us, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    const int len = us == 0u ? snprintf(buf, n, "--")
                             : snprintf(buf, n, "%uus", (unsigned)us);
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

size_t nss_fmt_a(int32_t ma, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    const int32_t lim = 999499;
    const int32_t c = ma > lim ? lim : ma < -lim ? -lim : ma;
    const int32_t a = c < 0 ? -c : c;
    const char *sign = c < 0 ? "-" : "";
    int len;
    if (a < 9995) {
        const int32_t cent = (a + 5) / 10;
        len = snprintf(buf, n, "%s%d.%02dA", sign, (int)(cent / 100), (int)(cent % 100));
    } else if (a < 99950) {
        const int32_t dec = (a + 50) / 100;
        len = snprintf(buf, n, "%s%d.%dA", sign, (int)(dec / 10), (int)(dec % 10));
    } else {
        len = snprintf(buf, n, "%s%dA", sign, (int)((a + 500) / 1000));
    }
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

size_t nss_fmt_v(uint32_t mv, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    uint32_t cv = (mv + 5u) / 10u;
    if (cv > 9999u) {
        cv = 9999u;
    }
    const int len = snprintf(buf, n, "%u.%02uV", (unsigned)(cv / 100u),
                             (unsigned)(cv % 100u));
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}
