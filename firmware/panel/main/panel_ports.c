/**
 * @file
 * @brief The programming ports between the control task and the screens: the
 * PROG page as both views of OUTPUTS draw it, and the operator's asks
 * for a port's PIN or FUNC, through one mailbox (port_mail.h).  And the
 * rbmod carrier's version, which decides the ports' pins: the BOARD page read
 * and written (board_rev_link.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_board.h"
#include "link_pages_prog.h"
#include "panel_link.h"
#include "panel_ports.h"
#include "panel_services.h"
#include "panel_settings.h"
#include "prog_link.h"

#include "board_rev_link.h"
#include "carrier_rev.h"
#include "outputs_screen.h"
#include "picker_screen.h"
#include "port_mail.h"
#include "port_view.h"
#include "prog_registry.h"
#include "ui_board.h"

/**
 * @brief The mail box between the control task's view of the PROG ports and
 *        the screens (port_mail.h).
 */
static port_mail_t s_mail = PORT_MAIL_INIT;

void prog_ports_publish(void) { port_mail_publish(&s_mail, &s_prog_link); }

void prog_ports_lost(void) { port_mail_lost(&s_mail); }

/**
 * @brief port_view's hook for a screen's ask of a PROG port: post it to
 *        s_mail.
 * @param seq the ask's number, 1 to 255
 * @param port the port
 * @param kind what it asks
 * @param value the new value
 * @return false for number 0, which stands for no ask
 */
static bool ask_post(uint8_t seq, uint8_t port, prog_link_ask_kind_t kind,
                     uint16_t value)
{
    return port_mail_post(&s_mail, seq, port, kind, value);
}

/** @brief The panel's half of the BOARD page. */
static board_rev_link_t s_board_rev;

/**
 * @brief carrier_rev's hook: a person's choice of the version.
 * @param rev OUTBIND_RBMOD_V1 or OUTBIND_RBMOD_V2
 * @return false when the page takes none now
 */
static bool rev_ask(uint8_t rev)
{
    return board_rev_link_ask(&s_board_rev, rev);
}

void prog_ports_init_screens(void)
{
    port_view_set_ask(ask_post);
    carrier_rev_set_ask(rev_ask);
}

__attribute__((noinline)) bool board_rev_service(void)
{
    bool write;
    uint16_t v;
    if (!board_rev_link_next(&s_board_rev, &write, &v)) {
        return false;
    }
    link_msg_t reply;
    if (write) {
        const bool answered = write_regs(&s_host, LINK_PAGE_BOARD, LINK_BR_REV,
                                         1u, &v, &reply);
        board_rev_link_written(&s_board_rev, answered,
                               (answered && reply.op == LINK_OP_NACK)
                                   ? (uint8_t)reply.regs[0] : 0u);
        return false;
    }
    const bool data = read_regs(&s_host, LINK_PAGE_BOARD, LINK_BR_REV, 1u,
                                &reply)
                      && reply.op == LINK_OP_DATA;
    return board_rev_link_read(&s_board_rev, data, data ? reply.regs[0] : 0u);
}

void board_rev_came_up(uint16_t board, uint16_t minor, bool la)
{
    board_rev_link_came_up(&s_board_rev, board, minor, la);
    (void)board_rev_service();
}

void board_rev_lost(void) { board_rev_link_lost(&s_board_rev); }

bool board_rev_frame(bool live)
{
    const board_rev_view_t v = board_rev_link_view(&s_board_rev);

    carrier_rev_feed(v, live);
    return carrier_rev_follow(settings_changed);
}

void prog_ports_to_screens(void)
{
    port_mail_to_view(&s_mail);

    /* The PROGRAM list's ports: the one the tester drives, and those the
     * HITEC page holds, from one word. */
    const unsigned drive = atomic_load(&s_drive);
    const unsigned target = (drive >> 8) & 0xFFu;
    prog_registry_set_ports(
        (target >= 1u && target <= LINK_PG_PORTS_MAX)
            ? (uint8_t)(target - 1u) : (uint8_t)PROG_REG_NO_PORT,
        (uint8_t)((drive >> DRIVE_HELD_SHIFT) & 0xFu));

    /* The pins the IOmcu holds, to both views of the binding, as before
     * there were functions: a refused pin is none. */
    const uint8_t prog_pin = (uint8_t)atomic_load(&s_prog_pin);
    outputs_screen_set_prog_pin(prog_pin);
    const unsigned ports = atomic_load(&s_prog_ports);
    uint8_t held[LINK_PG_PORTS_MAX];
    held[0] = prog_pin;
    for (unsigned n = 1; n < LINK_PG_PORTS_MAX; ++n) {
        held[n] = (uint8_t)(ports >> (8u * n));
    }
    const uint8_t held_count = (uint8_t)(ports & 0xFFu);
    outputs_screen_set_prog_ports(held_count, held);
    /* While the count is not known the picker holds port 0's pin, as the
     * PIN register reads it. */
    picker_screen_set_prog_ports(
        (held_count == OUTPUTS_PORTS_UNKNOWN) ? 1u : held_count, held);
}
