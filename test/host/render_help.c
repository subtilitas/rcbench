/**
 * @file
 * @brief The screen guide's views for tools/render_ui.py (render_help.h).
 *
 * help-overview is the menu's guide at page 1, help-overview-2 to
 * help-overview-4 its other pages, each opened and turned by taps through
 * the router as a person does.  help-setup, help-outputs, help-logs,
 * help-files, help-servo, help-supply, help-receiver, help-servo-node,
 * help-motor, help-wifi,
 * help-updates and their states' views open the guide over the view
 * render_help_base() names, posed as that view is: SERVO's on a task or
 * SETTINGS' page, SUPPLY's with the output off and MOTOR & ESC's SAFE, as
 * their pages are offered only then.  help-band-worst is MOTOR & ESC's band
 * with the widest row of chips test_nav_bubble finds: a clock of 10 hours,
 * ARMED MOTOR, FAULT 7F, BENCH and LINK.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_help.h"

#include <stdlib.h>
#include <string.h>

#include "ui_band.h"
#include "ui_help.h"
#include "ui_screen.h"
#include "../../shared/ui/frame/ui_help_test.h"
#include "../../shared/ui/frame/ui_screen_test.h"

/**
 * @brief A tap of contact 1 at the middle of @p r, in panel coordinates.
 * @param r the rect
 */
static void tap_mid(gfx_rect_t r)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1,
                                   .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(r.y + r.h / 2),
                                   .strength = 40 } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/** @brief The guide's views posed as another view, each with its pages
 *         help-...-2 and on. */
static const struct {
    const char *help; /**< the guide's view, without a page */
    const char *base; /**< the view it opens over           */
} k_based[] = {
    { "help-setup", "setup" },
    { "help-setup-rbmod", "setup-rbmod" },
    { "help-setup-list", "setup-application" },
    { "help-setup-sensors", "setup-sensors" },
    { "help-setup-scanner", "setup-scanner-ready" },
    { "help-setup-bus-sensor", "setup-bus-sensor" },
    { "help-setup-wireless-imu", "setup-wireless-imu" },
    { "help-setup-wireless-dial", "setup-wireless-dial" },
    { "help-setup-wireless-pnode", "setup-wireless-pnode" },
    { "help-setup-wireless-bal", "setup-wireless-bal" },
    { "help-setup-wireless-ang", "setup-wireless-ang" },
    { "help-setup-wireless-srv", "setup-wireless-srv" },
    { "help-setup-wireless-printer", "printer-idle" },
    { "help-setup-wireless-search", "setup-wireless-search" },
    { "help-outputs", "outputs" },
    { "help-outputs-port", "outputs-port" },
    { "help-outputs-grid", "outputs-grid" },
    { "help-outputs-odd", "outputs-odd" },
    { "help-outputs-rbmod", "outputs-rbmod" },
    { "help-outputs-rbmod-port", "outputs-rbmod-port" },
    { "help-logs", "logs" },
    { "help-logs-pages", "logs-pages" },
    { "help-logs-import", "logs-import" },
    { "help-logs-plot", "logs-plot" },
    /* The plot opened by the import's PLOT: BACK to the import view. */
    { "help-logs-plot-import", "logs-plot-import" },
    /* The graph of a LIMIT RUN, and RUDDER AUTO's with its tabs. */
    { "help-logs-limit-graph", "logs-limit-graph" },
    { "help-logs-ruddr-search", "logs-ruddr-search" },
    /* The comparison of 4 LIMIT RUNs, and its COMPARE panel. */
    { "help-logs-compare", "logs-compare-limit" },
    { "help-logs-compare-panel", "logs-compare-panel" },
    /* The table of figures, and the tabs on the second page. */
    { "help-logs-table", "logs-compare-table-limit" },
    /* A SERVO run over its pulse: the legend of its two directions. */
    { "help-logs-servo-pulse", "logs-servo-pulse" },
    { "help-files", "files" },
    { "help-servo", "servo" },
    { "help-servo-test", "servo-test" },
    { "help-servo-hub", "servo-hub" },
    { "help-servo-rudder", "servo-rudder" },
    { "help-servo-rudder-auto", "servo-rudder-auto-safe" },
    { "help-servo-kst", "servo-kst" },
    { "help-servo-kst-tune", "servo-kst-tune" },
    { "help-servo-kst-read", "servo-kst-read" },
    { "help-servo-hitec", "servo-hitec" },
    /* After CONNECT on a servo powered by hand: with the PD mini's output
     * live the guide offers no session page (servo_guide.c). */
    { "help-servo-hitec-travel", "servo-hitec-travel-hand" },
    { "help-servo-hitec-read", "servo-hitec-read-hand" },
    { "help-servo-hitec-reading", "servo-hitec-reading-hand" },
    { "help-servo-hitec-leaving", "servo-hitec-leaving-hand" },
    { "help-servo-hitec-other", "servo-hitec-other" },
    { "help-servo-kst-working", "servo-kst-working" },
    { "help-servo-output", "servo-settings" },
    { "help-servo-sweep", "servo-sweep-page" },
    { "help-servo-sweepfn", "servo-sweep-safe" },
    { "help-servo-limrun", "servo-limcard" },
    { "help-servo-dut", "servo-encoder" },
    { "help-plane", "plane" },
    { "help-plane-type", "plane-type" },
    { "help-plane-new", "plane-new" },
    { "help-plane-edit", "plane-edit" },
    { "help-plane-page", "plane-edit-page" },
    { "help-plane-angles", "plane-edit-angles" },
    { "help-plane-runs", "plane-batch-again" },
    { "help-plane-accept", "plane-batch-node-accept" },
    { "help-plane-center", "plane-batch-center" },
    { "help-plane-fine", "plane-batch-fine-on" },
    { "help-plane-ready", "plane-batch-ready" },
    { "help-plane-plug", "plane-batch-plug" },
    { "help-plane-result", "plane-batch-pass" },
    { "help-plane-end", "plane-batch-end" },
    { "help-plane-sum", "plane-sum-rauto-fail" },
    { "help-plane-sum-gone", "plane-sum-rauto-missing" },
    { "help-plane-sum-one", "plane-sum-rauto-fail-one" },
    { "help-supply", "supply-off" },
    /* After a run: GRAPH right of RESET PEAKS. */
    { "help-supply-graph", "supply-graph" },
    { "help-supply-settings", "supply-settings-off" },
    { "help-supply-pdmini", "supply-pdmini" },
    { "help-receiver", "analyser-rbmod" },
    { "help-receiver-module", "analyser" },
    { "help-receiver-raw", "analyser-raw-lineerr" },
    { "help-receiver-ppm", "analyser-raw-ppm16" },
    { "help-receiver-map", "analyser-map" },
    { "help-receiver-none", "analyser-map-none" },
    { "help-receiver-pass", "analyser-pass-rbmod" },
    { "help-servo-node", "snode-off" },
    { "help-servo-node-pass", "snode-pass-off" },
    { "help-servo-node-power", "snode-power-off" },
    { "help-servo-node-graph", "snode-graph-off" },
    { "help-servo-node-log", "snode-log-ended-off" },
    { "help-servo-node-test", "snode-test-done" },
    { "help-servo-node-test-run", "snode-test-prep" },
    { "help-servo-node-bus", "snode-bus-off" },
    { "help-servo-node-rail", "snode-bus" },
    { "help-servo-node-channel", "snode-channel-off" },
    { "help-wifi", "wifi" },
    { "help-wifi-ap", "wifi-ap" },
    { "help-wifi-joined", "wifi-joined" },
    { "help-wifi-hold", "wifi-writes-hold" },
    { "help-updates", "updates" },
    { "help-updates-newer", "updates-newer" },
    { "help-updates-settings", "updates-settings" },
    { "help-updates-devices", "updates-devices" },
    { "help-updates-node", "updates-node" },
    { "help-updates-single", "updates-single" },
    { "help-updates-done", "updates-done" },
    { "help-updates-nonet", "updates-nonet" },
    { "help-updates-ask", "updates-step-dial-ask" },
    { "help-motor", "motor-held" },
    /* After a run, SAFE: GRAPH left of RENAME LOG. */
    { "help-motor-graph", "motor-graph" },
    { "help-motor-program", "motor-program" },
    { "help-motor-settings", "motor-settings" },
    { "help-motor-stick", "motor-stick-items" },
    { "help-motor-stick-list", "motor-stick" },
    { "help-motor-stick-models", "motor-stick-hand-list" },
    { "help-motor-stick-hand", "motor-stick-hand" },
    { "help-motor-stick-timing", "motor-stick-timing" },
};

