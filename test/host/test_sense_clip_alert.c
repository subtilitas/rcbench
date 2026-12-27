/**
 * @file
 * @brief SETUP > SENSORS > Range warnings (SET_SENSE_CLIP): the setting's
 *         default, key and stored copy, and what it does to the link's range-
 *         limit events.
 *
 * Under test: ON by default, kept under the key sns_clip; ON, an INA3221
 * channel and the INA228 clipping are handed out as before; OFF, both raise
 * no event, take no gap, hold back no other event and
 * leave the flags, the clipped counts and the readings as they are; a clip
 * that comes while OFF is not said when the switch goes ON again, also not
 * when it came during the gap after another alert; the next new clip is
 * said.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_sense.h"
#include "sense_link_fix.h"

#include <stdio.h>

#include "settings.h"

/* ------------------------------------------------------- the setting */

/** @brief NVS as the panel's store addresses it: one value per key. */
static struct { char key[16]; float v; } s_nvs[SETTING_COUNT];
static int s_nvs_n;

static bool nvs_load(float *values, int count)
{
    bool any = false;
    for (int i = 0; i < count; ++i) {
        for (int k = 0; k < s_nvs_n; ++k) {
            if (strcmp(settings_def((setting_id_t)i)->key, s_nvs[k].key)
                == 0) {
                values[i] = s_nvs[k].v;
                any = true;
            }
        }
    }
    return any;
}

static bool nvs_save(const float *values, int count)
{
    s_nvs_n = 0;
    for (int i = 0; i < count && i < SETTING_COUNT; ++i) {
        snprintf(s_nvs[s_nvs_n].key, sizeof(s_nvs[0].key), "%s",
                 settings_def((setting_id_t)i)->key);
        s_nvs[s_nvs_n].v = values[i];
        ++s_nvs_n;
    }
    return true;
}

static const settings_store_t k_nvs = { nvs_load, nvs_save, NULL, NULL };

TEST_CASE(the_setting_is_a_sensors_switch_that_starts_on)
{
    const setting_def_t *d = settings_def(SET_SENSE_CLIP);
    CHECK(d != NULL);
    if (d == NULL) {
        return;
    }
    CHECK_STR_EQ(d->key, "sns_clip");
    CHECK(strlen(d->key) <= 15u);
    CHECK_EQ(d->type, SET_TYPE_BOOL);
    CHECK_EQ(d->cat, SET_CAT_SENSORS);
    CHECK_FEQ(d->def, 1.0f);
    for (int i = 0; i < SETTING_COUNT; ++i) {
        if (i != SET_SENSE_CLIP) {
            CHECK(strcmp(settings_def((setting_id_t)i)->key, d->key) != 0);
        }
    }
    settings_set_store(NULL);
    settings_init();
    CHECK(settings_get_bool(SET_SENSE_CLIP));
}

TEST_CASE(the_setting_is_kept_by_its_key)
{
    /* A store of an older release: theme only; the setting starts ON. */
    s_nvs_n = 1;
    snprintf(s_nvs[0].key, sizeof(s_nvs[0].key), "theme");
    s_nvs[0].v = 1.0f;
    settings_set_store(&k_nvs);
    settings_init();
    CHECK(settings_get_bool(SET_SENSE_CLIP));

    settings_set(SET_SENSE_CLIP, 0.0f);
    CHECK(settings_save());
    settings_set(SET_SENSE_CLIP, 1.0f);
    settings_init();
    CHECK(!settings_get_bool(SET_SENSE_CLIP));
    CHECK(!settings_dirty());

    settings_set(SET_SENSE_CLIP, 1.0f);
    CHECK(settings_save());
    settings_set(SET_SENSE_CLIP, 0.0f);
    settings_init();
    CHECK(settings_get_bool(SET_SENSE_CLIP));
    settings_set_store(NULL);
    settings_init();
}

/* ------------------------------------------------------- the link */

