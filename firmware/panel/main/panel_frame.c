/**
 * @file
 * @brief The render loop, from app_main once the tasks are running.
 *
 * What the control task published goes into the screens; touch, into the
 * router; the screens' commands, back to the control task; then one frame
 * is drawn and flipped, and panel_perf.c accounts it for the console: every
 * 300 frames the frame rate, the panel's own refresh and the touch losses,
 * then the draw, wait and turn times on the screen shown, and every stack
 * and the internal heap whose lowest figure fell.  panel_frame_loop() does
 * not return.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include "analyser_pass.h"
#include "bench_loss.h"
#include "bench_state.h"
#include "bind_link.h"
#include "busfault_screen.h"
#include "dial_ctl.h"
#include "display.h"
#include "esc_stick_panel.h"
#include "esc_wire_panel.h"
#include "flash_gate.h"
#include "hitec_move.h"
#include "hitec_panel.h"
#include "knob.h"
#include "link_pages_bench.h"
#include "log_writer.h"
#include "motor_screen.h"
#include "node_balance.h"
#include "outputs.h"
#include "outputs_pages.h"
#include "outputs_screen.h"
#include "overview_screen.h"
#include "panel.h"
#include "pack_watch.h"
#include "panel_arm.h"
#include "panel_art.h"
#include "panel_band.h"
#include "panel_bench.h"
#include "panel_boot.h"
#include "panel_c6.h"
#include "panel_cmd.h"
#include "panel_control.h"
#include "panel_control_settings.h"
#include "panel_cu_images.h"
#include "panel_frame.h"
#include "panel_la.h"
#include "balance_screen.h"
#include "panel_ang.h"
#include "panel_limit.h"
#include "panel_link.h"
#include "panel_log_rename.h"
#include "panel_outputs.h"
#include "panel_pair.h"
#include "panel_node_note.h"
#include "panel_poll.h"
#include "panel_ports.h"
#include "panel_render.h"
#include "panel_bustel.h"
#include "panel_rx.h"
#include "panel_samples.h"
#include "panel_sbus.h"
#include "panel_sense.h"
#include "panel_services.h"
#include "panel_servo_orig.h"
#include "panel_rio_bind.h"
#include "panel_settings.h"
#include "panel_srv.h"
#include "panel_bal.h"
#include "panel_devimg.h"
#include "panel_devupd.h"
#include "panel_dial.h"
#include "panel_pnode.h"
#include "panel_imu.h"
#include "panel_print.h"
#include "panel_rio_prog.h"
#include "panel_rio.h"
#include "panel_prnfetch.h"
#include "panel_perf.h"
#include "panel_plane.h"
#include "panel_sbk.h"
#include "panel_scan.h"
#include "panel_servo.h"
#include "panel_snode.h"
#include "panel_stop.h"
#include "panel_supply.h"
#include "panel_supply_ask.h"
#include "panel_touch.h"
#include "panel_update.h"
#include "panel_updrun.h"
#include "prog5v_box.h"
#include "prog_hold.h"
#include "sense_map_link.h"
#include "servo_node_drive.h"
#include "panel_shot.h"
#include "panel_trial.h"
#include "pdmini.h"
#include "picker_screen.h"
#include "port_name.h"
#include "prog_choice.h"
#include "prog_node.h"
#include "servo_node_runs.h"
#include "esc_wire_node.h"
#include "scan_flow.h"
#include "sensors_rows.h"
#include "servo_link.h"
#include "screen_dim.h"
#include "servo_angle.h"
#include "servo_screen.h"
#include "servo_source.h"
#include "servo_test_io.h"
#include "settings.h"
#include "settings_screen.h"
#include "settings_sensors.h"
#include "shot_gate.h"
#include "splash_screen.h"
#include "start_reason.h"
#include "stop_hold.h"
#include "supply.h"
#include "supply_link.h"
#include "supply_screen.h"
#include "touch.h"
#include "ui_alert_slot.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_setlist.h"
#include "ui_board.h"
#include "ui_text.h"
#include "wireless_srv.h"

_Static_assert(SCAN_LINE_MAX == SERVO_SCAN_LINE_MAX,
               "the scanner's line (scan_line.h) is the scan flow's line "
               "(servo_active.h): scan_flow_pull() takes it whole");

/**
 * @brief A link that was up and stopped, said on the panel rather than on a console.
 *
 * The panel has no console an operator can reach while the bench runs: the
 * board sits beside the bench with no computer on its USB (Universal Serial
 * Bus) sockets.  A fault that only a console can explain is one nobody in
 * the field can report.
 *
 * Four seconds, not one: the link drops for a poll now and then, and a screen
 * that took over on every blip would be a screen operators learn to dismiss.
 */
#define LINK_LOST_SCREEN_MS 4000u

/**
 * @brief The programmers on a servo node port, every frame: SERVO's target,
 *        the ESC wire and YGE pages' node ports and the node's frame to the
 *        node halves, their judgment to the KST, HITEC, ESC wire and YGE
 *        screens (prog_node.h, esc_wire_node.h, panel_rio_prog.h).
 */
static void prog_node_frame(void)
{
    static rio_prog_pub_t pub;   /* frame task only: off its stack */
    const srv_view_t *v = wireless_srv_view();
    const bool fresh = v != NULL && v->fresh;
    panel_rio_prog_node((uint8_t)prog_node_k(), fresh ? v->f.board : 0u,
                        fresh && v->f.arm != RCNODE_SRV_SAFE,
                        prog_node_port_on());
    panel_rio_prog_pub(&pub);
    prog_node_set(pub.why, pub.held);
    /* LIMIT RUN and RUDDER AUTO on a node port end on a session cut. */
    servo_node_runs_sessions(panel_rio_errors()
                             + panel_rio_prog_pulse_errors());
    /* The ESC wire and YGE pages' node ports, the same way. */
    static rio_esc_pub_t epub;   /* frame task only: off its stack */
    panel_rio_prog_esc_node((uint8_t)esc_wire_node_k(false),
                            (uint8_t)esc_wire_node_k(true),
                            fresh && v->pw_fresh ? v->pw.bec : 0u);
    panel_rio_prog_esc_pub(&epub);
    const esc_wire_node_judge_t ej = { epub.esc_why, epub.esc_held,
                                       epub.esc_pins };
    const esc_wire_node_judge_t yj = { epub.yge_why, epub.yge_held,
                                       epub.yge_pins };
    esc_wire_node_set(&ej, &yj, fresh ? v->f.board : 0u);
}

