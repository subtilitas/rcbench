/**
 * @file test_settings_lend.c
 * @brief settings_lend(): values a run reads in front of the person's own,
 *        which no save, reset or edit touches meanwhile.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <string.h>

#include "greatest.h"
#include "settings.h"

/** @brief The store as last written. */
static float g_kept[SETTING_COUNT];
/** @brief How often. */
static unsigned g_saves;
/** @brief The observer's calls, and the last one's setting and value. */
static unsigned g_told;
static setting_id_t g_told_id;
static float g_told_v;

static bool store_load(float *v, int n)
{
    (void)v;
    (void)n;
    return false;
}

static bool store_save(const float *v, int n)
{
    memcpy(g_kept, v, sizeof(float) * (size_t)n);
    ++g_saves;
    return true;
}

static void told(setting_id_t id)
{
    ++g_told;
    g_told_id = id;
    g_told_v = settings_get(id);
}

static const settings_store_t k_store = { .load = store_load,
                                          .save = store_save };

static void up(void)
{
    settings_set_observer(NULL);
    settings_set_store(&k_store);
    settings_init();
    settings_set_observer(told);
    g_told = g_saves = 0u;
}

TEST_CASE(a_lent_value_is_read_and_the_own_one_is_saved)
{
    up();
    settings_set(SET_RUDDER_DEFL_LO, 25.0f);
    g_told = 0u;
    CHECK(settings_lend(SET_RUDDER_DEFL_LO, 18.3f));
    CHECK(settings_lent(SET_RUDDER_DEFL_LO));
    CHECK(!settings_lent(SET_RUDDER_DEFL_HI));
    CHECK(settings_get(SET_RUDDER_DEFL_LO) == 18.3f);  /* off the 0.5 step */
    CHECK_EQ(g_told, 1u);
    CHECK_EQ(g_told_id, SET_RUDDER_DEFL_LO);
    CHECK(settings_save());
    CHECK(g_kept[SET_RUDDER_DEFL_LO] == 25.0f);
    CHECK(!settings_dirty());
    settings_lend_end();
    CHECK(!settings_lent(SET_RUDDER_DEFL_LO));
    CHECK(settings_get(SET_RUDDER_DEFL_LO) == 25.0f);
    CHECK_EQ(g_told, 2u);
    CHECK(g_told_v == 25.0f);       /* told with its own value in force */
}

TEST_CASE(a_lent_setting_takes_no_edit_and_no_reset)
{
    up();
    settings_set(SET_SERVO_TARGET, 2.0f);
    CHECK(settings_lend(SET_SERVO_TARGET, 7.0f));
    CHECK(settings_held(SET_SERVO_TARGET));
    settings_set(SET_SERVO_TARGET, 3.0f);
    settings_adjust(SET_SERVO_TARGET, 1);
    (void)settings_reset(SET_CAT_SERVO);
    (void)settings_reset_all();
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 7);
    settings_lend_end();
    CHECK(!settings_held(SET_SERVO_TARGET));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
}

TEST_CASE(a_value_the_schema_has_not_is_not_lent)
{
    up();
    CHECK(!settings_lend(SET_RUDDER_DEFL_LO, NAN));
    CHECK(!settings_lend(SET_RUDDER_DEFL_LO, INFINITY));
    CHECK(!settings_lend(SET_RUDDER_DEFL_LO, 0.4f));
    CHECK(!settings_lend(SET_RUDDER_DEFL_LO, 90.1f));
    CHECK(!settings_lend(SET_RUDDER_LEN_MM, 9.9f));  /* 0, or from 10mm */
    CHECK(settings_lend(SET_RUDDER_LEN_MM, 0.0f));
    CHECK(!settings_lend(SET_RUDDER_LEN_MM, 40.0f)); /* lent already */
    CHECK(!settings_lend(SET_RUDDER_MARGIN, 10.5f));
    CHECK(!settings_lend(SET_RUDDER_MARGIN, 51.0f));
    CHECK(!settings_lend(SET_SERVO_TARGET, 14.0f));
    CHECK(!settings_lend(SET_SERVO_PORT_PWM, 2.0f));
    CHECK(!settings_lend((setting_id_t)-1, 0.0f));
    CHECK(!settings_lend(SETTING_COUNT, 0.0f));
    CHECK(!settings_lent(SETTING_COUNT));
    settings_lend_end();
}

/* SETTINGS_LEND_MAX at a time, and a start-up with none. */
TEST_CASE(no_more_than_the_most_are_lent_and_a_start_up_ends_them)
{
    up();
    unsigned n = 0u;
    for (int i = 0; i < (int)SETTING_COUNT; ++i) {
        const setting_id_t id = (setting_id_t)i;
        n += settings_lend(id, settings_get(id)) ? 1u : 0u;
    }
    CHECK_EQ(n, SETTINGS_LEND_MAX);
    CHECK_EQ(g_told, 0u);           /* no value moved */
    settings_init();
    for (int i = 0; i < (int)SETTING_COUNT; ++i) {
        CHECK(!settings_lent((setting_id_t)i));
    }
}

/* A value that is no number sets nothing. */
TEST_CASE(a_value_that_is_no_number_is_not_set)
{
    up();
    static const float k_bad[] = { NAN, INFINITY, -INFINITY };
    for (unsigned b = 0; b < 3u; ++b) {
        for (int i = 0; i < (int)SETTING_COUNT; ++i) {
            const float was = settings_get((setting_id_t)i);
            settings_set((setting_id_t)i, k_bad[b]);
            CHECK(settings_get((setting_id_t)i) == was);
        }
    }
    CHECK_EQ(g_told, 0u);
}

/** @brief What the broken store holds in every key. */
static float s_bad;

/**
 * @brief A store whose every value is s_bad.
 * @param v     Receives them.
 * @param count How many.
 * @return true
 */
static bool bad_load(float *v, int count)
{
    for (int i = 0; i < count; ++i) {
        v[i] = s_bad;
    }
    return true;
}

/* A stored value that is no number loads as none: the values are those of a
 * start without a store, SENSORS' seeds included. */
TEST_CASE(a_stored_value_that_is_no_number_loads_as_the_default)
{
    static const settings_store_t k_bad_store = { .load = bad_load };
    static float want[SETTING_COUNT];
    settings_set_store(NULL);
    settings_init();
    for (int i = 0; i < (int)SETTING_COUNT; ++i) {
        want[i] = settings_get((setting_id_t)i);
        CHECK(isfinite(want[i]));
    }
    static const float k_bad[] = { NAN, INFINITY, -INFINITY };
    for (unsigned b = 0; b < 3u; ++b) {
        s_bad = k_bad[b];
        settings_set_store(&k_bad_store);
        settings_init();
        for (int i = 0; i < (int)SETTING_COUNT; ++i) {
            if (!(settings_get((setting_id_t)i) == want[i])) {
                T_FAIL("%s from %f: %f", settings_def((setting_id_t)i)->key,
                       (double)s_bad, (double)settings_get((setting_id_t)i));
            }
        }
    }
    settings_set_store(NULL);
}

int main(void)
{
    RUN(a_lent_value_is_read_and_the_own_one_is_saved);
    RUN(a_lent_setting_takes_no_edit_and_no_reset);
    RUN(a_value_the_schema_has_not_is_not_lent);
    RUN(no_more_than_the_most_are_lent_and_a_start_up_ends_them);
    RUN(a_value_that_is_no_number_is_not_set);
    RUN(a_stored_value_that_is_no_number_loads_as_the_default);
    return test_summary("settings_lend");
}
