/**
 * @file
 * @brief The angle node's NODE AXIS from the store
 *         (firmware/node/main/sensor/node_ang_policy.c).
 *
 * The failure this is about: a node set to Y whose store does not answer
 * turns about X, and its frames pass as good ones.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "node_ang_policy.h"
#include "store_fake.h"

/* A node whose axis cannot be read may turn about Y: X serves, and no frame
 * passes as calibrated until somebody chooses. */
TEST_CASE(an_axis_that_cannot_be_read_marks_every_frame)
{
    const ncore_store_t s = k_sf;
    static const struct {
        ncore_read_t got;
        uint8_t      v;
        uint8_t      axis;
        hinge_axis_t used;
        bool         cal;
    } k_case[] = {
        { NCORE_READ_NONE, 1u, HINGE_AXIS_X, HINGE_AXIS_X, true },
        { NCORE_READ_OK, 0u, HINGE_AXIS_X, HINGE_AXIS_X, true },
        { NCORE_READ_OK, 1u, HINGE_AXIS_Y, HINGE_AXIS_Y, true },
        { NCORE_READ_OK, 2u, NANG_AXIS_UNREAD, HINGE_AXIS_X, false },
        { NCORE_READ_OK, 255u, NANG_AXIS_UNREAD, HINGE_AXIS_X, false },
        { NCORE_READ_ERROR, 1u, NANG_AXIS_UNREAD, HINGE_AXIS_X, false },
    };
    for (size_t i = 0; i < sizeof k_case / sizeof k_case[0]; ++i) {
        sf_reset();
        sf("ang", "axis")->got = k_case[i].got;
        sf("ang", "axis")->v[0] = k_case[i].v;
        const uint8_t a = nang_axis_load(&s);
        CHECK_EQ(a, k_case[i].axis);
        CHECK_EQ(nang_axis_used(a), k_case[i].used);
        CHECK_EQ(nang_cal_holds(true, a), k_case[i].cal);
        CHECK(!nang_cal_holds(false, a));
    }
    CHECK_EQ(nang_axis_load(NULL), NANG_AXIS_UNREAD);
    /* A save of the other settings writes no axis nobody chose. */
    sf_reset();
    CHECK(nang_axis_save(&s, NANG_AXIS_UNREAD));
    CHECK_EQ(g_sf.changes, 0u);
    g_sf.power = 0u;
    CHECK(!nang_axis_save(&s, HINGE_AXIS_Y));
    g_sf.power = 9u;
    CHECK(nang_axis_save(&s, HINGE_AXIS_Y));
    CHECK_EQ(nang_axis_load(&s), HINGE_AXIS_Y);
    /* NVS drops a damaged record: the mark says that there was one. */
    sf("ang", "axis")->got = NCORE_READ_NONE;
    CHECK_EQ(nang_axis_load(&s), NANG_AXIS_UNREAD);
    /* Stored before there was a mark: valid, and marked. */
    sf_reset();
    sf("ang", "axis")->got = NCORE_READ_OK;
    sf("ang", "axis")->v[0] = HINGE_AXIS_Y;
    CHECK_EQ(nang_axis_load(&s), HINGE_AXIS_Y);
    sf("ang", "axis")->got = NCORE_READ_NONE;
    CHECK_EQ(nang_axis_load(&s), NANG_AXIS_UNREAD);
}

int main(void)
{
    RUN(an_axis_that_cannot_be_read_marks_every_frame);
    return test_summary("node_ang_axis");
}