const char *render_help_base(const char *view)
{
    size_t n = strlen(view);
    if (n > 2 && view[n - 2] == '-' && view[n - 1] >= '2'
        && view[n - 1] <= '9') {
        n -= 2;
    }
    for (size_t i = 0; i < sizeof(k_based) / sizeof(k_based[0]); ++i) {
        if (strlen(k_based[i].help) == n
            && strncmp(view, k_based[i].help, n) == 0) {
            return k_based[i].base;
        }
    }
    return view;
}

bool render_help_view(const char *view)
{
    return strncmp(view, "help-", 5) == 0;
}

void render_help_pose(const char *view)
{
    if (strcmp(view, "help-band-worst") == 0) {
        ui_bench_status_t st = *ui_router_status();
        st.simulated   = false;
        st.link_up     = true;
        st.mode        = ui_band_mode(true);
        st.armed       = true;
        st.armed_roles = UI_ARMED_MOTOR;
        st.faults      = 0x7Fu;
        st.run_seconds = 10u * 3600u;
        ui_router_set_status(&st);
        return;
    }
    /* help-<screen>-<n>: the page after the last dash, 1 without one. */
    const char *dash = strrchr(view, '-');
    const int page = (dash != NULL && dash[1] >= '2' && dash[1] <= '9')
                         ? atoi(dash + 1) : 1;
    tap_mid(ui_band_guide_rect());
    for (int k = 1; k < page; ++k) {
        ui_help_page_t p = { 0 };
        if (!ui_router_guide_now(&p)) {
            return;
        }
        tap_mid(ui_help_button_rect(p.side, UI_HELP_HIT_NEXT));
    }
}
