/**
 * @file
 * @brief The servo node on the panel: the client of the `blec` task that
 *        runs srv_node.h over Bluetooth LE, the control task's liveness and
 *        stops for its keep-alive, and the frame task's glue to SETUP >
 *        WIRELESS > SERVO NODE.
 *
 * The control task hands in, every pass (panel_srv_panel()): the time of
 * the pass, whether a STOP is latched or touch is dead, and its stops and
 * errors counted.  The `blec` task sends the node a KEEPALIVE only while
 * that pass is younger than SRV_ALIVE_MS (100ms), with the STOP flag while
 * the panel stands stopped, and a STOP for each new stop or error.  A
 * servo node lost with an output live is an error of the panel
 * (panel_srv_errors()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bleuart.h"
#include "log_node.h"
#include "rcnode_tun.h"
#include "settings.h"
#include "srv_node.h"
#include "srv_win.h"

/**
 * @brief Set up the controller and its queue and hand it SETUP's values;
 *        before panel_blec_start().
 */
void panel_srv_start(void);

/**
 * @brief `blec` task: SETUP's values and commands, the panel's state and
 *        the Bluetooth state to the controller.
 * @param now The clock, ms.
 */
void panel_srv_blec_poll(uint32_t now);

/**
 * @brief `blec` task: one event the hub routed to the node's client.
 * @param e   The event.
 * @param now The clock, ms.
 */
void panel_srv_blec_event(const bleu_evt_t *e, uint32_t now);

/**
 * @brief `blec` task: the client's next action.
 * @param now The clock, ms.
 * @param out Receives it.
 * @return true when @p out holds one.
 */
bool panel_srv_blec_step(uint32_t now, bleu_act_t *out);

/**
 * @brief `blec` task: the view published for the frame task.
 * @param now The clock, ms.
 */
void panel_srv_blec_publish(uint32_t now);

/**
 * @brief A setting changed: SERVO NODE ON or the language to the task.
 * @param id The setting.
 */
void panel_srv_settings_changed(setting_id_t id);

/**
 * @brief A string setting changed: the bound node to the task.
 * @param id The setting.
 */
void panel_srv_text_changed(setting_text_id_t id);

/**
 * @brief Frame task: whether a run on a node port stands
 *        (servo_node_runs_scope()), published before the frame's servo
 *        commands go, so the run's first ARM already asks the RUN card.
 * @param on The run stands.
 */
void panel_srv_run_scope(bool on);

/**
 * @brief Frame task: the run the 2s hold here started without the node's
 *        card (servo_run_node_go()), published before panel_srv_run_scope().
 * @param go It, run 0 for none.
 */
void panel_srv_run_go(const srv_go_t *go);

/**
 * @brief Frame task: whether a run on a node port goes, SERVO's or SERVO
 *        NODE > TEST's: the channel stream then runs at 20 packets a
 *        second (srvn_req_win_steps()), so the run receives every 50ms
 *        sense window its stall row counts.
 * @param on A run goes.
 */
void panel_srv_win_fast(bool on);

/**
 * @brief Control task: whether a run whose file has node columns goes: the
 *        channel stream then runs at 20 packets a second, one packet a 50ms
 *        sense window, so a step of 2 in the file's `node window` is a
 *        window the file does not hold (log_node.h).
 * @param on Such a run goes.
 */
void panel_srv_win_log(bool on);

/**
 * @brief Control task: the stream's windows the reader has not had, oldest
 *        first, from the view `blec` last published, on a pass that writes
 *        rows (srv_win_log_pass()); on any other pass they wait.
 * @param c      The reader's place.
 * @param logged The pass writes rows.
 * @param out    Receives the windows; NULL passes all waiting (a run's
 *               start).
 * @param max    Its room.
 * @return The windows written.
 */
size_t panel_srv_log_windows(srv_win_cursor_t *c, bool logged,
                             log_node_t *out, size_t max);

/**
 * @brief Frame task: the view to SETUP and SETUP's commands to the task.
 * @param armed The bench is ARMED, or a switch to ARMED waits.
 */
void panel_srv_frame(bool armed);

