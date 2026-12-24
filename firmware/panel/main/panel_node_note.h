/**
 * @file panel_node_note.h
 * @brief What a servo node's port had before a run set it up, kept in the
 *        panel's flash (Non-Volatile Storage, NVS) until the port is back:
 *        a restart in between gives it back too (servo_node_prep.h).
 *
 * The note is written before the first change and taken out after the last,
 * both with the node's rail and ports read off.  One blob of SNP_NOTE_MAX
 * bytes at most, with its own check sum.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief Hands the stored note and the write's outlet to servo_run.h;
 *         after the settings, which open the storage. */
void panel_node_note_init(void);

/** @brief app_main, once a frame: what became of a port as a notice. */
void panel_node_note_frame(void);
