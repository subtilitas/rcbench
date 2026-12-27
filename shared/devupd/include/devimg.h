/**
 * @file devimg.h
 * @brief The images the panel sends to the C6 radio, the M5Stack Dial, the
 *        power node, the balance node and the display node, fetched when an
 *        update asks for one: their names in a release, the SD card's
 *        fallback, their checks and the state of one image from the hold to
 *        the update's start.
 *
 * The panel image carries none of them.  Each is a file of the release the
 * panel runs (tag vMAJOR.MINOR.PATCH or vMAJOR.MINOR.PATCH-rcN of
 * RCBENCH_VERSION_STRING; VERSION below is that text without the "v"):
 *
 *   C6 radio      rcbench-c6-ESPHOSTED.bin, ESPHOSTED its esp_hosted version
 *   Dial          rcbench-dial-VERSION.bin
 *   power node    rcbench-node-pwr-VERSION.bin
 *   balance node  rcbench-node-bal-VERSION.bin
 *   display node  rcbench-node-display-VERSION.bin, the power role on the
 *                 ES3C28P (ESP32-S3) board
 *   Dial K518     rcbench-dial-k518-VERSION.bin, the Dial firmware on the
 *                 Guition JC3636K518C knob (ESP32-S3)
 *   1.85 node     rcbench-node-ws185-VERSION.bin, the node on the
 *                 Waveshare ESP32-S3-Touch-LCD-1.85 in either of its
 *                 roles, power or angle
 *   1.69 node     rcbench-node-ws169-VERSION.bin, the node on the
 *                 Waveshare ESP32-S3-Touch-LCD-1.69 in either of its
 *                 roles, angle or power
 *
 * No image is for the discontinued Waveshare ESP32-C6-Touch-LCD-1.47: a node
 * on it (RCNODE_BOARD_C6147, BLEOTA_KIND_NODE_C6147) is offered none.
 *
 * The power node's row sends the image of the board the node's INFO names
 * (devimg_pnode_image()), and only after devimg_fits() holds the image's
 * head to that board's chip and BLEOTA_KIND_*.  A node that names its image
 * kind in CONFIG gets that kind's image on either node row
 * (devimg_node_image()): a C6 node switched to the other role keeps its
 * image.  The Dial's row sends the image of the board the Dial's INFO names
 * (devimg_dial_image()), held to it by devimg_fits() as well.
 *
 * An update's hold takes its image from one of three places
 * (devimg_src()): the memory, when an earlier hold fetched it; GitHub,
 * through the panel's own download path (wa_run_device()), checked against
 * the release's SHA256SUMS; or the SD card, the same file name in
 * DEVIMG_DIR.  A download that failed sends the next hold to the card; a
 * card read that failed sends the next hold to GitHub again.  Without a
 * home network every hold reads the card.  Wherever it came from, the
 * image passes devimg_verify() before a sender gets it.
 *
 * A failure is named by a code of a letter and two digits
 * (devimg_failed()): D and the download's wa_got_t, S and the card's
 * devimg_card_t, V and devimg_verify()'s devimg_err_t.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework);
 * the panel's end is firmware/panel/main/panel_devimg.c.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_DEVIMG_H
#define RCBENCH_DEVIMG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fw_image.h"
#include "base_sha256.h"
#include "fw_sig.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The images, in UPDATES' order. */
typedef enum {
    DEVIMG_C6 = 0, /**< the board's ESP32-C6 radio, over SDIO */
    DEVIMG_DIAL,   /**< the M5Stack Dial, over Bluetooth LE */
    DEVIMG_PNODE,  /**< the power node, over Bluetooth LE */
    DEVIMG_BAL,    /**< the balance node, over Bluetooth LE */
    DEVIMG_PNODE_S3, /**< the display node: the power node on the ES3C28P,
                          over Bluetooth LE */
    DEVIMG_DIAL_K518, /**< the Dial firmware on the Guition JC3636K518C,
                           over Bluetooth LE */
    DEVIMG_NODE_WS185, /**< the node on the Waveshare
                            ESP32-S3-Touch-LCD-1.85, over Bluetooth LE */
    DEVIMG_HOLE_C6147, /**< 7, the reserved kind BLEOTA_KIND_NODE_C6147: no
                            image, no name, no slot */
    DEVIMG_NODE_WS169, /**< the node on the Waveshare
                            ESP32-S3-Touch-LCD-1.69, over Bluetooth LE */
    DEVIMG_COUNT,  /**< the count, BLEOTA_KIND_MAX + 1 */
} devimg_id_t;