/** @brief A link with both parts on and every channel read, settled. */
static void clip_rig(void)
{
    fresh(7u);
    sense_setup_t w = setup_default();
    w.i228 = true;
    w.i3221 = true;
    w.i3221_ch = 0x07u;
    want(&w);
    polls(14);
    far_flags((uint16_t)(LINK_SN_BUS_OPEN | LINK_SN_I228_ONLINE
                         | LINK_SN_I3221_ONLINE));
    polls(4);
    CHECK_EQ(sense_link_events(&sl), 0u);
}

/** @brief The page flags with the INA228 clipping or not. */
static uint16_t flags_i228(bool clipped)
{
    return (uint16_t)(LINK_SN_BUS_OPEN | LINK_SN_I228_ONLINE
                      | LINK_SN_I3221_ONLINE
                      | (clipped ? LINK_SN_I228_CLIPPED : 0u));
}

TEST_CASE(a_new_link_hands_the_clip_events_out)
{
    clip_rig();
    far_flags(flags_i228(true));
    polls(1);
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_I228_CLIPPED);
    pg.servo[LINK_SS_CH_FLAGS] = (uint16_t)(LINK_SS_CH_VALID(2)
                                            | LINK_SS_CH_CLIPPED(2));
    polls(4);
    now += SENSE_LINK_EVENT_GAP_MS;
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_I3221_CLIPPED);
    CHECK_EQ(sense_link_clipped_channel(&sl), 2u);
}

TEST_CASE(off_raises_no_clip_event)
{
    clip_rig();
    sense_link_set_clip_alerts(&sl, false);
    far_flags(flags_i228(true));
    pg.servo[LINK_SS_CH_FLAGS] = (uint16_t)(LINK_SS_CH_VALID(2)
                                            | LINK_SS_CH_CLIPPED(2)
                                            | LINK_SS_CH_VALID(3)
                                            | LINK_SS_CH_CLIPPED(3));
    polls(8);
    CHECK_EQ(sense_link_event(&sl, now), 0u);
    CHECK_EQ(sl.events, 0u);
    CHECK_EQ(sl.clip_pending, 0u);
    /* The channels are not queued for a later turn. */
    sense_link_set_clip_alerts(&sl, true);
    now += SENSE_LINK_EVENT_GAP_MS;
    CHECK_EQ(sense_link_event(&sl, now), 0u);
}

TEST_CASE(off_takes_no_gap_and_holds_no_other_event_back)
{
    clip_rig();
    sense_link_set_clip_alerts(&sl, false);
    far_flags(flags_i228(true));
    polls(1);
    /* The clip is consumed unsaid and takes no gap: a stuck bus a poll
     * later is said at once. */
    CHECK_EQ(sense_link_event(&sl, now), 0u);
    far_flags((uint16_t)(flags_i228(true) | LINK_SN_BUS_STUCK));
    polls(1);
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_STUCK);
    CHECK_EQ(sl.events, 0u);
    /* The same pass with the clip first in the queue. */
    clip_rig();
    sense_link_set_clip_alerts(&sl, false);
    far_flags((uint16_t)(flags_i228(true) | LINK_SN_BUS_STUCK));
    polls(1);
    CHECK_EQ(sl.events, (uint32_t)SENSE_LINK_EV_STUCK);
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_STUCK);
}

TEST_CASE(off_leaves_flags_and_the_next_edge_after_on)
{
    clip_rig();
    sense_link_set_clip_alerts(&sl, false);
    far_flags(flags_i228(true));
    polls(2);
    CHECK_EQ(sense_link_event(&sl, now), 0u);
    CHECK((sense_link_flags(&sl) & LINK_SN_I228_CLIPPED) != 0u);
    /* ON again: a clip that goes on being clipped is no new edge, a
     * new one is said. */
    sense_link_set_clip_alerts(&sl, true);
    polls(2);
    CHECK_EQ(sense_link_event(&sl, now), 0u);
    far_flags(flags_i228(false));
    polls(2);
    far_flags(flags_i228(true));
    polls(2);
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_I228_CLIPPED);
}

