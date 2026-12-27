/**
 * @file
 * @brief The panel's half of the BOARD page.  See board_rev_link.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "board_rev_link.h"

#include <stddef.h>

#include "link_msg.h"
#include "link_pages_board.h"
#include "link_pages_prog.h"
#include "out_bind.h"

/**
 * @brief Puts a view up for the UI.
 * @param l the state
 * @param st how the page stands
 * @param rev the version in force, 0 not known
 */
static void put(board_rev_link_t *l, board_rev_state_t st, uint8_t rev)
{
    atomic_store(&l->view, ((unsigned)st << 8) | rev);
}

/**
 * @brief The version in force as last known.
 * @param l the state
 * @return it, 0 for none
 */
static uint8_t known(const board_rev_link_t *l)
{
    return (uint8_t)(atomic_load(&l->view) & 0xFFu);
}

/**
 * @brief The page's state from the start; whether the version was told stays.
 * @param l the state
 */
static void restart(board_rev_link_t *l)
{
    l->page = false;
    l->read = false;
    l->wrote = 0u;
    atomic_store(&l->ask, 0u);
    put(l, BOARD_REV_NONE, 0u);
}

void board_rev_link_init(board_rev_link_t *l)
{
    if (l == NULL) {
        return;
    }
    restart(l);
    atomic_store(&l->told, false);
}

void board_rev_link_came_up(board_rev_link_t *l, uint16_t board,
                            uint16_t minor, bool la)
{
    if (l == NULL) {
        return;
    }
    /* An ask the link before this one never answered: told on until the
     * page shows it in force or a person asks again. */
    const uint8_t wrote = l->wrote;
    const bool silent = board_rev_link_view(l).state == BOARD_REV_SILENT;
    restart(l);
    if (board != (uint16_t)OUTBIND_BOARD_RBMOD || la
        || minor < LINK_MINOR_BOARD_REV) {
        atomic_store(&l->told, false);
    }
    if (board != (uint16_t)OUTBIND_BOARD_RBMOD || la) {
        return;
    }
    if (minor >= LINK_MINOR_BOARD_REV) {
        if (silent) {
            l->wrote = wrote;
            put(l, BOARD_REV_SILENT, 0u);
        }
        l->page = true;
        l->read = true;
    } else if (minor >= LINK_MINOR_RBMOD_PORTS) {
        put(l, BOARD_REV_OLD, OUTBIND_RBMOD_V2);
    } else {
        put(l, BOARD_REV_OLD, 0u);
    }
}

void board_rev_link_lost(board_rev_link_t *l)
{
    if (l == NULL) {
        return;
    }
    const board_rev_state_t st = board_rev_link_view(l).state;
    const unsigned ask = atomic_load(&l->ask);
    const uint8_t wrote = (st == BOARD_REV_WAITING && ask != 0u)
                              ? (uint8_t)ask : l->wrote;
    restart(l);
    if (st == BOARD_REV_WAITING || st == BOARD_REV_SILENT) {
        l->wrote = wrote;
        put(l, BOARD_REV_SILENT, 0u);
    }
}

bool board_rev_link_next(board_rev_link_t *l, bool *write, uint16_t *value)
{
    if (l == NULL || write == NULL || value == NULL || !l->page) {
        return false;
    }
    *write = false;
    *value = 0u;
    if (l->read) {
        return true;
    }
    const unsigned ask = atomic_exchange(&l->ask, 0u);
    /* An ask of the link before this one is not this IOmcu's. */
    if (ask == 0u || board_rev_link_view(l).state != BOARD_REV_WAITING) {
        return false;
    }
    l->wrote = (uint8_t)ask;
    *write = true;
    *value = (uint16_t)ask;
    return true;
}

void board_rev_link_written(board_rev_link_t *l, bool answered, uint8_t nack)
{
    if (l == NULL) {
        return;
    }
    if (answered && nack != 0u) {
        l->wrote = 0u;
        put(l, (nack == LINK_NACK_BUSY) ? BOARD_REV_BUSY : BOARD_REV_REFUSED,
            known(l));
        return;
    }
    if (!answered) {
        put(l, BOARD_REV_SILENT, known(l));
    }
    /* Taken, or taken with the answer lost: the page says which. */
    l->read = true;
}

bool board_rev_link_read(board_rev_link_t *l, bool answered, uint16_t rev)
{
    if (l == NULL) {
        return false;
    }
    if (!answered || (rev != LINK_BR_V1 && rev != LINK_BR_V2)) {
        if (known(l) == 0u) {
            atomic_store(&l->told, false);  /* this link's first read */
        }
        return false;               /* owed still */
    }
    atomic_store(&l->told, true);
    const uint8_t was = known(l);
    const uint8_t wrote = l->wrote;
    l->read = false;
    l->wrote = 0u;
    if (wrote == 0u || rev == wrote) {
        put(l, BOARD_REV_READY, (uint8_t)rev);
    } else {
        /* An unanswered write that did not arrive stays SILENT. */
        const board_rev_state_t st = board_rev_link_view(l).state;
        put(l, (st == BOARD_REV_SILENT) ? st : BOARD_REV_REFUSED,
            (uint8_t)rev);
    }
    return was != (uint8_t)rev;
}

bool board_rev_link_ask(board_rev_link_t *l, uint8_t rev)
{
    if (l == NULL || (rev != OUTBIND_RBMOD_V1 && rev != OUTBIND_RBMOD_V2)) {
        return false;
    }
    unsigned was = atomic_load(&l->view);
    const board_rev_state_t st = (board_rev_state_t)(was >> 8);
    if (st == BOARD_REV_NONE || st == BOARD_REV_OLD || st == BOARD_REV_WAITING
        || (was & 0xFFu) == 0u || (was & 0xFFu) == rev) {
        return false;
    }
    /* A view the control task moved meanwhile takes no ask: the link may be
     * another one. */
    if (!atomic_compare_exchange_strong(
            &l->view, &was,
            ((unsigned)BOARD_REV_WAITING << 8) | (was & 0xFFu))) {
        return false;
    }
    atomic_store(&l->ask, rev);
    return true;
}

board_rev_view_t board_rev_link_view(const board_rev_link_t *l)
{
    board_rev_view_t v = { BOARD_REV_NONE, 0u, false };
    if (l != NULL) {
        const unsigned w = atomic_load(&l->view);
        v.state = (board_rev_state_t)(w >> 8);
        v.rev = (uint8_t)(w & 0xFFu);
        v.told = atomic_load(&l->told);
    }
    return v;
}
