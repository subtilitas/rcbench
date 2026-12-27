/**
 * @file panel_cu_images.c
 * @brief The IOmcu images this panel build carries (panel_cu_images.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_cu_images.h"

#include <stdatomic.h>
#include <string.h>

#include "board_ask.h"
#include "coproc_update_screen.h"
#include "fw_carrier.h"
#include "fw_ota.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "out_bind.h"
#include "panel.h"
#include "panel_devimg.h"
#include "panel_devupd.h"
#include "panel_la.h"
#include "panel_link.h"
#include "panel_render.h"
#include "panel_services.h"
#include "panel_supply.h"
#include "rcbench_version.h"
#include "sense_link.h"
#include "supply.h"
#include "supply_link.h"
#include "ui_board.h"

/*
 * The IOmcu images this panel carries: the release's own, one per board,
 * embedded by the build options RCBENCH_IOMCU_BIN (the RP2350-CAN wired by
 * hand) and RCBENCH_IOMCU_RBMOD_BIN (the rbmod carrier), main/CMakeLists.txt,
 * and their logic analyser images, RCBENCH_IOMCU_LA_BIN and
 * RCBENCH_IOMCU_RBMOD_LA_BIN.
 * Each IOmcu is offered the image of the board it reports and no other,
 * with one exception: a board-1 IOmcu on the generic image whose SENSE and
 * SUPPLY pages show the rbmod carrier's INA3221 and PD mini, or whose
 * operator answered YES to the question of board_ask.h, is offered the
 * carrier's image (panel_cu_rbmod_offer(), fw_carrier.h).  A build without
 * them carries none and offers no update.
 *
 * Each image is two linker symbols, its start and its end (CU_SPAN()).
 */
#ifdef RCBENCH_IOMCU_IMAGE
/** @brief First byte of the module's IOmcu image. */
extern const uint8_t _binary_rcbench_iomcu_bin_start[];
/** @brief One past the last byte of the module's IOmcu image. */
extern const uint8_t _binary_rcbench_iomcu_bin_end[];
#endif
#ifdef RCBENCH_IOMCU_RBMOD_IMAGE
/** @brief First byte of the rbmod carrier's IOmcu image. */
extern const uint8_t _binary_rcbench_iomcu_rbmod_bin_start[];
/** @brief One past the last byte of the rbmod carrier's IOmcu image. */
extern const uint8_t _binary_rcbench_iomcu_rbmod_bin_end[];
#endif

#ifdef RCBENCH_IOMCU_LA_IMAGE
/** @brief First byte of the module's logic analyser image. */
extern const uint8_t _binary_rcbench_iomcu_la_bin_start[];
/** @brief One past the last byte of the module's logic analyser image. */
extern const uint8_t _binary_rcbench_iomcu_la_bin_end[];
#endif
#ifdef RCBENCH_IOMCU_RBMOD_LA_IMAGE
/** @brief First byte of the rbmod carrier's logic analyser image. */
extern const uint8_t _binary_rcbench_iomcu_rbmod_la_bin_start[];
/** @brief One past the last byte of the rbmod carrier's logic analyser
 *         image. */
extern const uint8_t _binary_rcbench_iomcu_rbmod_la_bin_end[];
#endif

/** @brief The length of an image between its two linker symbols @p s and
 *         @p e.  cppcheck takes them for two arrays and their difference
 *         for a subtraction across objects; to the linker they are one
 *         object.  The suppression covers this macro and nothing else. */
// cppcheck-suppress-macro subtractPointers
#define CU_SPAN(s, e) ((uint32_t)((e) - (s)))

/**
 * @brief The images this build carries, one entry per board.
 *
 * Built when it is asked for, because an image's length is the difference
 * of two linker symbols and no constant initialiser.
 *
 * @param tab  Receives 2 entries: the module's, then the carrier's; an
 *             image not carried has a NULL image and length 0.
 * @return     The entries written, 2.
 */
static size_t cu_images_normal(fw_coproc_image_t tab[2])
{
    memset(tab, 0, 2u * sizeof(tab[0]));
    tab[0].board = (uint16_t)OUTBIND_BOARD_PICO_HEADER;
    tab[1].board = (uint16_t)OUTBIND_BOARD_RBMOD;
#ifdef RCBENCH_IOMCU_IMAGE
    tab[0].image = _binary_rcbench_iomcu_bin_start;
    tab[0].len = CU_SPAN(_binary_rcbench_iomcu_bin_start,
                         _binary_rcbench_iomcu_bin_end);
#endif
#ifdef RCBENCH_IOMCU_RBMOD_IMAGE
    tab[1].image = _binary_rcbench_iomcu_rbmod_bin_start;
    tab[1].len = CU_SPAN(_binary_rcbench_iomcu_rbmod_bin_start,
                         _binary_rcbench_iomcu_rbmod_bin_end);
#endif
    return 2u;
}

/**
 * @brief The logic analyser images this build carries (RCBENCH_IOMCU_LA_BIN,
 *        RCBENCH_IOMCU_RBMOD_LA_BIN), one entry per board, as cu_images_normal().
 *
 * @param tab  Receives 2 entries: the module's, then the carrier's.
 * @return     The entries written, 2.
 */
static size_t cu_images_la(fw_coproc_image_t tab[2])
{
    memset(tab, 0, 2u * sizeof(tab[0]));
    tab[0].board = (uint16_t)OUTBIND_BOARD_PICO_HEADER;
    tab[1].board = (uint16_t)OUTBIND_BOARD_RBMOD;
#ifdef RCBENCH_IOMCU_LA_IMAGE
    tab[0].image = _binary_rcbench_iomcu_la_bin_start;
    tab[0].len = CU_SPAN(_binary_rcbench_iomcu_la_bin_start,
                         _binary_rcbench_iomcu_la_bin_end);
#endif
#ifdef RCBENCH_IOMCU_RBMOD_LA_IMAGE
    tab[1].image = _binary_rcbench_iomcu_rbmod_la_bin_start;
    tab[1].len = CU_SPAN(_binary_rcbench_iomcu_rbmod_la_bin_start,
                         _binary_rcbench_iomcu_rbmod_la_bin_end);
#endif
    return 2u;
}

