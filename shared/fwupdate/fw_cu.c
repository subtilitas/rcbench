/**
 * @file fw_cu.c
 * @brief The panel's update of its IOmcu, as a sequence.  See fw_cu.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "fw_cu.h"

#include <stddef.h>
#include <string.h>

/*
 * The hands of fw_cu_io_t, each called from one function of its own and none
 * of them inlined: tools/stack_check.py follows them by name (CU_CALLS).
 */

/**
 * @brief The carried image for a board.
 * @param c     The sequence.
 * @param board The board.
 * @param la    The logic analyser image.
 * @param out   Receives it.
 * @return false for none.
 */
static __attribute__((noinline)) bool fwcu_image(
    const fw_cu_t *c, uint16_t board, bool la, fw_coproc_image_t *out)
{
    return c->io.image(c->io.ctx, board, la, out);
}

/** @brief The rbmod image's offer.  @param c The sequence.  @param out Receives the image.  @return false for none. */
static __attribute__((noinline)) bool fwcu_rbmod(const fw_cu_t *c, fw_coproc_image_t *out)
{
    return c->io.rbmod(c->io.ctx, c->board, c->la, out);
}

/** @brief Say whether it is busy.  @param c The sequence.  @param on It is. */
static __attribute__((noinline)) void fwcu_busy(const fw_cu_t *c, bool on)
{
    c->io.busy(c->io.ctx, on);
}

/** @brief Whether an update may start.  @param c The sequence.  @return true when it may. */
static __attribute__((noinline)) bool fwcu_may_start(const fw_cu_t *c)
{
    return c->io.may_start(c->io.ctx);
}

/** @brief One step of the check, the update or the BUY.  @param c The sequence.  @param own The update holds the link.  @return The phase after it. */
static __attribute__((noinline)) link_uph_phase_t fwcu_step(fw_cu_t *c, bool own)
{
    return c->io.step(c->io.ctx, &c->uph, own);
}

/** @brief The clock.  @param c The sequence.  @return The time, ms. */
static __attribute__((noinline)) uint32_t fwcu_now(const fw_cu_t *c)
{
    return c->io.now(c->io.ctx);
}

/** @brief The poll's link-down edge.  @param c The sequence. */
static __attribute__((noinline)) void fwcu_take_down(const fw_cu_t *c)
{
    c->io.take_down(c->io.ctx);
}

/** @brief The link is the poll's again.  @param c The sequence. */
static __attribute__((noinline)) void fwcu_give_back(const fw_cu_t *c)
{
    c->io.give_back(c->io.ctx);
}

/** @brief Hand the view over.  @param c The sequence. */
static __attribute__((noinline)) void fwcu_publish(const fw_cu_t *c)
{
    c->io.publish(c->io.ctx, &c->view);
}

/** @brief Say it.  @param c The sequence.  @param what What. */
static __attribute__((noinline)) void fwcu_say(const fw_cu_t *c, fw_cu_say_t what)
{
    c->io.say(c->io.ctx, what);
}

/** @brief Every change of the state, and with it whether it is busy.  @param c The sequence.  @param st The state. */
static void enter(fw_cu_t *c, fw_cu_state_t st)
{
    c->state = st;
    fwcu_busy(c, st == FW_CU_UPDATING || st == FW_CU_CONFIRMING);
}

/** @brief Publish the build check.  @param c The sequence.  @param k It. */
static void publish_check(fw_cu_t *c, cu_check_t k)
{
    c->view.check = k;
    fwcu_publish(c);
}

/**
 * @brief Publish whether an update is on offer; an offer gets a number.
 * @param c       The sequence.
 * @param offered It is.
 */
static void publish_offer(fw_cu_t *c, bool offered)
{
    c->view.offered = offered;
    c->view.running = c->running;
    c->view.starts_taken = c->starts_taken;
    if (offered) {
        ++c->view.offer_gen;
    }
    fwcu_publish(c);
}

/**
 * @brief Publish the progress.  An active update withdraws the offer in the
 *        same view that shows its START taken: a render side that saw the
 *        one without the other would take the START for spent.
 * @param c      The sequence.
 * @param active The update runs.
 */