/** @brief The SD card's folder for the images, from the card's root. */
#define DEVIMG_DIR      "BENCH/UPDATES"
/** @brief The checksums file the card's folder may hold beside them. */
#define DEVIMG_SUMS     "SHA256SUMS"
/** @brief Bytes of a file name, its terminator included: the longest,
 *         "rcbench-node-display-65535.65535.65535-rc255.bin", has 48. */
#define DEVIMG_NAME_MAX 50u
/** @brief Bytes of a card path, DEVIMG_DIR "/" and the name. */
#define DEVIMG_PATH_MAX (sizeof(DEVIMG_DIR) + DEVIMG_NAME_MAX)
/** @brief Bytes of a failure's code: a letter, two digits, a terminator. */
#define DEVIMG_CODE_MAX 4u
/** @brief From the image's arrival, how long the update it was fetched
 *         for may wait for its gate to open, ms: the radio going off after
 *         the download and its time request. */
#define DEVIMG_OWED_MS  20000u

/**
 * @brief The image's file name in release @p v's assets.
 * @param id  the image
 * @param v   the C6's esp_hosted version for DEVIMG_C6, else the panel's
 * @param out takes the name
 * @param n   bytes of @p out, DEVIMG_NAME_MAX is enough
 * @return false for an @p id out of range or a name that does not fit
 */
bool devimg_name(devimg_id_t id, fw_version_t v, char *out, size_t n);

/**
 * @brief The image's path on the card, DEVIMG_DIR "/" devimg_name().
 * @param id  the image
 * @param v   as devimg_name()
 * @param out takes the path
 * @param n   bytes of @p out, DEVIMG_PATH_MAX is enough
 * @return false as devimg_name()
 */
bool devimg_card_path(devimg_id_t id, fw_version_t v, char *out, size_t n);

/**
 * @brief The most bytes the image may have: its device's slot.
 * @param id the image
 * @return the slot's bytes, 0 for an @p id out of range or without an
 *         image
 */
uint32_t devimg_slot(devimg_id_t id);

/**
 * @brief The image the power node's row offers for the board the node's
 *        INFO names (RCNODE_BOARD_*, protocols/rcnode).
 * @param board the board; 0 before any INFO
 * @return DEVIMG_PNODE for the ESP32-C6-Zero and for 0, DEVIMG_PNODE_S3
 *         for the ES3C28P, DEVIMG_NODE_WS185 for the Waveshare
 *         ESP32-S3-Touch-LCD-1.85, DEVIMG_NODE_WS169 for the
 *         ESP32-S3-Touch-LCD-1.69, DEVIMG_COUNT for a board no release
 *         image is for (RCNODE_BOARD_C6147 among them)
 */
devimg_id_t devimg_pnode_image(uint8_t board);

/**
 * @brief The image a node's row sends, by the image kind the node's
 *        CONFIG names (rcnode_cfg_kind()).  A C6 node runs either role
 *        from either C6 image (ncore_role.h) and takes only its own
 *        image's kind (BLEOTA_E_KIND otherwise): the power image in the
 *        balance role takes DEVIMG_PNODE, the balance image in the power
 *        role DEVIMG_BAL.
 * @param row  the row's image by its role: DEVIMG_BAL for the balance
 *             row, devimg_pnode_image() for the power node's row
 * @param kind the kind the node names; 0 from a node built before the kind
 * @return the image of a node kind (BLEOTA_KIND_NODE_POWER, _NODE_BAL,
 *         _NODE_POWER_S3, _NODE_WS185, _NODE_WS169); DEVIMG_COUNT for
 *         BLEOTA_KIND_NODE_C6147, which no release image takes; @p row for
 *         0 or any other kind, and DEVIMG_COUNT when @p row is
 *         DEVIMG_COUNT (a board no image is for).  devimg_fits() holds the
 *         image to the node's board before the first byte goes out.
 */
devimg_id_t devimg_node_image(devimg_id_t row, uint8_t kind);

/** @brief A role's bit in devimg_node_roles()' mask, RCNODE_ROLE_* 1 to 7:
 *         the bit of ncore_role.h's NCORE_ROLE_BIT(). */
#define DEVIMG_ROLE_BIT(r) ((uint8_t)(1u << (r)))