size_t panel_cu_images(fw_coproc_image_t tab[2], bool la)
{
    return la ? cu_images_la(tab) : cu_images_normal(tab);
}

bool panel_cu_carries(uint16_t board, bool la)
{
    fw_coproc_image_t tab[2];
    const size_t n = panel_cu_images(tab, la);
    return fw_coproc_image(tab, n, board) != NULL;
}

bool panel_cu_any_image(void)
{
    fw_coproc_image_t tab[2];
    const size_t n = cu_images_normal(tab);
    for (size_t i = 0; i < n; ++i) {
        if (tab[i].len != 0u) {
            return true;
        }
    }
    return false;
}

_Static_assert(FW_CARRIER_GENERIC_BOARD == (unsigned)OUTBIND_BOARD_PICO_HEADER,
               "the generic image reports the pico-header board");
_Static_assert(FW_CARRIER_RBMOD_BOARD == (unsigned)OUTBIND_BOARD_RBMOD,
               "the carrier's image reports the rbmod board");

/** @brief Render side -> control task: YES to IS THE MODULE ON THE RBMOD
 *         CARRIER? is stored. */
static atomic_bool s_rbmod_said;
/** @brief Render side -> control task: a YES fw_cu_pass() has not seen. */
static atomic_bool s_rbmod_said_new;

bool panel_cu_ask(bool link_up, const cu_snap_t *cs, bool idle)
{
    const board_ask_feed_t f = {
        .now_ms     = now_ms(),
        .link_up    = link_up,
        .board      = ui_board(),
        .la_image   = panel_la_image(),
        .check      = (cu_check_t)cs->check,
        .carried    = panel_cu_carries((uint16_t)OUTBIND_BOARD_RBMOD, false),
        .update_run = fw_ota_run_active() || !fw_ota_run_settled(),
        .idle       = idle && !arm_live_or_coming() && !panel_devupd_busy()
                      && !panel_devimg_busy(),
    };
    board_ask_drive(&f);
    if (board_ask_take_yes()) {
        /* The new YES first: the control task clears an old decline
         * before it makes the offer. */
        atomic_store(&s_rbmod_said_new, true);
    }
    atomic_store(&s_rbmod_said, board_ask_said() == BOARD_ASK_SAID_YES);
    return board_ask_holds_offer();
}

bool panel_cu_take_said(void)
{
    return atomic_exchange(&s_rbmod_said_new, false);
}

bool panel_cu_take_unsaid(void)
{
    static bool was;             /* the control task's only */
    const bool said = atomic_load(&s_rbmod_said);
    const bool unsaid = was && !said;
    was = said;
    return unsaid;
}

bool panel_cu_rbmod_offer(uint16_t board, bool la, fw_coproc_image_t *img)
{
    fw_carrier_facts_t f = {
        .board = board,
        .la_image = la,
        .said = atomic_load(&s_rbmod_said),
        .i3221_addr = sense_link_i3221_addr(&s_sense_link),
        .sense_flags = sense_link_flags(&s_sense_link),
        .i3221_id = sense_link_id(&s_sense_link, SENSE_LINK_INA3221),
    };
    f.sense_known = sense_link_held_pins(&s_sense_link, &f.sda, &f.scl);
    f.supply_known = supply_link_held_pins(&s_supply_link, &f.pd_tx,
                                           &f.pd_rx);
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    supply_link_state(&s_supply_link, now_ms(), &st);
    f.pd_online = st.online;
    if (img == NULL || !fw_carrier_generic_on_rbmod(&f)) {
        return false;
    }
    fw_coproc_image_t tab[2];
    const size_t n = cu_images_normal(tab);
    const fw_coproc_image_t *r =
        fw_coproc_image(tab, n, (uint16_t)OUTBIND_BOARD_RBMOD);
    if (r == NULL) {
        return false;
    }
    *img = *r;
    return true;
}

/*
 * The rc is IDENTITY register 9, from protocol 4.50; an IOmcu before it,
 * another major or a read without data leaves the rc unknown, which is
 * never the carried build's.
 */
cu_version_t cu_read_running(const link_msg_t *reply)
{
    uint16_t rc = 0u;
    bool rc_read = false;
    if (coproc_update_rc_served(reply->regs[LINK_ID_PROTOCOL_MAJOR],
                                reply->regs[LINK_ID_PROTOCOL_MINOR])) {
        link_msg_t rr;
        memset(&rr, 0, sizeof(rr));
        if (read_regs(&s_host, LINK_PAGE_IDENTITY, LINK_ID_FIRMWARE_RC, 1u,
                      &rr)
            && rr.op == LINK_OP_DATA && rr.count >= 1u) {
            rc = rr.regs[0];
            rc_read = true;
        }
    }
    return coproc_update_running(reply->regs[LINK_ID_FIRMWARE_MAJOR],
                                 reply->regs[LINK_ID_FIRMWARE_MINOR],
                                 reply->regs[LINK_ID_FIRMWARE_PATCH],
                                 rc_read, rc);
}

cu_version_t panel_cu_carried(void)
{
    return (cu_version_t){ RCBENCH_VERSION_MAJOR, RCBENCH_VERSION_MINOR,
                           RCBENCH_VERSION_PATCH, RCBENCH_VERSION_RC };
}
