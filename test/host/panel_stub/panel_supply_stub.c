/**
 * @file
 * @brief What panel_supply.c reaches of the panel, for test_panel_supply_say.c:
 *         the control task's objects, and calls that do nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#include "arming.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "fw_c6.h"
#include "link_host.h"
#include "log_cadence.h"
#include "log_event.h"
#include "outputs.h"
#include "panel_ang.h"
#include "panel_arm.h"
#include "panel_bal.h"
#include "panel_band.h"
#include "panel_bench.h"
#include "panel_ble_sec.h"
#include "panel_cmd.h"
#include "panel_dial.h"
#include "panel_imu.h"
#include "panel_link.h"
#include "panel_log.h"
#include "panel_log_run.h"
#include "panel_pair.h"
#include "panel_pnode.h"
#include "panel_poll.h"
#include "panel_samples.h"
#include "panel_services.h"
#include "panel_snap.h"
#include "panel_snode.h"
#include "panel_srv.h"
#include "panel_stop.h"
#include "panel_supply_ask.h"
#include "panel_touch.h"
#include "prog_hold.h"
#include "servo_source.h"
#include "stop_latch.h"
#include "touch_loss.h"

bool far_end_status_now(void) { return false; }
bool panel_ble_sec_writing(void) { return false; }
bool panel_disarm_pending(void) { return false; }
bool panel_esc_taken(void) { return false; }
bool panel_pair_node_live(void) { return false; }
bool panel_snode_watched(void) { return false; }
bool panel_upd_refusal(fw_c6_ask_t ask, char *line) { (void)ask; (void)line; return false; }
const char *panel_pair_alert(void) { return NULL; }
uint16_t far_end_faults(void) { return 0u; }
uint32_t panel_dial_errors(void) { return 0u; }
uint32_t panel_pair_errors(void) { return 0u; }
uint32_t panel_pnode_errors(void) { return 0u; }
uint32_t panel_srv_errors(void) { return 0u; }
uint32_t panel_srv_offs(void) { return 0u; }
uint32_t prog_faults(void) { return 0u; }
void control_alert_withdraw(uint32_t gen) { (void)gen; }
void log_event_here(log_ev_kind_t kind, log_site_t site) { (void)kind; (void)site; }
void log_follow_runs(void) { }
void log_post(log_row_t *row) { (void)row; }
void panel_ang_set_live(bool live) { (void)live; }
void panel_bal_set_live(bool live) { (void)live; }
void panel_band_supply_step(void) { }
void panel_dial_set_live(bool live) { (void)live; }
void panel_imu_set_live(bool live) { (void)live; }
void panel_pair_seq(uint32_t stop_seq, uint32_t lost) { (void)stop_seq; (void)lost; }
void panel_pnode_set_live(bool live, bool bench_run) { (void)live; (void)bench_run; }
void panel_prog_holds(prog_hold_t held[PROG_HOLD_COUNT]) { (void)held; }
void panel_srv_panel(bool live, bool stopped, uint32_t stop_seq) { (void)live; (void)stopped; (void)stop_seq; }
QueueHandle_t s_supply_q;
SemaphoreHandle_t s_snap_lock;
arming_t s_arm;
atomic_bool s_disarm_request;
atomic_bool s_prog5v_off_request;
atomic_bool s_servo_bench;
atomic_bool s_supply_live;
atomic_bool s_supply_off_request;
atomic_bool s_supply_real;
atomic_uint s_card_faults;
atomic_uint s_drv_gaps;
atomic_uint s_far_minor;
atomic_uint s_loss_gen;
atomic_uint s_pdmini_edits;
atomic_uint s_pdmini_wiring;
atomic_uint s_prog5v_offs;
atomic_uint s_psup_ack;
atomic_uint s_psup_gen;
atomic_uint s_psup_ons_taken;
atomic_uint s_stop_resets;
atomic_uint s_store_again;
atomic_uint s_supply_ack;
atomic_uint s_supply_baud;
atomic_uint s_supply_imax_ma;
atomic_uint s_supply_offs;
atomic_uint s_supply_ons_refused;
atomic_uint s_supply_ons_taken;
atomic_uint s_supply_set_ma;
atomic_uint s_supply_set_mv;
atomic_uint s_supply_trip_ma;
atomic_uint s_supply_trip_ms;
atomic_uint s_supply_trip_mv;
atomic_uint s_supply_vin_mv;
atomic_uint s_supply_vmax_mv;
bool s_prog_taken;
float s_log_t;
link_host_t s_host;
log_run_kind_t s_log_kind;
outputs_t s_out;
panel_snap_t s_snap;
servo_source_t s_servo_source;
stop_latch_t s_stop_latch;
touch_seq_tx_t s_tq_tx;
uint16_t s_board;
uint16_t s_throttle_hundredths;
uint32_t s_stop_alert;