/**
 * @brief The roles a node image runs, by the board the node's INFO names
 *        and the image kind its CONFIG names: the roles SETUP > WIRELESS'
 *        NODE ROLE offers (RCNODE_OP_ROLE).  The node's own table
 *        (firmware/node/main/common/node_roles.c) holds the same masks for the
 *        images it builds; test_devimg_board compares the two.  C6147 is
 *        the discontinued board: its nodes in use keep their role choice.
 *
 * | Board         | Kind | Roles           |
 * |---------------|------|-----------------|
 * | C6-Zero (1)   | 2, 3 | POWER, BALANCE  |
 * | ES3C28P (2)   | 4    | POWER           |
 * | WS185 (3)     | 6    | POWER, ANGLE    |
 * | C6147 (4)     | 7    | ANGLE, POWER    |
 * | WS169 (5)     | 8    | ANGLE, POWER    |
 *
 * @param board RCNODE_BOARD_*
 * @param kind  BLEOTA_KIND_*; 0 from a node built before the kind
 * @return DEVIMG_ROLE_BIT() of each role; 0 for kind 0, the servo image
 *         and any pair no image has
 */
uint8_t devimg_node_roles(uint8_t board, uint8_t kind);

/**
 * @brief The image the Dial's row offers for the board the Dial's INFO
 *        names (DK_HW_*, protocols/dialknob).
 * @param hw the board; 0 before an INFO of the panel's protocol
 * @return DEVIMG_DIAL for the M5Stack Dial and for 0, DEVIMG_DIAL_K518
 *         for the Guition JC3636K518C, DEVIMG_COUNT for a board no
 *         release image is for
 */
devimg_id_t devimg_dial_image(uint8_t hw);

/** @brief The first release whose K518 image reads its touch.  Its INFO has
 *         no room for an rc, so the rcs of this number look alike. */
#define DEVIMG_K518_TOUCH_SINCE ((fw_version_t){ 0u, 24u, 1u, 0u })

/**
 * @brief Whether a device cannot accept an update over Bluetooth LE before
 *        one flash over USB: a Guition JC3636K518C on firmware that reads
 *        no touch never answers the update's question.
 * @param id      the image its row sends
 * @param running the version its INFO names
 * @return true for DEVIMG_DIAL_K518 below DEVIMG_K518_TOUCH_SINCE
 */
bool devimg_usb_first(devimg_id_t id, fw_version_t running);

/**
 * @brief A row's image follows its node's board: @p row takes @p now.
 *        The board is pnode_ctl_board()'s, which a reconnect of the same
 *        address does not change, so only a new INFO or an address change
 *        moves the image.
 * @param row the row's image, updated
 * @param now the image the row sends now
 * @return the image the row sent before, whose owed update the caller
 *         drops (devimg_cancel()); DEVIMG_COUNT when the image is the same
 */
devimg_id_t devimg_follow(devimg_id_t *row, devimg_id_t now);

/**
 * @brief The BLEOTA_KIND_* the image's device takes.
 * @param id the image
 * @return the kind; 0 for the C6 radio and for an @p id out of range
 */
uint8_t devimg_kind(devimg_id_t id);

/** @brief What devimg_verify() refuses. */
typedef enum {
    DEVIMG_OK = 0,
    DEVIMG_E_SIZE,    /**< empty, or over the device's slot           */
    DEVIMG_E_HASH,    /**< its SHA-256 is not the one given            */
    DEVIMG_E_CHECK,   /**< fw_image_check_as() refused it: see why     */
    DEVIMG_E_ROLE,    /**< the role in its head names another device   */
    DEVIMG_E_VERSION, /**< it is another version than the one wanted   */
    DEVIMG_E_ID,      /**< an image number out of range                */
    DEVIMG_E_SIG,     /**< no valid release signature, in a build that
                           enforces it (devimg_sig_policy())          */
} devimg_err_t;

/**
 * @brief An SD-card file's detached signature, the file's name and ".sig"
 *        beside it, judged as a download's (wa_fetch.h) before the release
 *        key is asked: none beside it is FW_SIG_NONE, one outside
 *        FW_SIG_MIN to FW_SIG_MAX bytes is FW_SIG_FORM.
 * @param present the card holds the .sig file
 * @param sig     its bytes
 * @param sig_n   their count
 * @param verdict takes the verdict when the key is not asked
 * @return true when the release key judges it (fw_sign.h); false with
 *         @p verdict set otherwise
 */
