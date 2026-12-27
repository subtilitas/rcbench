/**
 * @file prog_page_rig.h
 * @brief The PROG page of an IOmcu (prog_port.h) and the panel's way to it:
 *        prog_link.h reads it, port_mail.h takes it to the screens.  TARGET,
 *        PIN and FUNC are what the IOmcu answers, not what a case sets: a
 *        port that is not bound with SERVO PWM reads as TARGET 0.
 *
 * Used by:
 * - test_hitec_connect_grey.c
 * - test_kst_connect_grey.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "greatest.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "outputs.h"
#include "port_mail.h"
#include "port_view.h"
#include "prog_choice.h"
#include "prog_link.h"
#include "prog_port.h"

/** @brief Both ends of the page. */
static struct {
    outputs_t   bank;   /**< the IOmcu's outputs           */
    prog_port_t page;   /**< its PROG page                 */
    prog_link_t link;   /**< the panel's view of it        */
    port_mail_t mail;   /**< that view's way to the screens */
    uint32_t    ms;     /**< the clock of both, ms         */
} pg;

/** @brief An ask of the screens into the mail (port_view_ask_fn). */
static inline bool pgr_post(uint8_t seq, uint8_t port,
                            prog_link_ask_kind_t kind, uint16_t value)
{
    return port_mail_post(&pg.mail, seq, port, kind, value);
}

/** @brief One register written at the IOmcu, with its pins bound after it.
 *  @param off the register @param v its value */
static inline void pgr_write(uint8_t off, uint16_t v)
{
    CHECK_EQ(prog_port_write(&pg.page, off, 1u, &v, &pg.bank, 0u, false,
                             pg.ms), 0u);
    prog_port_bound(&pg.page, 0x0Fu);
}

/** @brief PIN or FUNC of port 1 changed as the panel does it: TARGET, which
 *         the port is, goes to 0 first; the choice stays.
 *  @param off the register @param v its value */
static inline void pgr_change(uint8_t off, uint16_t v)
{
    pgr_write(LINK_PG_TARGET, 0u);
    pgr_write(off, v);
}

/** @brief A read of the page as the control task makes it, the TARGET the
 *         choice wants written first.  @param answers false: the read gets
 *         no answer */
static inline void pgr_read(bool answers)
{
    uint16_t r[LINK_PG_REGS];

    pg.ms += 250u;
    for (int turn = 0; turn < 2; ++turn) {
        prog_link_want(&pg.link, prog_choice_want_target(), false);
        if (answers && !prog_link_settled(&pg.link)) {
            pgr_write(LINK_PG_TARGET, prog_link_wanted(&pg.link));
        }
        prog_port_read(&pg.page, 0u, (uint8_t)LINK_PG_REGS, r);
        prog_link_read(&pg.link, answers ? r : NULL, pg.ms);
    }
    port_mail_publish(&pg.mail, &pg.link);
    port_mail_to_view(&pg.mail);
}

/** @brief A build with 4 ports, port 1 on GPIO @p pin with SERVO PWM and
 *         chosen as the target, read once.  @param pin the GPIO */
static inline void pgr_up(uint16_t pin)
{
    memset(&pg, 0, sizeof(pg));
    outputs_init(&pg.bank, 0u);
    prog_port_init(&pg.page, LINK_PG_PORTS_MAX);
    pgr_write(LINK_PG_REG(0u, LINK_PG_PIN), pin);
    pgr_write(LINK_PG_FUNC(0u), (uint16_t)LINK_PG_FN_SERVO_PWM);
    prog_link_init(&pg.link);
    prog_link_came_up(&pg.link, LINK_PROTOCOL_MINOR);
    port_view_set_ask(pgr_post);
    settings_set(SET_SERVO_TARGET, 1.0f);
    pgr_read(true);
    pgr_read(true);
}
