/**
 * @file rpbb_app.c
 * @brief Core 0's supervision on the hardware (rpbb_app.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_app.h"

#include "hardware/gpio.h"
#include "hardware/sync.h"

#include "rpbb_core1.h"
#include "rpbb_dac.h"
#include "rpbb_host.h"
#include "rpbb_pins.h"

/** @brief Supervision state. */
static rpbb_sup_t s_sup;
/** @brief Commands for core 1. */
static rpbb_cmds_t s_cmds;
/** @brief Outputs of the last step. */
static rpbb_sup_out_t s_out;
/** @brief I2C block on the bus, per converter. */
static bool s_listen[2] = {true, true};
/** @brief Core 1's state of the last step. */
static rpbb_core1_view_t s_view;

void rpbb_app_init(void)
{
    rpbb_sup_init(&s_sup);
    rpbb_app_poll();
}

void rpbb_app_poll(void)
{
    rpbb_core1_view(&s_view);
    rpbb_dac_state_t d;
    rpbb_dac_state(&d);
    rpbb_sup_dac_t dac;
    for (unsigned k = 0; k < 2u; ++k) {
        dac.armed[k] = d.armed[k];
        dac.vlim_mv[k] = d.vlim_armed_mv[k];
    }
    tps55285_target_t *const models[2] = {rpbb_host_model_rw(0),
                                          rpbb_host_model_rw(1)};
    const uint32_t irq = save_and_disable_interrupts();
    rpbb_sup_step(&s_sup, models, &s_view.r, &dac, &s_cmds, &s_out);
    restore_interrupts(irq);

    for (unsigned k = 0; k < 2u; ++k) {
        if (s_out.listen[k] != s_listen[k]) {
            s_listen[k] = s_out.listen[k];
            rpbb_host_listen(k, s_listen[k]);
        }
        /* open drain: output (driving the 0 level) while active */
        gpio_set_dir(k == 0u ? RPBB_GPIO_NINT1 : RPBB_GPIO_NINT2,
                     s_out.nint[k]);
        rpbb_dac_set_target(k, s_out.final_mv[k], s_out.now_mv[k]);
        rpbb_dac_set_vlim_override(k, s_out.vlim_mv[k]);
    }
    rpbb_core1_command(&s_cmds);
}

void rpbb_app_dac_result(uint8_t failed)
{
    rpbb_sup_dac_result(&s_sup, &s_view.r, failed, &s_cmds);
    rpbb_core1_command(&s_cmds);
}

void rpbb_app_set_connect_test(unsigned k, bool connect)
{
    if (k < 2u) {
        s_cmds.c[k].connect_test = connect;
        rpbb_core1_command(&s_cmds);
    }
}

const rpbb_sup_t *rpbb_app_sup(void)
{
    return &s_sup;
}

const rpbb_cmds_t *rpbb_app_cmds(void)
{
    return &s_cmds;
}