bool devimg_card_sig(bool present, const uint8_t *sig, uint32_t sig_n,
                     fw_sig_t *verdict);

/**
 * @brief The panel image's signature policy (fw_sig.h) for a device image:
 *        a valid signature passes; any other verdict passes with a warning
 *        while @p enforce is false, and is refused while it is true.
 * @param s       the verdict
 * @param enforce fw_sig_enforced() on the panel
 * @return DEVIMG_OK, or DEVIMG_E_SIG
 */
devimg_err_t devimg_sig_policy(fw_sig_t s, bool enforce);

/**
 * @brief Every check an image passes before a sender gets it.
 *
 * Size against the slot; the SHA-256 of every byte against @p sha_want when
 * one is given; the ESP-IDF application checks for the device's chip and
 * project (fw_c6_image_check() for the C6, fw_image_check_as() for the
 * others), which hold the image's own appended SHA-256; for a Dial or a
 * node the role in its head (bleota_head_check()); and its version against
 * @p want.
 *
 * @param id       the image
 * @param img      its bytes
 * @param n        their count
 * @param want     the version it must carry
 * @param sha_want the SHA-256 it must have, NULL for none to check
 * @param info     takes its header information, may be NULL
 * @param sha      takes the SHA-256 of every byte, may be NULL
 * @param why      takes fw_image_check_as()'s refusal for DEVIMG_E_CHECK,
 *                 may be NULL
 * @return DEVIMG_OK, or the first check that refused it
 */
devimg_err_t devimg_verify(devimg_id_t id, const uint8_t *img, uint32_t n,
                           fw_version_t want, const uint8_t *sha_want,
                           fw_image_info_t *info,
                           uint8_t sha[BASE_SHA256_BYTES], fw_err_t *why);

/**
 * @brief The last check before a power node's or a Dial's image is sent:
 *        the board the device's INFO names takes image @p id (the
 *        ESP32-C6-Zero DEVIMG_PNODE and DEVIMG_BAL, any other board the one
 *        of devimg_pnode_image() or devimg_dial_image()), and the image's
 *        head names that board's chip and BLEOTA_KIND_*
 *        (bleota_head_check()).
 * @param id    the image about to be sent
 * @param board the board the device's INFO named on the link that
 *              reported its version: RCNODE_BOARD_* for a node's image,
 *              DK_HW_* for a Dial's; 0 is no INFO, which a node's image
 *              refuses and a Dial's takes as the M5Stack Dial
 * @param img   the image's bytes
 * @param n     their count
 * @return DEVIMG_OK; DEVIMG_E_ID for an @p id out of range, a board no
 *         image is for or one that takes another image; DEVIMG_E_ROLE for
 *         a head that names another chip or kind
 */
devimg_err_t devimg_fits(devimg_id_t id, uint8_t board, const uint8_t *img,
                         uint32_t n);

/** @brief Why a card read gave no image. */
typedef enum {
    DEVIMG_CARD_OK = 0,
    DEVIMG_CARD_NONE,    /**< no card is mounted                       */
    DEVIMG_CARD_NO_FILE, /**< the file is not in DEVIMG_DIR            */
    DEVIMG_CARD_READ,    /**< a read failed or ended short             */
    DEVIMG_CARD_SIZE,    /**< empty, or over the device's slot         */
    DEVIMG_CARD_MEMORY,  /**< no memory for it                         */
    DEVIMG_CARD_SUMS,    /**< DEVIMG_SUMS is there and out of form, or
                              names the file twice                     */
} devimg_card_t;

/** @brief Where the next hold takes the image from. */
typedef enum {
    DEVIMG_SRC_NET = 0, /**< GitHub, the release the panel runs */
    DEVIMG_SRC_CARD,    /**< the SD card's DEVIMG_DIR           */
    DEVIMG_SRC_RAM,     /**< the memory: an earlier hold got it */
} devimg_src_t;

/** @brief Where one image stands. */
typedef enum {
    DEVIMG_IDLE = 0, /**< none in memory, none on the way     */
    DEVIMG_FETCH,    /**< the download runs                   */
    DEVIMG_CARD,     /**< the card read and the checks run    */
    DEVIMG_VERIFY,   /**< a downloaded file's checks run      */
    DEVIMG_READY,    /**< checked, in memory, kept to the restart */
} devimg_st_t;