gfx_canvas_t *panel_canvas(void)
{
    if (display_take_repaint()) {
        ui_router_invalidate();
    }
    if (display_take_turn_alert()) {
        ui_router_set_alert(TR(ALERT_ROTATION_OFF));
    }
    return display_canvas();
}

/** @brief The render loop (panel_frame.h).  Does not return. */
void panel_frame_loop(void)
{
    uint32_t last_us = (uint32_t)esp_timer_get_time();
    bool     was_armed = false;
    uint32_t last_stops = 0;
    uint32_t last_pressed = 0;
    uint32_t last_resets = 0;
    uint32_t outage_shown = 0;   /* whose link-lost screen has had its turn */
    /* The contact breaks the reset's hold has answered. */
    unsigned stop_breaks_seen = atomic_load(&s_touch_breaks);

    panel_shot_init();

    for (;;) {
        /* A pass, for the control task's watchdog: a counter that stands
         * still for FRAME_WATCH_MS on an ARMED bench or under a live supply
         * output is a stop (frame_watch.h). */
        render_progress();
        const uint32_t us = (uint32_t)esp_timer_get_time();
        const float dt_s = (float)(us - last_us) / 1e6f;
        last_us = us;
        /* The clock the supply's readings are stamped with, for the servo
         * test's timing, before this frame's samples. */
        servo_screen_clock(now_ms());

        /*
         * What the bench is, before this frame's touch is dispatched.
         *
         * A press dispatched below can command a position, and the screens
         * decide what a command means from whether the bench is armed: an arm
         * discards what was held before it, so learning of the arm after the
         * press would throw away a position issued after it and leave the
         * screen showing nothing driven while the panel held one.
         */
        bool     armed_now;
        bool     arm_wanted_now;
        bool     supply_now;
        /* Before anything a link-up recorded is read: the monitors' set-up
         * this frame publishes is of that link-up (sense_gate.h). */
        const unsigned sense_up_now = sense_frame_begin();
        uint32_t supply_gen_now;
        uint32_t stops_now;
        uint32_t pressed_now;
        uint32_t arm_gen_now;
        uint32_t arm_refused_now;
        bool     link_now;
        servo_source_id_t servo_source_now;
        uint32_t servo_changes_now;
        snap_lock();
        link_now       = s_snap.link_up;
        servo_source_now = s_snap.servo_source;
        servo_changes_now = s_snap.servo_source_changes;
        const servo_source_why_t servo_why_now = s_snap.servo_source_why;
        const servo_source_why_t servo_dropped_now =
            s_snap.servo_source_dropped;
        const uint32_t servo_dropped_at_now = s_snap.servo_source_dropped_at;
        armed_now      = s_snap.armed;
        const uint8_t armed_roles_now = armed_now ? s_snap.armed_roles : 0u;
        const rpm_limit_out_t throttle_now = s_snap.throttle;
        arm_wanted_now = s_snap.arm_wanted;
        supply_now     = s_snap.supply.output;
        supply_gen_now = s_snap.supply_gen;
        /* The ports' 5V as this frame begins, and the newest ON of it. */
        const uint32_t psup_gen_now = atomic_load(&s_psup_gen);
        const uint16_t faults_now = s_snap.faults;
        const bool     simulated_now = bench_state_simulated(&s_snap.bench)
                                       && !s_snap.cu.active;
        const bool     cu_active_now = s_snap.cu.active;
        const bool     psup_now     = prog5v_box_on();
        stops_now      = s_snap.stops;
        pressed_now    = s_snap.pressed;
        arm_gen_now    = s_snap.arm_gen;
        arm_refused_now = s_snap.arm_refused;
        snap_unlock();
        /* The STOP releases as this frame begins: the commands it flushes
         * carry this count, whatever the control task does meanwhile. */
        const uint32_t resets_now = atomic_load(&s_stop_resets);
        s_render_resets = resets_now;
        s_render_pressed = pressed_now;
        /* The throttle sent, before a press on BASELINE in this frame: the
         * run begins at it. */
        node_balance_output(throttle_now.out);
        motor_screen_set_limit(&throttle_now);
        /* Whether this frame found the touch stream broken; an arm is
         * acknowledged only by a frame that did not.  See the end of the
         * frame. */
        bool frame_lost = false;
        const knob_turn_t knob_turn = knob_take();

        /*
         * A stop ends any hold under way and drops an arm it has already
         * produced, on both screens.
         *
         * Counted rather than watched for an edge.  The latch says only that
         * a stop is in force, so a second STOP during a hold begun after the
         * first one changes nothing about it, and that hold would run to
         * completion and clear the latch.  Every stop is an event here, and
         * touch that stops answering is counted as one.
         */
        /* A STOP latch's release the same way: a hold begun while the STOP
         * stood is one the latch refused, and it does not complete into an
         * arm or an ON after the reset. */
        if (stops_now != last_stops || resets_now != last_resets) {
            motor_screen_cancel_arm();
            /* Every stop of them one an operator pressed: STOPPED, and no
             * error's end, for a servo run. */
            servo_screen_stop_pressed(stops_now != last_stops
                                      && stops_now - last_stops
                                             == pressed_now - last_pressed);
            servo_screen_cancel_arm();
            supply_screen_cancel_on();
        }
        /* The stick run's hold sees a stop through its own count below;
         * a release it is told of here. */
        if (resets_now != last_resets) {
            esc_stick_panel_stop_released();
        }
        last_stops  = stops_now;
        last_pressed = pressed_now;
        last_resets = resets_now;
        /* A refused ARM returns the screen that asked to SAFE, once its
         * stamp is the one it waits on; any other stamp, and the same one
         * again, changes nothing (ui_value_refused()).  The alert that says
         * why is the control task's.  No latch moves. */
        motor_screen_arm_refused(arm_refused_now);
        servo_screen_arm_refused(arm_refused_now);
        analyser_pass_arm_refused(arm_refused_now);
        esc_stick_panel_arm_refused(arm_refused_now);
        esc_stick_panel_on_refused(atomic_load(&s_supply_ons_refused));
        /* And a stick run on MOTOR & ESC > PROGRAM, which ends on a stop,
         * a disarm or a link that went, and steps on the frame's time.
         * The pressed count tells an operator's STOP from the bench's
         * own. */
        /*
         * Each screen is told whether the bench is armed for its own role:
         * an arm covers the role of the screen that asked for it (MOTOR & ESC
         * and its stick run the throttle, SERVO the surfaces), and a
         * bench armed for the other role is a disarmed one to it.
         */
        const bool motor_armed_now =
            (armed_roles_now & OUT_ROLE_BIT(OUT_ROLE_THROTTLE)) != 0u;
        const bool servo_armed_now =
            (armed_roles_now & OUT_ROLE_BIT(OUT_ROLE_SURFACE)) != 0u;
        /* The node's ARM card for a run on its outputs: ESC STICK waits
         * on the pair's own deadline while it waits. */
        _Static_assert((int)PAIR_WAITS_NONE == (int)ESC_STICK_NODE_NONE
                       && (int)PAIR_WAITS_CARD == (int)ESC_STICK_NODE_CARD
                       && (int)PAIR_WAITS_ARMED == (int)ESC_STICK_NODE_ARMED,
                       "the pair's waits are the stick run's");
        esc_stick_panel_node_card(panel_pair_waits());
        esc_stick_panel_bench(now_ms(), motor_armed_now, stops_now,
                                pressed_now, link_now);
        /* The phase tap's readout for the run's page, copied under the
         * lock from the snapshot. */
        snap_lock();
        esc_stick_panel_tone(&s_snap.tone);
        snap_unlock();
        /* And the servo programmer on SERVO.  The settings first: a command
         * is judged by the target its page showed, or a newer one. */
        control_settings_publish();
        prog_asked_frame();
/// @cond X_MACRO
#define PROG_UI(name, NAME, panel, kind, wait) name##_ui_service();
        PROG_FAMILIES(PROG_UI)
#undef PROG_UI
/// @endcond
        rx_ui_service();
        bustel_ui_service();
        motor_log_ui_service();

        /* The slider follows the bench: a disarm returns the command to
         * zero, so the control the operator picks up next is at zero too. */
        if (was_armed && !motor_armed_now) {
            motor_screen_set_throttle(0.0f);
            motor_cmd_t follow;
            (void)motor_screen_poll_cmd(&follow);   /* not a command */
        }
        was_armed = motor_armed_now;
        /* The arm state the plot was last told, so the arm edge is seen here
         * rather than inferred from was_armed, which several other things
         * above already consume. */
        static bool motor_armed;
        /*
         * The arm edge before this frame's samples and the disarm edge after
         * them, so a queued sample lands on the side of the run boundary it
         * was captured on.  The queue holds SAMPLE_Q_LEN samples, and this
         * ordering is what decides where a run's trace begins and ends: the
         * arm clears the plot, so an arm reported after the drain would wipe
         * the samples the drain had just recorded into the new run.
         *
         * What this does not cover: a run that both arms and disarms between
         * two frames is never seen armed here, so it leaves no trace at all.
         * That is a run shorter than one frame, about 17ms at 60Hz.
         */
        if (motor_armed_now && !motor_armed) {
            /*
             * A run starts at the arm, so what the queue is holding from
             * before it is not part of it.  Dropped rather than pushed: the
             * queue can hold SAMPLE_Q_LEN samples, 400ms at
             * PANEL_SAMPLE_HZ, and without this the first 400ms of a run's
             * trace would be readings taken while the bench was not driving.
             */
            bench_state_t stale;
            while (xQueueReceive(s_sample_q, &stale, 0) == pdTRUE) { }
        }
        if (motor_armed_now) {
            motor_screen_set_armed(true);
        }
        motor_armed = motor_armed_now;
        /* One sample, one plot column, however many frames it took to get
         * here: the queue holds what this loop was too busy to draw. */
        bench_state_t queued;
        while (xQueueReceive(s_sample_q, &queued, 0) == pdTRUE) {
            motor_screen_push(&queued);
        }
        if (!motor_armed_now) {
            motor_screen_set_armed(false);
        }
        /* A node target: the session on the node, its refusals and its
         * sweep's acknowledgements (panel_snode.h). */
        panel_snode_frame();
        servo_screen_set_armed(panel_snode_armed(servo_armed_now));
        servo_screen_set_bench_armed(armed_now);
        {
            /*
             * Whether the screen's frame rate reached the pins, and the
             * drive it reached: one pair, for the note that names both.
             * The control task (core 1) stores the rate reset of a TARGET
             * change before the new drive (prog_link_service(), the
             * link-up), and a rate that lands on the new target after it.
             * This core reads the drive, the rate, then the drive again,
             * every access sequentially consistent: the same drive on
             * both sides of the rate means the two held together at the
             * rate's load, so the note never pairs a rate with a target it
             * was not stored for.  A drive that moves on every try keeps
             * the screen's last pair for this frame.
             */
            unsigned drive = atomic_load(&s_drive);
            unsigned r = 0u;
            bool paired = false;
            for (int k = 0; k < 3 && !paired; ++k) {
                r = servo_link_rate_shown();
                const unsigned again = atomic_load(&s_drive);
                paired = again == drive;
                drive = again;
            }
            if (paired) {
                servo_screen_rate((servo_rate_state_t)(r >> 16),
                                  (uint16_t)(r & 0xFFFFu));
                servo_screen_set_drive((uint8_t)(drive >> 8),
                                       (uint8_t)(drive & 0xFFu),
                                       (drive & DRIVE_PWM_BIT) != 0u);
            }
            /* A node target's are its port's (servo_node_drive.h). */
            servo_screen_set_sweep(
                servo_node_drive_surfaces(servo_link_sweep_able()));
            servo_screen_set_surfaces(
                servo_node_drive_surfaces(servo_link_surfaces()));
            /* What the tester drives and whether the port renders its
             * pulse, to the control task; the port's pin, to both views of
             * the binding, from one read. */
            /* On the rbmod carrier the chosen port once its FUNC reads
             * SERVO PWM, and its pulse only with the PROG 5V on
             * (prog_choice.h); the settings as they are elsewhere. */
            prog_choice_set_far_minor(far_minor());
            /* The carrier's version first: it renumbers the ports. */
            if (board_rev_frame(armed_now || arm_live_or_coming() || supply_now
                                || supplies_live_or_coming())) {
                settings_screen_invalidate();
                outputs_screen_invalidate();
            }
            /* What names a port is drawn again when its name moves: the
             * version read, the board, the IOmcu's port order. */
            static unsigned names;      /* the UI task's alone */
            if (port_name_moved(&names)) {
                ui_router_invalidate();
            }
            prog_choice_tick(now_ms());
            prog_node_frame();
            atomic_store(&s_prog_want_target,
                         (unsigned)prog_choice_want_target());
            atomic_store(&s_prog_want_pwm, prog_choice_want_pwm());
            prog_ports_to_screens();
            motor_screen_set_throttle_pins(atomic_load(&s_throttle_pins),
                                           atomic_load(&s_throttle_pins_known));
            motor_screen_set_throttle_protocol(
                (uint8_t)atomic_load(&s_throttle_proto));
            servo_screen_set_pins(atomic_load(&s_servo_pins),
                                  atomic_load(&s_servo_pins_known));
            servo_screen_set_pin_protocol(
                (uint8_t)atomic_load(&s_servo_proto));
            {
                uint16_t sb_frames = 0u, sb_not_sent = 0u;
                const bool sb_known = sbus_counts(&sb_frames, &sb_not_sent);
                servo_screen_set_sbus_counts(sb_known, sb_frames, sb_not_sent);
                servo_screen_set_sbus_scale_old(sbus_scale_old());
            }
            /* On the carrier the INA3221 channel read at 1kHz is the rail
             * of those pins: a new rail is a new map. */
            if (settings_sensors_set_tester_rail(
                    ui_board_tester_rail(atomic_load(&s_servo_pins)))) {
                publish_sense();
            }
            servo_screen_set_enc_held(atomic_load(&s_enc_held));
            settings_screen_set_unheld(
                (uint16_t)atomic_load(&s_sense_unheld),
                (uint8_t)atomic_load(&s_tone_unheld));
            sensors_rows_set_status((uint16_t)atomic_load(&s_sense_parts));
            sensors_rows_set_i228((sens_part_t)atomic_load(&s_sense_i228));
            sensors_rows_set_limits((uint16_t)atomic_load(&s_sense_limits));
            servo_screen_set_position_ms(servo_link_position_ms());
            if (drive_moved_take()) {
                servo_screen_drive_refused();
            }
            if (servo_link_take_sweep_refused()) {
                servo_screen_sweep_refused();
            }
            uint16_t pause_seq = 0u;
            if (servo_link_take_hold_lost(&pause_seq)) {
                servo_screen_released(pause_seq);
            }
            /* The pause's phase before a resume that rebases on it. */
            uint32_t kept_ms = 0u;
            if (servo_link_take_sweep_held(&pause_seq, &kept_ms)) {
                servo_screen_sweep_held(pause_seq, kept_ms);
            }
            if (servo_link_take_sweep_start()) {
                /* The control task's stamps first, then the clock. */
                const servo_link_start_t st = servo_link_sweep_start();
                const uint32_t now = now_ms();
                servo_screen_sweep_started(st.start_seq, now - st.start_ms,
                                           st.from, now - st.frozen_ms);
            }
        }

        /*
         * The supply's run, bounded by each sample's own output: a sample
         * taken with it on starts or continues the run, one taken with it
         * off ends it before its readings are shown.  The snapshot's edge
         * cannot place them, because the control task steps the supply
         * inside an exchange's wait and publishes the snapshot only after.
         * supply_seen is the output the newest sample reported.
         */
        static bool supply_seen;
        /* Which supply the control task drives: the screen's header, caps
         * and the menu's badge follow it. */
        static bool supply_real_shown;
        static unsigned supply_vcap_shown;
        const bool supply_real = atomic_load(&s_supply_real);
        /* The PD mini is given no more than its input less PDMINI_CAP_MV:
         * the screen's voltage cap follows the input as the page reads it,
         * moved only on a change of 100mV or more. */
        unsigned vcap = 0u;
        if (supply_real) {
            const unsigned vin = atomic_load(&s_supply_vin_mv);
            /* 0 is an input not read: the full range.  Any other input
             * gets the cap the driver writes, floor included. */
            vcap = (vin == 0u) ? PDMINI_V_MAX_MV : pdmini_cap_mv(vin);
        }
        const unsigned vcap_moved = (vcap > supply_vcap_shown)
                                        ? vcap - supply_vcap_shown
                                        : supply_vcap_shown - vcap;
        if (supply_real != supply_real_shown || vcap_moved >= 100u) {
            supply_real_shown = supply_real;
            supply_vcap_shown = vcap;
            supply_caps_t pdmini = SUPPLY_CAPS_PDMINI;
            if (vcap != 0u) {
                pdmini.v_max = (float)vcap / 1000.0f;
            }
            const supply_caps_t pps = SUPPLY_CAPS_PPS_DEFAULT;
            supply_screen_set_caps(supply_real ? &pdmini : &pps);
            supply_screen_set_model(!supply_real);
            overview_screen_set_supply_real(supply_real);
        }
        {
            const supply_wiring_t wiring = pdmini_wiring();
            supply_screen_set_pins(wiring.tx, wiring.rx);
        }
        supply_screen_set_baud(supply_real ? atomic_load(&s_supply_baud)
                                           : 0u);
        /* The angle source: the AS5600's readings as the control task
         * queued them, or with ANGLE SOURCE IMU or NODE the IMU's or the
         * angle node's, each once, and the AS5600's then dropped.  The
         * IMU's view and commands (imu_view.h) go first, so the reading is
         * this frame's. */
        panel_imu_frame();
        /* The label printer's requests out and its view in. */
        panel_print_frame();
        const int src = settings_get_int(SET_ANGLE_SOURCE);
        const bool imu_src = src == (int)SERVO_ANGLE_IMU;
        const bool nod_src = src == (int)SERVO_ANGLE_NODE;
        static int s_src_was = (int)SERVO_ANGLE_AS5600;
        const bool src_fresh = src != s_src_was;
        servo_test_enc_t enc;
        if (!imu_src && !nod_src && src_fresh) {
            /* Back to the AS5600: none until its next reading, which a
             * connected part sends within its 40ms poll, so the IMU's or
             * the node's last state does not stand under the AS5600's
             * name. */
            memset(&enc, 0, sizeof(enc));
            enc.taken_ms = now_ms();
            servo_screen_encoder(&enc);
        }
        s_src_was = src;
        while (xQueueReceive(s_enc_q, &enc, 0) == pdTRUE) {
            if (!imu_src && !nod_src) {
                servo_screen_encoder(&enc);
            }
        }
        /* Two at most: a stale stretch, then the reading that ended it.
         * A turn from one to the other hands the new source's state at
         * once. */
        for (int i = 0; i < 2 && imu_src
                        && panel_imu_angle(src_fresh && i == 0, &enc); ++i) {
            servo_screen_encoder(&enc);
        }
        for (int i = 0; i < 2 && nod_src
                        && panel_ang_angle(src_fresh && i == 0, &enc); ++i) {
            servo_screen_encoder(&enc);
        }
        /* The servo rail's meter, then the INA3221's CH1 windows, each
         * once with the meter of its poll: the SERVO screen's CURRENT row,
         * line and plot show the meter's reading, and a servo test reads
         * the meter it started with.  Why the INA3221 last stopped being
         * the meter goes in ahead of each, so a run that ends on the
         * change names the condition. */
        servo_screen_source_why(servo_why_now);
        servo_screen_source_dropped(servo_dropped_now, servo_dropped_at_now);
        servo_screen_source(servo_source_now, servo_changes_now);
        servo_win_item_t win;
        while (xQueueReceive(s_win_q, &win, 0) == pdTRUE) {
            servo_screen_source_dropped(win.dropped, win.dropped_at);
            servo_screen_window(&win.win, win.source, win.changes);
        }
        /* The pulse COMMANDED shows and the angle MEASURED shows, for a
         * SERVO run's rows: one word, so the control task reads the two as
         * one. */
        {
            uint16_t us  = 0u;
            float    deg = 0.0f;
            const bool have_us  = servo_screen_log_pulse(&us);
            const bool have_deg = servo_screen_log_angle(&deg);
            atomic_store(&s_servo_log,
                         log_servo_pack(have_us, us, have_deg, deg));
        }
        supply_item_t sup_item;
        while (xQueueReceive(s_supply_q, &sup_item, 0) == pdTRUE) {
            const supply_state_t sup = sup_item.st;
            supply_screen_set_output(sup.output);
            supply_screen_push(&sup);
            /* And the SERVO screen's servo test and, while the supply is
             * the servo rail's meter, its live power plot. */
            servo_screen_source_dropped(sup_item.dropped,
                                        sup_item.dropped_at);
            servo_screen_supply_at(&sup, sup_item.source, sup_item.changes);
            /* And a stick run, whose power rules judge every reading. */
            esc_stick_panel_supply(&sup);
            supply_seen = sup.output;
        }
        /* The INA3221 channel in the ESC's supply line: a stick run's beeps
         * where the phase tap does not run. */
        stick_meter_item_t meter;
        while (xQueueReceive(s_meter_q, &meter, 0) == pdTRUE) {
            esc_stick_panel_meter(meter.channel, meter.window, meter.max_ma,
                                  meter.current);
        }
        /* The simulated ESC follows the run, while the model is the
         * supply; see escsim_load(). */
        atomic_store(&s_escsim_runs, (unsigned)esc_stick_panel_runs());
        atomic_store(&s_escsim_profile,
                     (uintptr_t)esc_stick_panel_profile());

        /* Whether the screenshot's popup may stand, before this frame's
         * touch: it closes on the frame the bench stops being idle. */
        const panel_shot_in_t shot_in = {
            .armed = armed_now, .arm_wanted = arm_wanted_now,
            .supply_now = supply_now, .supply_seen = supply_seen,
            .psup_now = psup_now, .link_up = link_now,
            .simulated = simulated_now, .cu_active = cu_active_now,
            .faults = faults_now,
        };
        shot_facts_t idle_facts;
        panel_shot_frame(&shot_in, &idle_facts);

        if (drain_touch(stops_now, &idle_facts)) {
            frame_lost = true;
        }

        /* What the screens decided, back to the control task. */
        /*
         * A command is taken from its screen before it is queued, so a queue
         * that refused it would drop it for good -- a disarm among them.  The
         * send waits briefly and, if the queue is still full, drops the
         * OLDEST entry rather than this one: the newest throttle position and
         * a disarm both matter more than a stale step.
         */
        /* What the IOmcu says its outputs are, and what became of the
         * last write.  Screen state stays app_main's; the control task only
         * leaves values behind. */
        /* The flag is read inside the lock that guards the value it refers
         * to.  Testing it outside would let this task cache it and miss a
         * binding the control task had just read off the wire. */
        static bind_reading_t got;      /* app_main only */
        static bool got_read;           /* app_main only */
        static uint8_t got_throttle;    /* app_main only */
        bool have = false;
        if (xSemaphoreTake(s_snap_lock, 0) == pdTRUE) {
            have = s_outputs_read_fresh;
            if (have) {
                got = s_outputs_read;
                s_outputs_read_fresh = false;
            }
            xSemaphoreGive(s_snap_lock);
        }
        if (have) {
            /*
             * Both views of one binding: whichever is on screen, the other is
             * showing the same thing when the operator reaches it.
             *
             * The outputs screen first, and the picker takes what came out of
             * it rather than what came off the wire.  The outputs screen
             * holds the selected protocol -- the picker's list selects
             * through it -- and an empty page carries no protocol at all, so
             * handing the picker the raw read would leave it on OFF and
             * unable to add a pin, however the outputs screen had
             * reconciled it.
             */
            outputs_screen_set_reading(&got);
            picker_screen_set_binding(outputs_screen_binding());
            /* RUN on ESC STICK moves the throttle pins: none bound, or
             * no binding read, is a run refused with the reason. */
            got_read = got.state == BIND_READ_OK;
            got_throttle = got_read
                ? outputs_role_channels(got.slots, got.cfg, OUT_ROLE_THROTTLE)
                : 0u;
        }
        esc_stick_panel_set_throttle(got_read, got_throttle);
        esc_wire_panel_read_binding(got.slots, got.cfg, got_read);
        /* A pick in either list writes nothing and so reads nothing back:
         * the picker follows the outputs screen's selection, and whether
         * the binding is one a read confirmed, every frame. */
        picker_screen_follow(outputs_screen_binding()->proto,
                             outputs_screen_editable());
        /* A drawing a link-up edge published or withdrew, shown now and not
         * on the picker's next visit. */
        drawing_follow();
        const int last_write = atomic_load(&s_outputs_result);
        outputs_screen_set_result((outputs_result_t)(last_write & 0xFF));
        outputs_screen_set_why((uint8_t)(last_write >> 8));
        /* The servo node's IOmcu, for OUTPUTS' node view. */
        panel_rio_bind_frame();
        panel_node_note_frame();

        flush_screen_commands(stops_now);
        /* The active servo to the logger before a test's OPEN goes, a
         * console line and a NEW ID's answer. */
        panel_servo_frame();
        test_lines_service();
        /* An ON the supply screen sent and the control task dropped -- stale,
         * or lost to a full queue -- stops counting as live there. */
        supply_screen_set_on_coming(supply_live_or_coming());
        /* The same for the PROG 5V box: its button reads PROG 5V OFF
         * while an ON it asked is on its way. */
        prog5v_box_set_on_coming(prog5v_live_or_coming());
        /* A servo test's end and the set points it put back, whichever
         * screen is up: after this frame's OFF went and its samples. */
        servo_screen_service();
        /*
         * Whether a STOP is on screen to press.  The control task hit-tests
         * the band's rectangle and cannot see which screen is up.
         */
        atomic_store(&s_stop_live, ui_router_stop_live());
        /*
         * The control task hit-tests STOP itself; this is the backstop for a
         * press it did not see.  It sets the flag rather than queueing,
         * because a full queue must not be able to discard a stop.
         */
        if (ui_router_take_stop()) {
            atomic_store(&s_stop_request, true);
        }
        /* A contact break ends the reset's hold: the touch controller has
         * stopped reporting the contact it rests on. */
        const unsigned breaks = atomic_load(&s_touch_breaks);
        if (breaks != stop_breaks_seen) {
            stop_breaks_seen = breaks;
            stop_hold_cancel();
        }
        /* And the reset's hold, a flag for the same reason, with when it
         * was taken: a STOP or a break less than 1900ms before refuses it. */
        if (stop_hold_take_reset()) {
            atomic_store(&s_stop_reset_ms, (unsigned)now_ms());
            atomic_store(&s_stop_reset_request, true);
        }

        bench_state_t bench;
        bool     link_up;
        uint16_t faults;
        uint32_t link_errors;
        uint32_t link_refused;
        float    mcu_temp_c;
        uint32_t run_seconds;
        char     alert[ALERT_MAX];
        static char done[ALERT_MAX];    /* off the frame's stack */
        bool     have_alert;
        cu_snap_t cu;
        snap_lock();
        cu          = s_snap.cu;
        bench       = s_snap.bench;
        link_up     = s_snap.link_up;
        faults      = s_snap.faults;
        const bench_loss_t lost = s_snap.lost;
        link_errors = s_snap.link_errors;
        link_refused = s_snap.link_refused;
        mcu_temp_c  = s_snap.mcu_temp_c;
        run_seconds = s_snap.run_seconds;
        const bool stop_latched = s_snap.held;
        const bool iomcu_safe   = s_snap.iomcu_safe;
        have_alert  = ui_alert_slot_take(&s_snap.alert, alert, sizeof(alert));
        const bool have_done = ui_alert_slot_take_done(&s_snap.alert, done,
                                                       sizeof(done));
        const uint32_t alert_taken = s_snap.alert.taken;
        const uint32_t withdrawn   = s_snap.alert.withdrawn;
        snap_unlock();

        /* The control task's alert on the band, cleared when the control
         * task takes it back while the band still shows it. */
        static ui_alert_band_t s_band;
        (void)ui_alert_band_update(&s_band, have_alert ? alert : NULL,
                                   alert_taken, withdrawn);
        /* After the alert, which it follows: an update's end. */
        ui_router_set_success_long(have_done ? done : NULL);
        /* A servo test ends when the link goes, and a start by its counts. */
        servo_screen_set_lost(lost.links, lost.faults);
        servo_screen_set_link(link_up);
        /* The armed state this frame acted on, read before the touch was
         * dispatched; the band shows what the screens were told. */
        const bool armed = armed_now;
        const bool cu_active = cu.active;
        ui_bench_status_t status = {
            .link_up     = link_up,
            .armed       = armed,
            .iomcu_safe  = iomcu_safe && !arm_wanted_now,
            .stop_latched = stop_latched,
            .armed_roles = (uint8_t)((motor_armed_now ? UI_ARMED_MOTOR : 0u)
                                     | (servo_armed_now ? UI_ARMED_SERVO
                                                        : 0u)),
            .faults      = faults,
            .prog_port   = ui_band_prog_port(
                (uint8_t)atomic_load(&s_prog_band)),
            .prog_moving = hitec_prog_move_on(hitec_panel_model()),
            .run_seconds = run_seconds,
#ifdef RCBENCH_TOUCH_INJECTOR
            /* A build with the touch injector names an attached one where the
             * mode goes; LINK still tells BENCH from SIM, and the
             * SIMULATION watermark still covers a simulated bench. */
            .mode        = touch_injector_attached()
                               ? ui_band_mode_inject()
                           : (link_up && panel_la_image())
                               ? ui_band_mode_la()
                               : ui_band_mode(link_up),
#else
            .mode        = (link_up && panel_la_image())
                               ? ui_band_mode_la()
                               : ui_band_mode(link_up),
#endif
            /* Not over an update: the link is down for it, and the
             * simulator that runs while it is down drives nothing shown. */
            .simulated   = bench_state_simulated(&bench) && !cu_active,
            .capabilities = (uint16_t)atomic_load(&s_capabilities),
            .link_errors = link_errors,
            .link_refused = link_refused,
            .mcu_temp_c  = mcu_temp_c,
            /* The servo node's word on the arm chip, from its frame. */
            .node        = panel_pair_chip(),
        };
        /* The scanner's view to SETUP > SENSORS > SCANNER and its
         * commands to the scan task; the scanner's oldest line into the
         * flow's mailbox when it is free (one a frame; the rest wait in
         * the port's queue), then the line that waits (the scanner's or
         * `scan <text>`), then the active servo on the band's chip. */
        panel_scan_frame(now_ms());
        /* SETUP > IOMCU's view and its command. */
        panel_la_frame(link_up, arm_wanted_now && !armed);
        (void)scan_flow_pull(panel_scan_has_line, panel_scan_take_line);
        scan_flow_tick(now_ms(), &status);
        scan_flow_status(&status);
        panel_band_supply(status.supply);
        ui_router_set_status(&status);
        {
            /* The Dial's view and commands, and the screen model its
             * stream sends: the screen on top as this frame drew it. */
            const ui_screen_id_t on_top = ui_router_current();
            const dial_model_in_t dial_in = {
                .route = on_top,
                .title = ui_router_title(on_top),
                .lang = (ui_text_language() == UI_LANG_DE) ? DK_LANG_DE
                                                           : DK_LANG_EN,
                .armed = armed || arm_wanted_now,
                .motor_armed = motor_armed_now,
                /* A node session's ARMED too, as the screen. */
                .servo_armed = panel_snode_armed(servo_armed_now),
                .fault = faults != 0u,
                .run_s = (uint16_t)(run_seconds > 0xFFFFu ? 0xFFFFu
                                                          : run_seconds),
                .bench = &bench,
                .supply_on = supply_screen_output_on(),
                .thr_tenths = dial_step_tenths(settings_get_int(SET_DIAL_THR)),
                .srv_tenths = dial_step_tenths(settings_get_int(SET_DIAL_SRV)),
            };
            panel_dial_frame(&dial_in);
            panel_pnode_frame(armed || arm_wanted_now);
            /* The balance node: its view and commands, its report to the
             * screens, the blade count and a real rpm to its no-index
             * mode (a simulated bench's is none). */
            const bool rpm_ok = bench.valid && !bench_state_simulated(&bench)
                                && (bench.flags & LINK_BN_RPM_OK) != 0u
                                && bench.rpm > 0.0f;
            panel_bal_frame(armed || arm_wanted_now, balance_screen_blades(),
                            rpm_ok ? (uint32_t)(bench.rpm + 0.5f) : 0u);
            /* The angle node: its view and commands. */
            panel_ang_frame(armed || arm_wanted_now);
            /* The servo node: its view and commands. */
            panel_srv_frame(armed || arm_wanted_now);
        }

        if (splash_screen_done() && ui_router_current() == SCREEN_SPLASH) {
            /*
             * A bus that failed its test is what the panel says first.  The
             * menu offers screens that all read the same numbers, and every
             * one of them would show the same nothing without saying why.
             */
            ui_router_goto(s_bus_ok ? SCREEN_OVERVIEW : SCREEN_BUSFAULT);
        }
        /* What the start found, once the band is free of an alert raised
         * during the splash. */
        if (start_alert_due(s_boot_alert[0] != '\0',
                            ui_router_current() == SCREEN_SPLASH,
                            ui_router_alert_number())) {
            start_note_show(s_boot_alert, s_boot_good);
            s_boot_alert[0] = '\0';
        }
        /* The 4S LiPo that may feed the bench: its input as the control
         * task last published it. */
        pack_watch_tick(settings_get_bool(SET_LIPO_WATCH),
                        pack_watch_input_mv(), now_ms());

        /*
         * The bus-fault screen follows the link while it shows: the band's
         * LINK for its RECONNECT offer (BUSFAULT_BACK_MS of answers), and a
         * stopped link's counters as they move.
         */
        if (ui_router_current() == SCREEN_BUSFAULT) {
            busfault_screen_link(link_up, now_ms());
            const busfault_report_t *shown = busfault_screen_report();
            if (shown != NULL && shown->kind == BUSFAULT_LINK_LOST) {
                busfault_report_t live;
                link_lost_report(&live);
                busfault_screen_refresh(&live);
            }
        }

        /*
         * And the menu once a hold has completed.  The hold is the
         * screen's; where it leads is not, so it latches and this decides.
         * Both exits lead to the menu and change nothing on the bench: a
         * STOP, the FAULT chip and the IOmcu's failsafe stay as they are.
         * A link silent at the acknowledgement has had its screen: the
         * outage it belongs to does not open it again.
         */
        const busfault_exit_t bf_exit = busfault_screen_take_exit();
        if (bf_exit != BUSFAULT_EXIT_NONE) {
            const link_outage_view_t out = link_outage_read(&s_link_outage);
            if (bf_exit == BUSFAULT_EXIT_SIMULATION && out.since_ms != 0u) {
                outage_shown = out.number;
            }
            ui_router_goto(SCREEN_OVERVIEW);
        }

        /*
         * The IOmcu's update.  An offer opens UPDATES on the menu, on a
         * bench that is SAFE with the supply off, the panel's radio wholly
         * off and no install of the panel under way, once per offer; its
         * step 2 holds the update's 2s hold, and SKIP THIS STEP or the home
         * tag declines.  SINGLE UPDATES' hold starts the same update,
         * offered or declined, under the same conditions.  While the update
         * runs the screen shows its progress, and UPDATES comes back when
         * it has ended -- the alert says how.
         */
        /* The question about the rbmod carrier before both: the generic
         * image is not offered to a carrier while it stands. */
        const bool asks = panel_cu_ask(link_up, &cu,
                                       screen_dim_idle(&idle_facts));
        /* The release reminder first: it yields to the IOmcu's offer,
         * which comes first. */
        upd_remind_service(armed || arm_live_or_coming(),
                           armed || arm_live_or_coming() || supply_now
                               || supplies_live_or_coming(),
                           &cu);
        /* An update run after a restart opens UPDATES before an IOmcu
         * offer can, and while it waits the band line is its own: UPDATES
         * opens once when both are due. */
        const bool run_waits =
            updrun_service(armed || arm_live_or_coming() || supply_now
                           || supplies_live_or_coming());
        cu_render_service(armed || arm_live_or_coming() || supply_now
                              || supplies_live_or_coming(),
                          link_up, &cu, run_waits || asks);

        /* The interface pins of a board that solders them (the rbmod
         * carrier) follow the board the IOmcu reports, and each one that
         * moves is written as an edit by hand would be. */
        if (ui_board_apply_pins(settings_changed)) {
            settings_screen_invalidate();
        }
        /* The rbmod carrier's binding read from an IOmcu of 4.48 with the
         * port numbers just moved (at the first link, or from a file):
         * SENSORS' rows at OUT n follow their leads (rbmod_order.h). */
        if (outputs_screen_read_state() == BIND_READ_OK
            && ui_board_order_outputs(outputs_screen_binding(),
                                      prog_choice_offered(),
                                      settings_changed)) {
            settings_screen_invalidate();
        }
        sense_frame_end(sense_up_now);

        /*
         * A link that was up and has been gone for LINK_LOST_SCREEN_MS says
         * so, with the controller's own counters on it.  The panel has no
         * console an operator can reach while the bench runs, so a fault it
         * cannot show is a fault nobody can report.
         *
         * Never while armed.  This screen carries no band and therefore no
         * STOP, and a bench with something spinning must not have its stop
         * button covered by a diagnosis.  Armed, the alert band already says
         * the link is gone, and the screen waits for the disarm.  Nor while
         * the supply's output is on, by the snapshot or by the newest
         * sample: the supply does not need the link, and STOP and OUTPUT
         * OFF stay on screen for as long as it is live.  Nor over WI-FI,
         * whose Wi-Fi does not need the link, nor over PANEL
         * UPDATE, which withholds the heartbeat on purpose while it writes.
         * An IOmcu offer on UPDATES under it stays unanswered: the next
         * link-up's check offers again.
         *
         * The outage is read once, its number and its time, and marked by
         * the number read: the control task ends it on the other core the
         * moment the link answers, and a mark that lands after that is the
         * mark of an outage that is over (link_outage.h).
         */
        const link_outage_view_t outage = link_outage_read(&s_link_outage);
        if (!armed && !cu_active && !supply_now && !supply_seen && !supply_live_or_coming()
            && link_outage_due(&outage, outage_shown, now_ms(),
                               LINK_LOST_SCREEN_MS)
            && ui_router_current() != SCREEN_SPLASH
            && ui_router_current() != SCREEN_BUSFAULT
            && ui_router_current() != SCREEN_WIFI
            && ui_router_current() != SCREEN_UPDATE) {
            /*
             * The screen has no STOP, so it opens on a supply that is off
             * and stays off: an ON this frame already queued, which the
             * snapshot read above cannot show, is cancelled the way OUTPUT
             * OFF cancels one -- the count it carries goes stale, and the
             * flag switches it off again should it have been applied.
             */
            atomic_fetch_add(&s_supply_offs, 1u);
            atomic_store(&s_supply_off_request, true);
            busfault_report_t r;
            link_lost_report(&r);
            busfault_screen_set(&r);
            outage_shown = outage.number;
            ui_router_goto(SCREEN_BUSFAULT);
        }
        /*
         * And once more, right before the tick.  Both queues can lose an
         * event while this loop is running: the control task refills
         * s_touch_q from the other core, and the driver's own queue drops its
         * oldest when nobody collects it.  A gesture that completes on a
         * timer -- the arming hold, the fault acknowledgement -- would
         * otherwise finish in this tick on a contact that has gone, its loss
         * found only next frame.  The second drain finds everything offered
         * up to now.
         */
        if (drain_touch(stops_now, &idle_facts)) {
            frame_lost = true;
        }
        /* Dim after, on this frame's touch and the facts read before it:
         * a bench that is not idle is lit in this frame. */
        backlight_service(&idle_facts);
        ui_router_tick(dt_s);
        knob_apply(&knob_turn, frame_lost, &idle_facts);
        /* The arm as it stands now, not as the frame began: an ARM this
         * frame's touch queued counts for every flash writer below
         * (arm_live_or_coming()). */
        const bool arm_any = arm_live_or_coming();
        wifi_service(arm_any, stops_now);
        upd_service(arm_any,
                    arm_any || supply_now || supplies_live_or_coming(),
                    stops_now, &cu);
        devimg_service(arm_any);
        prnfetch_service(arm_any);
        c6_service(arm_any);
        const bool dev_known = panel_devupd_known();
        devupd_service(arm_any);
        updrun_fed(dev_known);

        /*
         * The arm this frame began with, acknowledged -- only by a frame that
         * began with the bench armed and found the touch stream whole.  Until
         * then the control task undoes the arm on any loss
         * (arm_watch_service()), because a frame that began disarmed cancels
         * screens that post no disarm.  A loss in a frame that began armed is
         * answered by the screens against an armed bench.
         */
        if (armed_now && !frame_lost) {
            atomic_store(&s_arm_ack, arm_gen_now);
        }
        /* And the supply's ON the same way; see supply_watch_service(). */
        if (supply_now && !frame_lost) {
            atomic_store(&s_supply_ack, supply_gen_now);
        }
        /* And the PROG 5V box's ON; see prog_supply_watch_service(). */
        if (psup_now && !frame_lost) {
            atomic_store(&s_psup_ack, psup_gen_now);
        }

        /*
         * The save the settings screen asked for, taken at a moment that can
         * afford it.
         *
         * Writing settings commits an NVS page, and a flash operation on this
         * part disables the cache: neither core runs code that is not in
         * IRAM for its duration.  Taken here it costs a frame.  When it may
         * happen is flash_gate_open()'s rule, the one the drawing's keep
         * asks too: not while the bench is armed, an arm waits or an ARM
         * is queued (arm_live_or_coming()) -- the
         * control task beats the safety line and its ceiling is
         * HEARTBEAT_MAX_GAP_MS (150ms) -- and not while the supply's output
         * is on or an ON is queued: OUTPUT OFF, STOP and the trips are the
         * control task's, and a flash write would stall them for its length.
         * Nor while the board's drawing is being fetched or kept: one flash
         * writer at a time.
         *
         * Waiting costs nothing.  The request stands until a quiet frame
         * comes, and disarmed -- which is where the settings screen is used
         * -- the next frame is one.
         */
        const bool quiet =
            flash_gate_open(arm_live_or_coming(), supplies_live_or_coming());
        const bool committed = settings_save_tick(quiet && !atomic_load(&s_artbusy)
                                                  && !atomic_load(&s_keeping));
        /* What servos held before a failed run, when the settings did not
         * write in this frame. */
        panel_servo_orig_frame(quiet && !committed && !atomic_load(&s_artbusy)
                               && !atomic_load(&s_keeping));
        /* And the settings backup: a save to NVS just made is copied to
         * the card, by the logger task (panel_sbk.h).  ARMED as the flash
         * save's gate reads it, now: an ARM the router queued this frame,
         * or an arm waiting, refuses a load that arrives in it, which the
         * ARMED of the frame's start would let through.  A run on a servo
         * node port counts as ARMED: a file's target would take the screen
         * off the port that drives. */
        panel_sbk_frame(committed,
                        arm_live_or_coming() || panel_snode_watched());
        /* And PLANE's card requests, by the same task (panel_plane.h). */
        panel_plane_frame();
        /* A save the IOmcu's flash failed is asked for again with SAVE, and
         * with every write of the settings while it stands. */
        if (ui_setlist_take_store_again() || committed) {
            atomic_fetch_add(&s_store_again, 1u);
        }
        /* And the settings the control task goes by, for an edit after this
         * frame's commands were queued. */
        control_settings_publish();

        gfx_canvas_t *c = panel_canvas();
        const ui_screen_id_t shown = ui_router_current();
        const uint32_t draw_start = perf_now_us();
        ui_router_render(c, display_back_index());
        const uint32_t draw_us = perf_now_us() - draw_start;
        /* Blocks until the swap has taken effect.  A flip that saw no
         * frame-done event in 200ms is counted for the console. */
        const esp_err_t flipped = display_flip();
        const bool timed_out = (flipped == ESP_ERR_TIMEOUT);
        /*
         * A new build's first start is kept here, once the panel works as
         * a whole (panel_trial.h): a frame on the display and a tick after
         * it, at a moment that can take a flash write, by the settings
         * save's rule above.
         */
        panel_trial_frame(flipped == ESP_OK,
                          quiet && !atomic_load(&s_artbusy) && !atomic_load(&s_keeping));

        /*
         * The console's frame, stack and heap lines (panel_perf.h), at
         * most one a frame: DRAW, the paint time of a frame; WAIT, how
         * long the flip blocked afterwards; TURN, the part of WAIT Screen
         * rotation 180° spent copying the frame turned (0 in NORMAL).  A
         * healthy frame is mostly WAIT, the loop paced by the panel.  DRAW
         * climbing until WAIT reaches zero is the frame budget being
         * spent.  Built without RCBENCH_PERF_LOG, nothing.
         */
        perf_frame((int)shown, draw_us, timed_out, quiet);
    }
}
