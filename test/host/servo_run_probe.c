/**
 * @file
 * @brief See servo_run_probe.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_run_probe.h"

#include <stdio.h>
#include <string.h>

#include "servo_active.h"

#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_state_test.h"

void run_probe(run_probe_t *o)
{
    memset(o, 0, sizeof(*o));
    for (int i = 0; i < (int)SETTING_COUNT; ++i) {
        o->set[i] = settings_get((setting_id_t)i);
    }
    o->type  = s.type;
    o->us[0] = s.min_us;
    o->us[1] = s.center_us;
    o->us[2] = s.max_us;
    o->hz    = s.frame_hz;
    o->trim  = s.trim_us;
    o->flags = (s.reverse ? 1 : 0) | (s.test_hv ? 2 : 0)
               | (lim_mode_prog() ? 4 : 0) | (lim_mode_pulses() ? 8 : 0)
               | (svs_told()->imu_neg ? 16 : 0) | (svs_told()->nod_neg ? 32 : 0)
               | (svs_told()->imu_axis << 8) | (svs_told()->nod_axis << 12);
    o->zero   = servo_state_rudder()->zero_deg;
    o->zeroed = servo_state_rudder()->zeroed ? 1 : 0;
    o->fn     = s.fn;
    const char *id = servo_active_id();
    snprintf(o->id, sizeof(o->id), "%s", id != NULL ? id : "");
}

bool run_probe_same(const run_probe_t *a, const run_probe_t *b)
{
    for (int i = 0; i < (int)SETTING_COUNT; ++i) {
        if (memcmp(&a->set[i], &b->set[i], sizeof(a->set[i])) != 0) {
            printf("setting %s: %g, then %g\n",
                   settings_def((setting_id_t)i)->key, (double)a->set[i],
                   (double)b->set[i]);
            return false;
        }
    }
    if (a->type != b->type || memcmp(a->us, b->us, sizeof(a->us)) != 0
        || a->hz != b->hz || a->trim != b->trim || a->flags != b->flags) {
        printf("profile %d %d/%d/%d %dHz trim %d flags %x, then "
               "%d %d/%d/%d %dHz trim %d flags %x\n",
               a->type, a->us[0], a->us[1], a->us[2], a->hz, a->trim,
               (unsigned)a->flags, b->type, b->us[0], b->us[1], b->us[2],
               b->hz, b->trim, (unsigned)b->flags);
        return false;
    }
    if (a->zeroed != b->zeroed
        || memcmp(&a->zero, &b->zero, sizeof(a->zero)) != 0
        || a->fn != b->fn || strcmp(a->id, b->id) != 0) {
        printf("zero %d %g fn %d id '%s', then %d %g fn %d id '%s'\n",
               a->zeroed, (double)a->zero, a->fn, a->id, b->zeroed,
               (double)b->zero, b->fn, b->id);
        return false;
    }
    return true;
}

bool run_probe_armed(void)
{
    return bench_arming();
}

bool run_probe_list_opens(void)
{
    svs_profile_open(SVS_PROF_MIN);
    const bool open = svs_list_shown();
    svs_list_close();
    return open;
}

bool run_probe_pressed(void)
{
    return test_hold_is_down() || rauto_hold_is_down() || lim_hold_is_down();
}

void run_probe_profile(int t, uint16_t hz)
{
    s.min_us    = k_types[t].min_us;
    s.center_us = k_types[t].center_us;
    s.max_us    = k_types[t].max_us;
    apply_profile(t, hz);
}

void run_probe_mark(void)
{
    s.reverse    = true;
    s.trim_us    = 12;
    lim_modes_set(true, true);
}

bool run_probe_line(float *off_deg)
{
    *off_deg = svs_node_line()->off_deg;
    return svs_node_line()->on && rauto_lined();
}

bool run_probe_ends_moved(void)
{
    const servo_rauto_t *r = servo_state_rauto();
    return r->cur[0] != r->servo.value[0] || r->cur[1] != r->servo.value[1];
}

const char *run_probe_info(void)
{
    return servo_state_rauto()->cfg.info;
}

bool run_probe_zeroed(void)
{
    return rudder_zeroed();
}

uint16_t run_probe_still(void)
{
    return rauto_still_ms();
}

void run_probe_line_taken(void)
{
    const servo_rauto_t *r = servo_state_rauto();
    servo_state_rauto_lined(r->phase == SERVO_RAUTO_PH_FIRST && r->ask.out);
}

float run_probe_first_move(void)
{
    return servo_state_rauto()->ask.seen.deg;
}

void run_probe_line_again(bool own)
{
    servo_state_rauto_lined(false);
    ((servo_run_cfg_t *)svs_run_cfg())->angle.own = own;
}

bool run_probe_limit_idle(void)
{
    return servo_state_lim()->state == SERVO_LIMRUN_IDLE;
}

unsigned run_probe_more(const char *id, bool *pd, uint8_t more[2])
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = SERVO_RUN_LIMIT;
    c.family = SERVO_RUN_FAMILY_READ;
    snprintf(c.servo_id, sizeof(c.servo_id), "%s", id);
    servo_ask_cfg_t a;
    svs_run_asks(&c, &a);
    *pd = lim_pd_feeds();
    memcpy(more, a.more, sizeof(a.more));
    return a.more_n;
}