/** @brief What a waiting update does next (devimg_owed_step()). */
typedef enum {
    DEVIMG_OWED_NONE = 0, /**< no update waits for this image       */
    DEVIMG_OWED_WAIT,     /**< the image or the gate is still owed  */
    DEVIMG_OWED_FIRE,     /**< start the update now                 */
    DEVIMG_OWED_DROP,     /**< the gate stayed shut: the update does not
                               start; the image stays for the next hold */
} devimg_owed_t;

/** @brief One image: where it stands, its last failure, the update owed. */
typedef struct {
    devimg_st_t st;          /**< where it stands                       */
    bool        from_card;   /**< the attempt under way, or the last,
                                  reads the card                        */
    bool        net_failed;  /**< the last attempt was a download, and
                                  it failed: the next hold reads the card */
    bool        owed;        /**< the hold that started it waits for it
                                  to start the update                   */
    uint32_t    owed_ms;     /**< READY with owed: when it arrived, ms  */
    char        code[DEVIMG_CODE_MAX]; /**< the last failure's code since
                                  the last start, "" for none           */
} devimg_slot_t;

/**
 * @brief No image, no failure.
 * @param s the image's state
 */
void devimg_init(devimg_slot_t *s);

/**
 * @brief Where the next hold takes the image from.
 * @param s        the image's state
 * @param have_net a home network is kept
 * @return RAM when READY; CARD without a home network or after a failed
 *         download; NET otherwise
 */
devimg_src_t devimg_src(const devimg_slot_t *s, bool have_net);

/**
 * @brief Whether a download, a card read or the checks run.
 * @param s the image's state
 * @return true for FETCH, CARD and VERIFY
 */
bool devimg_busy(const devimg_slot_t *s);

/**
 * @brief Whether the row shows the update as under way: the image is on
 *        its way, or it arrived and the update the hold asked for is
 *        still owed (the radio's wait).  The row offers no other control
 *        then, and CANCEL UPDATE stays (devimg_cancel()).
 * @param s the image's state
 * @return true for FETCH, CARD and VERIFY, and while owed
 */
bool devimg_pending(const devimg_slot_t *s);

/**
 * @brief A hold starts the image's way from @p src: FETCH for NET, CARD for
 *        CARD; the update is owed.  The last failure's code clears.
 *        Nothing changes while one runs, or for RAM.
 * @param s   the image's state
 * @param src devimg_src()'s answer
 * @return true when the state moved
 */
bool devimg_begin(devimg_slot_t *s, devimg_src_t src);

/**
 * @brief The download ended with the file in memory: its checks follow.
 * @param s the image's state; nothing changes outside FETCH
 */
void devimg_fetched(devimg_slot_t *s);

/**
 * @brief The image arrived and passed its checks at @p now_ms.
 * @param s      the image's state; nothing changes outside CARD and VERIFY
 * @param now_ms the clock, ms
 */
void devimg_ready(devimg_slot_t *s, uint32_t now_ms);

/**
 * @brief The attempt under way failed: no image, the update not owed, the
 *        code @p kind and @p n, and the next hold's place: the card after a
 *        download, GitHub after a card read.
 * @param s    the image's state; nothing changes unless one runs
 * @param kind 'D' download, 'S' card, 'V' the checks
 * @param n    the reason's number, 0 to 99
 */
void devimg_failed(devimg_slot_t *s, char kind, unsigned n);

/**
 * @brief CANCEL UPDATE for the update the hold owes: it no longer starts.
 *        A download, a card read or the checks under way go on; an image
 *        that passes stays READY for the next hold.
 * @param s the image's state
 * @return true when an update was owed
 */
bool devimg_cancel(devimg_slot_t *s);

/**
 * @brief The update owed once the image is READY: start it when its gate
 *        is open, wait while @p wait holds and DEVIMG_OWED_MS has not
 *        passed since the arrival, else drop it.  FIRE and DROP clear owed.
 * @param s      the image's state
 * @param open   the update's gate is open: its hold would start it now
 * @param wait   the gate is shut for a reason that clears by itself (the
 *               radio going off after the download)
 * @param now_ms the clock, ms
 * @return what the caller does
 */
devimg_owed_t devimg_owed_step(devimg_slot_t *s, bool open, bool wait,
                               uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_DEVIMG_H */