/*
 * Another alert is on the band and the gap runs.  A clip comes with the
 * switch OFF and the switch goes ON before the gap ends: the clip is not
 * said.  A clip after that, a new edge, is.
 */
TEST_CASE(a_clip_during_the_gap_with_off_is_not_said_after_on)
{
    clip_rig();
    far_flags((uint16_t)(flags_i228(false) | LINK_SN_BUS_STUCK));
    polls(1);
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_STUCK);
    sense_link_set_clip_alerts(&sl, false);
    far_flags(flags_i228(true));                       /* INA228 */
    pg.servo[LINK_SS_CH_FLAGS] = (uint16_t)(LINK_SS_CH_VALID(2)
                                            | LINK_SS_CH_CLIPPED(2));
    polls(8);                                          /* INA3221 CH2 */
    CHECK(now - sl.event_ms < SENSE_LINK_EVENT_GAP_MS);
    CHECK_EQ(sense_link_event(&sl, now), 0u);
    sense_link_set_clip_alerts(&sl, true);
    CHECK_EQ(sense_link_event(&sl, now), 0u);
    now += SENSE_LINK_EVENT_GAP_MS;
    CHECK_EQ(sense_link_event(&sl, now), 0u);
    CHECK_EQ(sl.events, 0u);
    CHECK_EQ(sl.clip_pending, 0u);
    /* New edges, both parts: said. */
    far_flags(flags_i228(false));
    pg.servo[LINK_SS_CH_FLAGS] = LINK_SS_CH_VALID(2);
    polls(8);
    far_flags(flags_i228(true));
    polls(2);
    now += SENSE_LINK_EVENT_GAP_MS;
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_I228_CLIPPED);
    pg.servo[LINK_SS_CH_FLAGS] = (uint16_t)(LINK_SS_CH_VALID(2)
                                            | LINK_SS_CH_CLIPPED(2));
    polls(8);
    now += SENSE_LINK_EVENT_GAP_MS;
    CHECK_EQ(sense_link_event(&sl, now), SENSE_LINK_EV_I3221_CLIPPED);
    CHECK_EQ(sense_link_clipped_channel(&sl), 2u);
}

/* A clip queued before OFF, and one handed out before OFF and put back
 * after it, are dropped. */
TEST_CASE(a_queued_clip_is_dropped_by_off_and_a_put_back_one_too)
{
    clip_rig();
    far_flags(flags_i228(true));
    polls(1);
    CHECK((sl.events & SENSE_LINK_EV_I228_CLIPPED) != 0u);
    sense_link_set_clip_alerts(&sl, false);
    CHECK_EQ(sl.events, 0u);
    sense_link_set_clip_alerts(&sl, true);
    far_flags(flags_i228(false));
    polls(2);
    far_flags(flags_i228(true));
    polls(1);
    now += SENSE_LINK_EVENT_GAP_MS;
    const uint32_t ev = sense_link_event(&sl, now);
    CHECK_EQ(ev, SENSE_LINK_EV_I228_CLIPPED);
    sense_link_set_clip_alerts(&sl, false);
    sense_link_event_back(&sl, ev);
    CHECK_EQ(sl.events, 0u);
    sense_link_set_clip_alerts(&sl, true);
    now += SENSE_LINK_EVENT_GAP_MS;
    CHECK_EQ(sense_link_event(&sl, now), 0u);
}

int main(void)
{
    RUN(the_setting_is_a_sensors_switch_that_starts_on);
    RUN(the_setting_is_kept_by_its_key);
    RUN(a_new_link_hands_the_clip_events_out);
    RUN(off_raises_no_clip_event);
    RUN(a_clip_during_the_gap_with_off_is_not_said_after_on);
    RUN(a_queued_clip_is_dropped_by_off_and_a_put_back_one_too);
    RUN(off_takes_no_gap_and_holds_no_other_event_back);
    RUN(off_leaves_flags_and_the_next_edge_after_on);
    return test_summary("sense_clip_alert");
}
