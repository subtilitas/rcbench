/**
 * @file node_vals.c
 * @brief The values the screens of the power and the angle role show
 *        (node_vals.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_vals.h"

#include <stdatomic.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "node_light.h"

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;  /**< guards the next five */
static nv_stats_t   s_stats;           /**< the values the windows give */
static ng_t         s_graph;           /**< the run's totals and the graph */
static ngv_temp_t   s_temp[NGV_TILES]; /**< the TMP1075s' readings */
static ina228_cal_t s_cal;             /**< the calibration in force */
static bool         s_have_cal;        /**< s_cal holds */
static atomic_int   s_lang;            /**< RCNODE_LANG_* from the last LANG */

void node_vals_init(void)
{
    taskENTER_CRITICAL(&s_mux);
    nv_stats_init(&s_stats);
    ng_init(&s_graph);
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_window(const rcnode_pwr_win_t *w)
{
    taskENTER_CRITICAL(&s_mux);
    nv_stats_window(&s_stats, w);
    ng_window(&s_graph, w);
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_acc(const rcnode_pwr_acc_t *a, const ina228_cal_t *cal)
{
    taskENTER_CRITICAL(&s_mux);
    ng_acc(&s_graph, a, cal);
    if (cal != NULL) {
        s_cal = *cal;
        s_have_cal = true;
    }
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_temp(int tile, bool ok, int32_t mdeg)
{
    if (tile < 0 || tile >= NGV_TILES) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    s_temp[tile].ok = ok;
    s_temp[tile].mdeg = mdeg;
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_set_lang(uint8_t lang)
{
    atomic_store(&s_lang, lang == RCNODE_LANG_DE ? RCNODE_LANG_DE
                                                 : RCNODE_LANG_EN);
}

uint8_t node_vals_lang(void)
{
    return (uint8_t)atomic_load(&s_lang);
}

void node_vals_light(ls_input_t *in)
{
    taskENTER_CRITICAL(&s_mux);
    nl_input(&s_graph, s_temp, NGV_TILES, in);
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_frame(nv_frame_t *f)
{
    taskENTER_CRITICAL(&s_mux);
    nv_stats_frame(&s_stats, f);
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_reset(nv_frame_t *f)
{
    taskENTER_CRITICAL(&s_mux);
    nv_stats_reset(&s_stats, NV_Q_N);
    ng_reset(&s_graph);
    for (int k = 0; k < NV_Q_N; ++k) {
        f->ext[k] = s_stats.ext[k];
    }
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_restart(nv_frame_t *f)
{
    taskENTER_CRITICAL(&s_mux);
    nv_stats_init(&s_stats);
    ng_reset(&s_graph);
    taskEXIT_CRITICAL(&s_mux);
    memset(f, 0, sizeof *f);
}

void node_vals_graph(ng_t *g, ngv_temp_t *t)
{
    taskENTER_CRITICAL(&s_mux);
    *g = s_graph;
    memcpy(t, s_temp, sizeof s_temp);
    taskEXIT_CRITICAL(&s_mux);
}

void node_vals_totals(node_vals_totals_t *t)
{
    memset(t, 0, sizeof *t);
    taskENTER_CRITICAL(&s_mux);
    t->acc = s_graph.have_acc;
    t->q_uc = s_graph.q_uc;
    t->e_mj = s_graph.e_mj;
    for (int k = 0; k < NGV_TILES; ++k) {
        if (s_temp[k].ok && (!t->temp_ok || s_temp[k].mdeg > t->temp_mdeg)) {
            t->temp_ok = true;
            t->temp_mdeg = s_temp[k].mdeg;
        }
    }
    t->cal = s_cal;
    t->have_cal = s_have_cal;
    taskEXIT_CRITICAL(&s_mux);
}
