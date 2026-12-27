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

/** @brief The axis' store: what a read answers. */
static struct {
    ncore_read_t got;
    uint8_t      v;
    bool         takes;
    unsigned     writes;
} g_axis;

/** @brief A read; the byte comes with an error too: not to be used. */
static ncore_read_t axis_get(void *ctx, const ncore_rec_t *r, void *buf,
                             size_t n)
{
    (void)ctx;
    (void)n;
    CHECK_STR_EQ(r->ns, "ang");
    CHECK_STR_EQ(r->key, "axis");
    *(uint8_t *)buf = g_axis.v;
    return g_axis.got;
}

/** @brief A write. */
static bool axis_set(void *ctx, const ncore_rec_t *r, const void *buf,
                     size_t n)
{
    (void)ctx;
    (void)r;
    (void)n;
    ++g_axis.writes;
    g_axis.v = *(const uint8_t *)buf;
    return g_axis.takes;
}

/* A node whose axis cannot be read may turn about Y: X serves, and no frame
 * passes as calibrated until somebody chooses. */
TEST_CASE(an_axis_that_cannot_be_read_marks_every_frame)
{
    const ncore_store_t s = { axis_get, axis_set, NULL, NULL };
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
        g_axis.got = k_case[i].got;
        g_axis.v = k_case[i].v;
        const uint8_t a = nang_axis_load(&s);
        CHECK_EQ(a, k_case[i].axis);
        CHECK_EQ(nang_axis_used(a), k_case[i].used);
        CHECK_EQ(nang_cal_holds(true, a), k_case[i].cal);
        CHECK(!nang_cal_holds(false, a));
    }
    CHECK_EQ(nang_axis_load(NULL), NANG_AXIS_UNREAD);
    /* A save of the other settings writes no axis nobody chose. */
    g_axis.writes = 0u;
    g_axis.takes = false;
    CHECK(nang_axis_save(&s, NANG_AXIS_UNREAD));
    CHECK_EQ(g_axis.writes, 0u);
    CHECK(!nang_axis_save(&s, HINGE_AXIS_Y));
    g_axis.takes = true;
    CHECK(nang_axis_save(&s, HINGE_AXIS_Y));
    CHECK_EQ(g_axis.v, HINGE_AXIS_Y);
}

int main(void)
{
    RUN(an_axis_that_cannot_be_read_marks_every_frame);
    return test_summary("node_ang_axis");
}