static void publish_progress(fw_cu_t *c, bool active)
{
    if (active) {
        c->view.offered = false;
    }
    c->view.active = active;
    c->view.phase = (uint8_t)c->uph.phase;
    c->view.block = c->uph.block;
    c->view.blocks = c->uph.blocks;
    c->view.starts_taken = c->starts_taken;
    fwcu_publish(c);
}

/** @brief Start the build check against the image.  @param c The sequence. */
static void check_begin(fw_cu_t *c)
{
    link_uph_check(&c->uph, c->img.image, c->img.len, fwcu_now(c));
    enter(c, FW_CU_CHECKING);
    publish_check(c, CU_CHECK_RUNNING);
}

/** @brief Start sending the image.  @param c The sequence. */
static void update_begin(fw_cu_t *c)
{
    link_uph_update(&c->uph, c->img.image, c->img.len, fwcu_now(c));
    enter(c, FW_CU_UPDATING);
    fwcu_say(c, FW_CU_SAY_STARTED);
    c->took_down = false;
    publish_progress(c, true);
    publish_check(c, CU_CHECK_UPDATING);
}

/**
 * @brief Busy first, then the question: see the file's comment.
 * @param c The sequence.
 * @return true when an update may start; it is busy then.
 */
static bool claim(const fw_cu_t *c)
{
    fwcu_busy(c, true);
    if (fwcu_may_start(c)) {
        return true;
    }
    fwcu_busy(c, false);
    return false;
}

void fw_cu_init(fw_cu_t *c, const fw_cu_io_t *io)
{
    memset(c, 0, sizeof(*c));
    c->io = *io;
}

bool fw_cu_start_fits(uint32_t start_gen, uint32_t offer_gen)
{
    return start_gen == offer_gen;
}

bool fw_cu_answered(fw_cu_t *c, uint16_t board, bool la)
{
    if (c->state == FW_CU_UPDATING) {
        return false;
    }
    c->board = board;
    c->la = la;
    return true;
}

void fw_cu_check(fw_cu_t *c, cu_version_t running)
{
    fw_coproc_image_t img;

    if (c->state == FW_CU_UPDATING) {
        return;
    }
    c->running = running;
    publish_offer(c, false);
    memset(&c->img, 0, sizeof(c->img));
    /* The logic analyser image is checked against the one carried for the
     * board: it is the image the operator chose, and it goes back to the
     * normal one only from SETUP > IOMCU. */
    if (!fwcu_image(c, c->board, c->la, &img)) {
        fwcu_say(c, c->la ? FW_CU_SAY_LA_UNCHECKED : FW_CU_SAY_NO_BOARD);
        enter(c, FW_CU_IDLE);
        publish_check(c, c->la ? CU_CHECK_NONE : CU_CHECK_NO_BOARD);
        return;
    }
    c->img = img;
    check_begin(c);
}

/** @brief The check has ended: what it found decides the offer.  @param c The sequence. */
static void checked(fw_cu_t *c)
{
    switch (c->uph.result) {
    case LINK_UPH_SAME:
        fwcu_say(c, FW_CU_SAY_SAME);
        enter(c, FW_CU_IDLE);
        publish_check(c, CU_CHECK_SAME);
        break;
    case LINK_UPH_DIFFERENT:
        publish_check(c, CU_CHECK_DIFFERENT);
        if (c->declined
            && memcmp(&c->declined_for, &c->running, sizeof(c->running)) == 0) {
            fwcu_say(c, FW_CU_SAY_WAS_DECLINED);
            enter(c, FW_CU_DECLINED);
            break;
        }
        fwcu_say(c, FW_CU_SAY_OFFERED);
        enter(c, FW_CU_OFFERED);
        publish_offer(c, true);
        break;
    case LINK_UPH_TRIAL:
        /* A new image runs on trial, and answered: that is the condition
         * for keeping it (link_pages_update.h), whichever panel sent it. */
        fwcu_say(c, FW_CU_SAY_TRIAL);
        link_uph_confirm(&c->uph, fwcu_now(c));
        enter(c, FW_CU_CONFIRMING);
        publish_check(c, CU_CHECK_UPDATING);
        break;
    case LINK_UPH_NEEDS_USB:
        fwcu_say(c, FW_CU_SAY_CHECK_USB);
        enter(c, FW_CU_IDLE);
        publish_check(c, CU_CHECK_USB);
        break;
    default:
        fwcu_say(c, FW_CU_SAY_CHECK_FAILED);
        enter(c, FW_CU_IDLE);
        publish_check(c, CU_CHECK_FAILED);
        break;
    }
}

