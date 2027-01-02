/**
 * @file
 * @brief What panel_arm.c reaches of the panel, for its host suites: the
 *         control task's objects, and calls that do nothing on a bench whose
 *         IOmcu does not answer.
 *
 * SPDX-License-Identifier: MIT
 */
#include "arming.h"
#include "bind_link.h"
#include "endpoints_link.h"
#include "esc_link.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "fw_c6.h"
#include "hitec_link.h"
#include "kst_link.h"
#include "link_host.h"
#include "log_event.h"
#include "motor_screen.h"
#include "outputs.h"
#include "panel_bench.h"
#include "panel_ble_sec.h"
#include "panel_cmd.h"
#include "panel_control.h"
#include "panel_esc.h"
#include "panel_hitec.h"
#include "panel_kst.h"
#include "panel_link.h"
#include "panel_log_run.h"
#include "panel_node_motor.h"
#include "panel_arm_stub.h"
#include "panel_outputs.h"
#include "panel_pair.h"
#include "panel_pnode.h"
#include "panel_poll.h"
#include "panel_rio_prog.h"
#include "panel_bustel.h"
#include "panel_rx.h"
#include "panel_services.h"
#include "panel_settings.h"
#include "panel_snap.h"
#include "panel_srv.h"
#include "panel_stop.h"
#include "panel_supply.h"
#include "panel_supply_ask.h"
#include "panel_touch.h"
#include "panel_yge.h"
#include "prog_link.h"
#include "sense_link.h"
#include "servo_source.h"
#include "supply.h"
#include "supply_link.h"
#include "tone_link.h"
#include "touch_loss.h"
#include "yge_link.h"

void apply_prog5v_cmd(const panel_cmd_t *pc) { (void)pc; }
void apply_supply_cmd(const panel_cmd_t *pc) { (void)pc; }
void arm_write_failed(uint32_t quiet_before, const char *alert) { (void)quiet_before; (void)alert; }
bool control_arm(link_msg_t *reply) { (void)reply; return false; }
bool control_clear_failsafe(link_msg_t *reply) { (void)reply; return false; }
void control_throttle_written(bool acked, uint16_t arm) { (void)acked; (void)arm; }
uint16_t far_end_faults_shown(void) { return 0u; }
bool far_end_status_now(void) { return false; }
void far_end_stop_here(void) { }
void log_event_here(log_ev_kind_t kind, log_site_t site) { (void)kind; (void)site; }
bool panel_ble_sec_writing(void) { return false; }
bool panel_esc_taken(void) { return false; }
bool panel_node_motor_arm(const motor_cmd_t *mc) { (void)mc; return false; }
void panel_node_motor_service(void) { }
void panel_pair_local_disarm(void) { }
void panel_pair_service(void) { }
bool panel_pnode_arm_refused(void) { return false; }
bool panel_pnode_unread(void) { return false; }
bool panel_rio_prog_held(void) { return false; }
bool panel_srv_off_late(void) { return false; }
bool panel_upd_refusal(fw_c6_ask_t ask, char *line) { (void)ask; (void)line; return false; }
void post_no_reading(void) { }
void prog5v_off_service(void) { }
void read_outputs_binding(void) { }
void rx_init(void) { }
void bustel_init(void) { }
bool rx_pass_arm_ok(void) { return true; }
uint32_t stub_rebounds;
uint32_t rx_pass_rebound(void) { return ++stub_rebounds; }
bool rx_pass_servo_block(void) { return false; }
bool rx_pass_unconfirmed(void) { return false; }
arming_t s_arm;
atomic_uint s_arm_ack;
uint32_t s_arm_gen;
uint16_t s_arm_value;
atomic_uint s_arms_taken;
bind_read_t s_bind_read;
atomic_bool s_disarm_request;
atomic_uint s_drv_gaps;
endpoints_debt_t s_endpoints;
atomic_uint s_errors_found;
esc_link_t s_esc_link;
atomic_uint s_far_minor;
hitec_link_t s_hitec_link;
link_host_t s_host;
kst_link_t s_kst_link;
atomic_uint s_lets_go;
atomic_uint s_loss_gen;
outputs_t s_out;
atomic_int s_outputs_result;
prog_link_t s_prog_link;
bool s_prog_taken;
bool s_pump_live;
sense_link_t s_sense_link;
servo_source_t s_servo_source;
SemaphoreHandle_t s_snap_lock;
uint32_t s_stop_alert;
atomic_uint s_stop_counted;
atomic_bool s_stop_request;
atomic_uint s_stop_resets;
supply_state_t s_supply;
supply_link_t s_supply_link;
uint32_t s_supply_ms;
atomic_bool s_supply_off_request;
supply_sim_t s_supply_sim;
uint32_t s_supply_step_ms;
uint32_t s_supply_stops_served;
uint16_t s_throttle_hundredths;
throttle_ask_t s_throttle_ask;
tone_link_t s_tone_link;
touch_seq_tx_t s_tq_tx;
uint32_t s_unanswered;
yge_link_t s_yge_link;
void stop_pressed_here(void) { }
void stop_reset_init(void) { }
void stop_reset_service(bool link_up) { (void)link_up; }
void supply_ask_off(void) { }
void supply_follow_set(void) { }
void supply_switch(bool on) { (void)on; }

panel_snap_t s_snap;

uint16_t s_board;
QueueHandle_t s_cmd_q;
