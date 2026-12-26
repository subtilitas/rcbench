/**
 * @file panel_log_rename.h
 * @brief panel_log_rename.c: RENAME LOG, and the logs closed last for the
 *        GRAPH keys.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/**
 * @brief RENAME LOG's request, run on the logger task when one waits: the
 *        MOTOR log closed last renamed under the card's job lock
 *        (panel_log_rename.c).
 */
void log_rename_serve(void);

/**
 * @brief RENAME LOG in the render loop: the record handed to MOTOR & ESC,
 *        its request handed to the logger and the answer back; and the
 *        MOTOR and SUPPL logs closed last handed to MOTOR & ESC's and
 *        SUPPLY's GRAPH (graph_key.h).  No card call is made here.
 */
void motor_log_ui_service(void);