/** @brief The BUY has ended.  @param c The sequence. */
static void confirmed(fw_cu_t *c)
{
    if (c->uph.result == LINK_UPH_UPDATED) {
        fwcu_say(c, FW_CU_SAY_KEPT);
        /* Bought, whichever panel sent it: whether it is the build this
         * panel carries is checked again, as at a link-up. */
        check_begin(c);
    } else {
        fwcu_say(c, FW_CU_SAY_NOT_KEPT);
        enter(c, FW_CU_IDLE);
        publish_check(c, CU_CHECK_FAILED);
    }
}

/**
 * @brief The update has ended, well or given up: the link goes back to the
 *        poll, which finds the IOmcu again by its identity.  The link-up
 *        after it checks the build again.
 * @param c The sequence.
 */
static void ended(fw_cu_t *c)
{
    if (c->uph.result == LINK_UPH_UPDATED) {
        fwcu_say(c, c->switch_to == 0u   ? FW_CU_SAY_UPDATED
               : c->switch_to == 1u ? FW_CU_SAY_LA_ON
                                    : FW_CU_SAY_LA_OFF);
    } else if (c->uph.result == LINK_UPH_NEEDS_USB) {
        fwcu_say(c, FW_CU_SAY_NEEDS_USB);
    } else {
        fwcu_say(c, FW_CU_SAY_FAILED);
    }
    c->switch_to = 0u;
    enter(c, FW_CU_IDLE);
    publish_check(c, CU_CHECK_NONE);
    fwcu_give_back(c);
    publish_progress(c, false);
}

/**
 * @brief A hold of SETUP > IOMCU: the image it names, for the board the
 *        IOmcu reported, sent as an update, or refused with the reason.
 * @param c  The sequence.
 * @param in What the pass reads.
 */
static void switch_start(fw_cu_t *c, const fw_cu_in_t *in)
{
    fw_coproc_image_t img;

    if (!in->link_up) {
        fwcu_say(c, FW_CU_SAY_NO_LINK);
    } else if (in->armed) {
        fwcu_say(c, FW_CU_SAY_ARMED);
    } else if (!fwcu_image(c, c->board, in->switch_la, &img)) {
        fwcu_say(c, FW_CU_SAY_NO_IMAGE);
    } else if (!claim(c)) {
        fwcu_say(c, FW_CU_SAY_SWITCH_REFUSED);
    } else {
        c->img = img;
        c->switch_to = in->switch_la ? 1u : 2u;
        update_begin(c);
    }
}

/**
 * @brief The YES behind the rbmod image's offer was taken back.  With
 *        nothing else that shows the carrier the offer goes and the build is
 *        checked against the generic image, as at a link-up.
 * @param c The sequence.
 */
static void rbmod_unsaid(fw_cu_t *c)
{
    fw_coproc_image_t img;

    if (c->view.check != CU_CHECK_RBMOD
        || (c->state != FW_CU_OFFERED && c->state != FW_CU_DECLINED)
        || !fwcu_image(c, c->board, false, &img)
        || fwcu_rbmod(c, &c->img)) {
        return;
    }
    c->img = img;
    /* A START held for the image gone fits no offer after it. */
    ++c->view.offer_gen;
    publish_offer(c, false);
    check_begin(c);
}

/**
 * @brief The generic image on the rbmod carrier, seen after a build check
 *        that found the same or another build, makes the rbmod image the
 *        offer in place of the generic one.  Seen again only after the next
 *        link-up's check.  A declined one stays declined until YES to the
 *        question about the carrier: its hold still starts it from UPDATES.
 * @param c  The sequence.
 * @param in What the pass reads.
 */