/**
 * @brief Control task, every pass: the panel's state for the keep-alive.
 * @param live     The bench is ARMED, or a switch to ARMED waits: no scan.
 * @param stopped  A STOP is latched or touch is dead.
 * @param stop_seq Stops applied and errors acted on, counted.
 */
void panel_srv_panel(bool live, bool stopped, uint32_t stop_seq);

/**
 * @brief Control task: a servo node lost with an output live, an OFF it did
 *        not take or refused (srv_node_errors()), and a page
 *        tunnel session cut (panel_rio_errors()), counted.
 * @return The count; each new one is an error.
 */
uint32_t panel_srv_errors(void);

/**
 * @brief The OFFs of a servo node's port or rail asked at the panel, counted
 *        as each leaves the screen, before it goes to the node, and those
 *        pressed on the node's own screen, counted as its frame names them
 *        (srv_node_offs()).  Any task.
 * @return The count, modulo 2^32.
 */
uint32_t panel_srv_offs(void);

/**
 * @brief Any task: whether an OFF of the node is late
 *        (srv_node_off_late()): an output of it can be on, and nothing is
 *        armed until the node takes the OFF or its link ends.
 * @return true while one is.
 */
bool panel_srv_off_late(void);

/**
 * @brief Any task: whether a SERVO NODE > TEST run is past PREP, as the
 *        frame task last published it.  The render watchdog and the Dial's
 *        loss watch the bench while it is (panel_snode_watched()): a frame
 *        task that stops leaves it true.
 * @return true while it is.
 */
bool panel_srv_test_watched(void);

/**
 * @brief Frame task, each frame as screen commands are stamped: the touch
 *        stream's loss count and the last event taken, kept for TEST's ARM
 *        when a START hold was taken since the last call.
 * @param loss_gen The render loop's loss count.
 * @param consumed The last touch event it took.
 * @param seq      panel_srv_stop_seq() before the START was asked.
 */
void panel_srv_test_stamp(uint32_t loss_gen, uint32_t consumed, uint32_t seq);

/**
 * @brief Any task: the stops and the errors of the panel, one count, as the
 *        control task's last pump published it (panel_srv_panel()).  An ARM
 *        for the node asked before it moved is refused.
 * @return The count.
 */
uint32_t panel_srv_stop_seq(void);

/**
 * @brief `blec` task: the bytes of the node's long write, a SRV_TUN of the
 *        page tunnel (srv_tun.h).
 * @param a The BLEU_ACT_WRITE_EXT; a->h2 bytes are asked for.
 * @return The bytes, or NULL when the tunnel holds no write of that length.
 */
const uint8_t *panel_srv_blec_ext(const bleu_act_t *a);

/**
 * @brief `rio` task: carry @p n frames to the node's IOmcu through the page
 *        tunnel and wait for the job's end.  The `blec` task sends it as
 *        SRV_TUN writes in the KEEPALIVE's place (srv_tun.h's rules); this
 *        call blocks the calling task only.  One caller at a time.
 * @param f   The frames, 1 to SRV_TUN_JOB_MAX.
 * @param n   Their count.
 * @param ans Receives the answers.
 * @param got Receives their count.
 * @return srv_tun_status_t; SRV_TUN_NOT_SENT before panel_srv_start(),
 *         for a bad @p n, when the link's MTU fits no frame, or while an
 *         earlier job is still in hand; SRV_TUN_TIMEOUT when the job has
 *         not ended srv_tun_job_ms_max() + 1000ms after it was posted.
 */
uint8_t panel_srv_tun_run(const rcnode_tun_frame_t *f, uint16_t n,
                          rcnode_tun_frame_t *ans, uint16_t *got);

/**
 * @brief Any task: whether the tunnel stands (a node linked with INFO
 *        accepted, the stream running, SRV_TUN not refused) and the link's
 *        generation, one more for each time it came to stand.
 * @param gen Receives the generation; NULL is ignored.
 * @return true while it stands.
 */
bool panel_srv_tun_up(uint32_t *gen);

/**
 * @brief Control task: the alert for the newest of panel_srv_errors()'s
 *        errors (srv_err_pick()): an OFF the node did not take names the
 *        output, a page tunnel session cut (panel_rio_errors()), a servo
 *        node lost with an output on and the others their own line.
 * @return The text in the language showing.
 */
const char *panel_srv_alert(void);
