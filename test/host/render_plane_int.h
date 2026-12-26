/**
 * @file render_plane_int.h
 * @brief What the two files of PLANE's views share: render_plane.c, the card
 *        and the pages that set a plane up, and render_plane_batch.c.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_PLANE_INT_H
#define RCBENCH_RENDER_PLANE_INT_H

#include <stddef.h>

#include "plane.h"
#include "plane_screen.h"

/** @brief The bound node's address. */
#define NODE_ADDR "A0:B1:C2:7F:3A:10 P"
/** @brief The name rcnode_name() gives a servo node of this address. */
#define NODE_NAME "rcbench-srv-3A10"

/** @brief Frames with the card's requests run.  @param n how many */
void rplane_frames(int n);

/** @brief A plane with its file on the card.
 *  @param name its folder  @param p the plane */
void rplane_card_plane(const char *name, const plane_t *p);

/** @brief A folder on the card.  @param path its path */
void rplane_card_dir(const char *path);

/** @brief A file on the card.
 *  @param path its path  @param bytes what it holds  @param n how many */
void rplane_card_put(const char *path, const char *bytes, size_t n);

/** @brief A tap on the middle of a control, no frame after it.
 *  @param id the control  @param arg its argument */
void rplane_press(plane_ctl_id_t id, int arg);

/** @brief A tap and what the card answers.
 *  @param id the control  @param arg its argument */
void rplane_tap(plane_ctl_id_t id, int arg);

/** @brief A servo and its port.
 *  @param p the plane  @param key the position  @param id the servo
 *  @param port from 1; PLANE_PORT_NONE */
void rplane_fit(plane_t *p, plane_key_t key, const char *id, unsigned port);

/** @brief Goals for a group, RESERVE 10% and TOLERANCE 0.5°.
 *  @param p the plane  @param g the group  @param up up, 0.1°
 *  @param down down, 0.1°  @param mm the surface's length */
void rplane_goal(plane_t *p, plane_group_t g, unsigned up, unsigned down,
                 unsigned mm);

/** @brief A plane of the list opened by its name.  @param name its name */
void rplane_open(const char *name);

/** @brief The position a pose's @p key stands for on the plane shown.
 *  @param key the pose's  @return the plane's; PLANE_K_NONE for none */
plane_key_t rplane_at(plane_key_t key);

/** @brief The plane of the file RCBENCH_PLANE_FILE names, a plane.csv; its
 *         folder is its name.  Its servos in the batch's order stand for the
 *         poses' positions.
 *  @param p gets the plane, without results
 *  @return the name; NULL without a file, or for one that does not read */
const char *rplane_file(plane_t *p);

/** @brief Whether the plane shown is that file's.  @return true then */
bool rplane_mapped(void);

/** @brief The batch's plane on the card: a file's, or a motor plane with 5
 *         servos on 4 ports.  @return its name */
const char *rplane_batch_plane(void);

/** @brief The plane of a batch on a servo node, on the card: a file's, or a
 *         glider with 9 servos on S1 to S9 and one without a port.
 *  @return its name */
const char *rplane_node_plane(void);

/** @brief A view of a batch: its RUNS page by taps, a step posed.
 *  @param what the view behind "batch-"  @param name the plane, on the
 *         card */
void rplane_pose_batch(const char *what, const char *name);

/** @brief A step of a batch about one servo.
 *  @param what "first-", "last-" or "fifth-" and the step
 *  @return false for another view */
bool rplane_pose_single(const char *what);

/** @brief A page of FINE CENTER over a batch's card.
 *  @param what the view behind "batch-fine-" */
void rplane_pose_fine(const char *what);

/** @brief A view of a batch's SUMMARY.  @param what the view behind "sum-":
 *         "node-" for a plane on a servo node, the run, what is wrong, the
 *         page */
void rplane_pose_sum(const char *what);

#endif
