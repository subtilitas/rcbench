/**
 * @file render_plane_file.c
 * @brief The plane of the file RCBENCH_PLANE_FILE names, for PLANE's views
 *        (render_plane_int.h, render_plane_batch.c).
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_plane_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plane_file.h"
#include "settings.h"

/* Last: PLANE's own state and its limits. */
#include "../../shared/ui/plane/plane_batch_int.h"

/** @brief The positions the poses name, on the plane of a file; without one
 *         each is itself. */
static struct {
    bool        on;     /**< the plane is a file's */
    plane_key_t to[6];  /**< for k_posed's */
} s_map;

/** @brief The positions the poses name. */
static const plane_key_t k_posed[6] = {
    PLANE_K_AILERON_L1, PLANE_K_AILERON_R1, PLANE_K_ELEVATOR_1,
    PLANE_K_RUDDER_1, PLANE_K_ELEVATOR_2, PLANE_K_OTHER_1,
};

bool rplane_mapped(void) { return s_map.on; }

/** @brief The position a pose's @p key stands for on the plane shown. */
plane_key_t rplane_at(plane_key_t key)
{
    for (size_t i = 0u; s_map.on && i < 6u; ++i) {
        if (k_posed[i] == key) {
            return s_map.to[i];
        }
    }
    return key;
}

/** @brief The plane of the file RCBENCH_PLANE_FILE names, a plane.csv; its
 *         folder is its name.  Its servos in the batch's order stand for the
 *         poses' positions.
 *  @return the name; NULL without a file, or for one that does not read */
const char *rplane_file(plane_t *p)
{
    static char text[PLANE_FILE_MAX + 1u];
    static char name[FM_NAME_BUF];
    static plane_t work;
    const char *path = getenv("RCBENCH_PLANE_FILE");
    FILE *f = (path != NULL && path[0] != '\0') ? fopen(path, "rb") : NULL;
    if (f == NULL) {
        return NULL;
    }
    const size_t n = fread(text, 1u, sizeof(text) - 1u, f);
    (void)fclose(f);
    const plane_file_res_t r = plane_file_parse(text, n, p, &work);
    if (r.err != PLANE_FILE_OK) {
        fprintf(stderr, "render_plane: %s: line %u, error %d\n", path,
                (unsigned)r.line, (int)r.err);
        return NULL;
    }
    const char *end = strrchr(path, '/');
    const char *from = end;
    while (from != NULL && from > path && from[-1] != '/') {
        --from;
    }
    (void)snprintf(name, sizeof(name), "%.*s",
                   (end != NULL && end > from) ? (int)(end - from) : 5,
                   (end != NULL && end > from) ? from : "Plane");
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t have = plane_list(p, keys);
    p->run = (uint8_t)PLANE_RUN_NONE;   /* the poses start their own batch */
    p->batch = 0u;
    for (size_t i = 0u; i < have; ++i) {
        (void)plane_set_result(p, keys[i], PLANE_OPEN, "");
    }
    size_t to = 0u;
    s_map.on = true;
    for (size_t i = 0u; i < 6u; ++i) {
        s_map.to[i] = PLANE_K_NONE;
    }
    const size_t run = plane_batch_order(p, PLANE_RUN_LIMIT_RUN,
                                         PLANE_NODE_PORTS, keys);
    for (size_t i = 0u; i < run; ++i) {
        char dir[48];
        (void)snprintf(dir, sizeof(dir), "Servos/%s", p->pos[keys[i]].servo);
        rplane_card_dir(dir);
        if (to < 6u) {
            s_map.to[to++] = keys[i];
        }
    }
    if (to == 0u) {
        fprintf(stderr, "render_plane: %s: no servo on it\n", path);
        s_map.on = false;
        return NULL;
    }
    for (; to < 5u; ++to) {
        s_map.to[to] = s_map.to[0]; /* a pose names 5; the 6th is left out */
    }
    if (p->target == (uint8_t)PLANE_ON_NODE) {
        settings_set_text(SET_TEXT_SNODE_ADDR, p->node_addr);
        settings_set_text(SET_TEXT_SNODE_NAME, p->node_name);
    }
    return name;
}