static void rbmod_pass(fw_cu_t *c, const fw_cu_in_t *in)
{
    if (in->said) {
        c->rbmod_declined = false;
    }
    if (in->unsaid) {
        rbmod_unsaid(c);
    }
    if ((c->view.check != CU_CHECK_SAME && c->view.check != CU_CHECK_DIFFERENT)
        || !fwcu_rbmod(c, &c->img)) {
        return;
    }
    fwcu_say(c, FW_CU_SAY_RBMOD);
    if (c->rbmod_declined) {
        /* Another image, declined or not: a START held before it is for the
         * image gone (fw_cu_start_fits()). */
        ++c->view.offer_gen;
    }
    enter(c, c->rbmod_declined ? FW_CU_DECLINED : FW_CU_OFFERED);
    publish_check(c, CU_CHECK_RBMOD);
    publish_offer(c, !c->rbmod_declined);
}

/**
 * @brief OFFERED or DECLINED: a decline, or a START.
 * @param c  The sequence.
 * @param in What the pass reads.
 */
static void offer_pass(fw_cu_t *c, const fw_cu_in_t *in)
{
    /* A decline counts for the offer it was given on only: one that crossed
     * a newer link-up's check is for an offer gone.  A declined update still
     * starts from SETUP > UPDATES. */
    if (c->state == FW_CU_OFFERED && in->declined_gen == c->view.offer_gen) {
        fwcu_say(c, FW_CU_SAY_DECLINED);
        enter(c, FW_CU_DECLINED);
        c->declined = true;
        c->declined_for = c->running;
        c->rbmod_declined |= c->view.check == CU_CHECK_RBMOD;
        publish_offer(c, false);
        return;
    }
    if (in->starts == c->starts_taken) {
        return;
    }
    c->starts_taken = in->starts;
    /* A refused START is spent and the offer made again, for a hold of its
     * own.  A declined one stays declined: UPDATES says why its hold is
     * grey. */
    if (!fw_cu_start_fits(in->start_gen, c->view.offer_gen)) {
        fwcu_say(c, FW_CU_SAY_START_OLD);
        publish_offer(c, c->state == FW_CU_OFFERED);
    } else if (!claim(c)) {
        fwcu_say(c, FW_CU_SAY_START_REFUSED);
        publish_offer(c, c->state == FW_CU_OFFERED);
    } else {
        update_begin(c);
    }
}

/**
 * @brief UPDATING: the link taken down once, then FW_CU_SLICE_MS of steps.
 * @param c The sequence.
 * @return true while the update holds the link.
 */
static bool update_pass(fw_cu_t *c)
{
    if (!c->took_down) {
        fwcu_take_down(c);
        c->took_down = true;
    }
    const uint32_t t0 = fwcu_now(c);
    do {
        if (fwcu_step(c, true) == LINK_UPH_DONE) {
            ended(c);
            return false;
        }
    } while ((uint32_t)(fwcu_now(c) - t0) < FW_CU_SLICE_MS);
    publish_progress(c, true);
    return true;
}

bool fw_cu_pass(fw_cu_t *c, const fw_cu_in_t *in)
{
    rbmod_pass(c, in);
    /* A hold of SETUP > IOMCU, taken while nothing else holds the update:
     * the newest of them counts. */
    if (in->switches != c->switches_taken
        && (c->state == FW_CU_IDLE || c->state == FW_CU_OFFERED
            || c->state == FW_CU_DECLINED)) {
        c->switches_taken = in->switches;
        switch_start(c, in);
    }
    switch (c->state) {
    case FW_CU_CHECKING:
        if (fwcu_step(c, false) == LINK_UPH_DONE) {
            checked(c);
        }
        return false;
    case FW_CU_CONFIRMING:
        if (fwcu_step(c, false) == LINK_UPH_DONE) {
            confirmed(c);
        }
        return false;
    case FW_CU_OFFERED:
    case FW_CU_DECLINED:
        offer_pass(c, in);
        /* Started, it holds the link from this pass on and runs from the
         * next. */
        return c->state == FW_CU_UPDATING;
    case FW_CU_UPDATING:
        return update_pass(c);
    case FW_CU_IDLE:
    default:
        /* A START given while nothing is offered is spent. */
        if (in->starts != c->starts_taken) {
            c->starts_taken = in->starts;
            publish_offer(c, false);
        }
        return false;
    }
}
