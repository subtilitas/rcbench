/**
 * @file
 * @brief The browser simulator's PLANE card: the driver's requests run on a
 *        card in memory (test/host/plane_card_rig.h) between frames, as the
 *        logger task runs them on the panel.
 *
 * Without the example the slot is empty and PLANE says so.  With it the
 * card holds one plane of render_plane.c's card, the glider DISCUS 3m on
 * the example's servo node with 5 of its 6 servos set, and their folders.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_plane.h"

#include <stdio.h>

#include "plane_card_rig.h"
#include "settings.h"

/** @brief The example's servo node, as sim_example.c binds it. */
#define SIM_NODE_ADDR "D4:F9:8D:12:5B:20 P"
#define SIM_NODE_NAME "rcbench-srv-5B20"  /**< see SIM_NODE_ADDR */

/**
 * @brief Servo @p id on @p key at node port @p port, as render_plane.c's
 *        rplane_fit() sets one.
 */
static void fit(plane_t *p, plane_key_t key, const char *id, unsigned port)
{
    (void)plane_set_servo(p, key, id, NULL);
    (void)plane_set_port(p, key, port, NULL);
}

/** @brief A group's goals, as rplane_goal() sets them. */
static void goal(plane_t *p, plane_group_t g, unsigned up, unsigned down,
                 unsigned mm)
{
    const plane_goals_t o = { { (uint16_t)up, (uint16_t)down }, 10u, 5u,
                              (uint16_t)mm };
    (void)plane_set_goals(p, g, &o);
}

void sim_plane_init(bool example)
{
    pcard_fresh();
    if (!example) {
        g_card.mounted = false;
        return;
    }
    /* render_plane.c's discus(), on this example's node. */
    static plane_t p;
    (void)plane_init(&p, PLANE_GLIDER);
    (void)plane_set_node(&p, SIM_NODE_ADDR, SIM_NODE_NAME);
    fit(&p, PLANE_K_AILERON_L1, "KST_X10-0000A", 1u);
    fit(&p, PLANE_K_FLAP_L1, "KST_X10-0000B", 2u);
    fit(&p, PLANE_K_FLAP_R1, "KST_X10-0000C", 3u);
    fit(&p, PLANE_K_AILERON_R1, "KST_X10-0000D", 4u);
    fit(&p, PLANE_K_ELEVATOR_1, "KST_X08-0000E", PLANE_PORT_NONE);
    goal(&p, PLANE_G_AILERONS, 200u, 120u, 45u);
    goal(&p, PLANE_G_FLAPS, 80u, 450u, 48u);
    pcard_plane("DISCUS 3m", &p);
    static const char *const k_id[] = {
        "KST_X10-0000A", "KST_X10-0000B", "KST_X10-0000C", "KST_X10-0000D",
        "KST_X08-0000E",
    };
    for (size_t i = 0u; i < sizeof(k_id) / sizeof(k_id[0]); ++i) {
        char path[48];
        (void)snprintf(path, sizeof(path), "Servos/%s", k_id[i]);
        pcard_dir(path);
    }
}

void sim_plane_frame(void)
{
    pcard_frame();
}
