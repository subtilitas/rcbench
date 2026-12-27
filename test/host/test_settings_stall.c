/*
 * @file test_settings_stall.c
 * @brief The AUTOMATIC TEST's Stall threshold (SET_SERVO_STALL_A): 1.50A as
 *        shipped, and a stored value loads as stored.
 *
 * SPDX-License-Identifier: MIT
 */
#include "settings_rig.h"

/* One NVS value at the key `srv_stall_a`, as a person may have stored it; the
 * other keys are not stored. */
static float s_stall_stored;
static bool stall_load(float *values, int count)
{
    for (int i = 0; i < count; ++i) {
        const setting_def_t *d = settings_def((setting_id_t)i);
        if (d != NULL && strcmp(d->key, "srv_stall_a") == 0
            && s_stall_stored > 0.0f) {
            values[i] = s_stall_stored;
            return true;
        }
    }
    return false;
}
static const settings_store_t s_stall_store = { stall_load, mem_save, NULL,
                                                NULL };

/* The AUTOMATIC TEST's Stall threshold is 1.50A as shipped, under the
 * supply's 2.00A start current and the INA3221's 1.638A; a value a person has
 * stored, 2.00A included, loads as stored. */
TEST_CASE(a_stored_stall_threshold_stays_and_none_stored_is_1_50a)
{
    fresh_model();
    CHECK_FEQ(settings_def(SET_SERVO_STALL_A)->def, 1.5f);
    CHECK_FEQ(settings_get(SET_SERVO_STALL_A), 1.5f);
    CHECK(settings_get(SET_SERVO_STALL_A) < 2.0f);
    CHECK(settings_get(SET_SERVO_STALL_A) < 1.638f);
    settings_set_store(&s_stall_store);
    s_stall_stored = 0.0f;
    settings_init();
    CHECK_FEQ(settings_get(SET_SERVO_STALL_A), 1.5f);
    s_stall_stored = 2.0f;
    settings_init();
    CHECK_FEQ(settings_get(SET_SERVO_STALL_A), 2.0f);
    s_stall_stored = 0.8f;
    settings_init();
    CHECK_NEAR(settings_get(SET_SERVO_STALL_A), 0.8f, 1e-5f);
    CHECK(!settings_dirty());
    settings_set_store(NULL);
}

int main(void)
{
    RUN(a_stored_stall_threshold_stays_and_none_stored_is_1_50a);
    return test_summary("settings_stall");
}
