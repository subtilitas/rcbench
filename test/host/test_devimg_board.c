/**
 * @file
 * @brief The display node's image beside the C6 power node's (shared/devupd/
 *         devimg.c): the release asset rcbench-node-display-<version>.bin and
 *         its card path, the longest name at its bound, the image the power
 *         node's row picks for the board its INFO names (C6-Zero, ES3C28P, none
 *         yet, a board no image is for), the image the kind a node's CONFIG
 *         names picks over its row (a C6 node in the other image's role; 0 from
 *         a node built before keeps the row's), the last check before sending
 *         (the board takes the image, the C6-Zero both C6 images, the head
 *         names its chip and kind: a C6 image for the display node, a display
 *         image for the C6 node, a Dial or balance image for either, an image
 *         number or board out of range), the checks a downloaded display image
 *         passes (chip, role, version: older and newer refused as for the C6
 *         node's), the signature path of its card file, a release whose
 *         SHA256SUMS has no line for the file, and every asset name of a
 *         release at the widest version inside SHA256SUMS' bound; the 1.85's
 *         and the 1.69's kinds picking their own images over either node row,
 *         the discontinued C6-1.47 without one, and the roles each node image
 *         runs by board and kind (NODE ROLE's list), held to the node's own
 *         table (firmware/node/main/common/node_roles.c).
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "bleota.h"
#include "devimg.h"
#include "devupd.h"
#include "dialknob.h"
#include "fw_c6.h"
#include "fw_fixture.h"
#include "fw_release.h"
#include "ncore_role.h"
#include "node_roles.h"
#include "rcnode.h"

static uint8_t *g_img;

static const fw_version_t k_rel = { 0u, 23u, 18u, 0u };

/* An application for @p chip and @p project at @p version with the role
 * @p kind in its head; the checksum and the appended SHA-256 written again
 * over it. */
static uint32_t make(uint16_t chip, const char *project, const char *version,
                     uint8_t kind)
{
    fw_fix_t f = fw_fix_default();
    f.chip = chip;
    f.project = project;
    f.version = version;
    f.body = 4000u;
    const uint32_t len = fw_fix_make(&f, g_img);
    uint8_t role[BLEOTA_ROLE_LEN];
    memset(role, 0, sizeof(role));
    fw_put32(role, BLEOTA_ROLE_MAGIC);
    role[4] = kind;
    role[5] = BLEOTA_PROTO;
    uint8_t x = 0u;
    for (unsigned i = 0; i < BLEOTA_ROLE_LEN; ++i) {
        x ^= (uint8_t)(g_img[BLEOTA_HEAD_ROLE + i] ^ role[i]);
        g_img[BLEOTA_HEAD_ROLE + i] = role[i];
    }
    g_img[len - 33u] ^= x;               /* the checksum byte */
    base_sha256(g_img, len - 32u, g_img + len - 32u);
    return len;
}

/* The display node's application at @p version. */
static uint32_t display(const char *version)
{
    return make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_NODE, version,
                BLEOTA_KIND_NODE_POWER_S3);
}

/* The C6 power node's application at @p version. */
static uint32_t c6_power(const char *version)
{
    return make(FW_CHIP_ESP32C6, DEVUPD_PROJECT_NODE, version,
                BLEOTA_KIND_NODE_POWER);
}

/* ---------------------------------------------------------- the names */

TEST_CASE(the_display_image_has_its_release_asset_name_and_card_path)
{
    char n[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_PNODE_S3, k_rel, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-node-display-0.23.18.bin");
    char p[DEVIMG_PATH_MAX];
    CHECK(devimg_card_path(DEVIMG_PNODE_S3, k_rel, p, sizeof(p)));
    CHECK_STR_EQ(p, "BENCH/UPDATES/rcbench-node-display-0.23.18.bin");
    CHECK_EQ(devimg_slot(DEVIMG_PNODE_S3), DEVUPD_SLOT_NODE);
    /* The C6 power node keeps its own name. */
    CHECK(devimg_name(DEVIMG_PNODE, k_rel, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-node-pwr-0.23.18.bin");
}

TEST_CASE(the_longest_display_name_fits_DEVIMG_NAME_MAX_and_a_byte_less_fails)
{
    const fw_version_t wide = { 65535u, 65535u, 65535u, 0u };
    char n[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_PNODE_S3, wide, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-node-display-65535.65535.65535.bin");
    CHECK_EQ(strlen(n), 42u);
    CHECK(devimg_name(DEVIMG_PNODE_S3, wide, n, 43u));
    CHECK(!devimg_name(DEVIMG_PNODE_S3, wide, n, 42u));
    char p[DEVIMG_PATH_MAX];
    CHECK(devimg_card_path(DEVIMG_PNODE_S3, wide, p, sizeof(p)));
    CHECK(!devimg_card_path(DEVIMG_PNODE_S3, wide, p, strlen(p)));
    /* A release candidate's names carry its rc; the widest fills
     * DEVIMG_NAME_MAX but one byte. */
    const fw_version_t wide_rc = { 65535u, 65535u, 65535u, 255u };
    CHECK(devimg_name(DEVIMG_PNODE_S3, wide_rc, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-node-display-65535.65535.65535-rc255.bin");
    CHECK_EQ(strlen(n), 48u);
    CHECK(!devimg_name(DEVIMG_PNODE_S3, wide_rc, n, 48u));
    CHECK(devimg_card_path(DEVIMG_PNODE_S3, wide_rc, p, sizeof(p)));
    const fw_version_t rc1 = { 0u, 24u, 0u, 1u };
    CHECK(devimg_name(DEVIMG_DIAL, rc1, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-dial-0.24.0-rc1.bin");
}

/* Every asset a release publishes, at the widest version: SHA256SUMS
 * holds a line for each within FW_REL_SUMS_MAX, and the display node's
 * application is found there. */
TEST_CASE(a_widest_releases_sums_hold_every_asset_and_find_the_display_image)
{
    static const char *const k_stem[] = {
        "rcbench-panel-p4-v%s.zip", "rcbench-panel-p4-v%s.bin",
        "rcbench-iomcu-v%s.zip", "rcbench-iomcu-rbmod-v%s.zip",
        "rcbench-c6-%s.bin", "rcbench-c6-merged-%s.bin",
        "rcbench-dial-%s.bin", "rcbench-dial-merged-%s.bin",
        "rcbench-node-pwr-%s.bin", "rcbench-node-pwr-merged-%s.bin",
        "rcbench-node-bal-%s.bin", "rcbench-node-bal-merged-%s.bin",
        "rcbench-node-display-%s.bin", "rcbench-node-display-merged-%s.bin",
    };
    static char text[FW_REL_SUMS_MAX + 1u];
    size_t at = 0u;
    for (unsigned i = 0; i < sizeof(k_stem) / sizeof(k_stem[0]); ++i) {
        char name[64];
        snprintf(name, sizeof(name), k_stem[i], "65535.65535.65535");
        at += (size_t)snprintf(text + at, sizeof(text) - at,
                               "%064x  ./%s\n", i, name);
        CHECK(at < sizeof(text));
    }
    CHECK(at <= FW_REL_SUMS_MAX);
    char want[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_PNODE_S3,
                      (fw_version_t){ 65535u, 65535u, 65535u, 0u }, want,
                      sizeof(want)));
    uint8_t sha[BASE_SHA256_BYTES];
    CHECK_EQ(fw_release_parse_sums(text, at, want, sha), FW_REL_OK);
    CHECK_EQ(sha[31], 12u);               /* its own line, the 13th */
}

/* A release from before the display node's application was published:
 * SHA256SUMS has no line for it, and the download ends there with the
 * existing text (UPD_REL_SUMS_NONE). */
TEST_CASE(a_release_without_the_display_image_has_no_sums_line_for_it)
{
    const char text[] =
        "0000000000000000000000000000000000000000000000000000000000000001"
        "  ./rcbench-node-pwr-0.23.17.bin\n"
        "0000000000000000000000000000000000000000000000000000000000000002"
        "  ./rcbench-node-display-merged-0.23.17.bin\n";
    char name[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_PNODE_S3, (fw_version_t){ 0u, 23u, 17u, 0u }, name,
                      sizeof(name)));
    uint8_t sha[BASE_SHA256_BYTES];
    CHECK_EQ(fw_release_parse_sums(text, sizeof(text) - 1u, name, sha),
             FW_REL_SUMS_NONE);
    CHECK(devimg_name(DEVIMG_PNODE, (fw_version_t){ 0u, 23u, 17u, 0u }, name,
                      sizeof(name)));
    CHECK_EQ(fw_release_parse_sums(text, sizeof(text) - 1u, name, sha),
             FW_REL_OK);
}

/* ------------------------------------------------------ the selection */

TEST_CASE(the_power_node_row_picks_the_image_of_its_boards_info)
{
    CHECK_EQ(devimg_pnode_image(RCNODE_BOARD_C6_ZERO), DEVIMG_PNODE);
    CHECK_EQ(devimg_pnode_image(RCNODE_BOARD_ES3C28P), DEVIMG_PNODE_S3);
    CHECK_EQ(devimg_pnode_image(RCNODE_BOARD_WS185), DEVIMG_NODE_WS185);
    CHECK_EQ(devimg_pnode_image(RCNODE_BOARD_WS169), DEVIMG_NODE_WS169);
    /* No INFO yet: the C6-Zero's, as before INFO named a board. */
    CHECK_EQ(devimg_pnode_image(0u), DEVIMG_PNODE);
    /* A board no image is for, the discontinued C6-1.47 among them: none,
     * the row reads NO FIRMWARE. */
    CHECK_EQ(devimg_pnode_image(RCNODE_BOARD_C6147), DEVIMG_COUNT);
    CHECK_EQ(devimg_pnode_image(RCNODE_BOARD_WS169 + 1u), DEVIMG_COUNT);
    CHECK_EQ(devimg_pnode_image(0xFFu), DEVIMG_COUNT);
}

TEST_CASE(each_image_names_the_kind_its_device_takes)
{
    CHECK_EQ(devimg_kind(DEVIMG_C6), 0u);
    CHECK_EQ(devimg_kind(DEVIMG_DIAL), BLEOTA_KIND_DIAL);
    CHECK_EQ(devimg_kind(DEVIMG_PNODE), BLEOTA_KIND_NODE_POWER);
    CHECK_EQ(devimg_kind(DEVIMG_BAL), BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(devimg_kind(DEVIMG_PNODE_S3), BLEOTA_KIND_NODE_POWER_S3);
    CHECK_EQ(devimg_kind(DEVIMG_DIAL_K518), BLEOTA_KIND_DIAL_K518);
    CHECK_EQ(devimg_kind(DEVIMG_NODE_WS185), BLEOTA_KIND_NODE_WS185);
    CHECK_EQ(devimg_kind(DEVIMG_HOLE_C6147), 0u);
    CHECK_EQ(devimg_kind(DEVIMG_NODE_WS169), BLEOTA_KIND_NODE_WS169);
    CHECK_EQ(devimg_kind(DEVIMG_COUNT), 0u);
}

/* A C6 node runs either role from either C6 image (ncore_role.h) and
 * takes only its own image's kind: the kind its CONFIG names picks the
 * image over the row it is bound to.  A node built before the kind sends
 * 0, and the row's image stays. */
TEST_CASE(the_kind_a_node_names_picks_its_image_over_its_row)
{
    /* The power image in the balance role, the balance image in the
     * power role. */
    CHECK_EQ(devimg_node_image(DEVIMG_BAL, BLEOTA_KIND_NODE_POWER),
             DEVIMG_PNODE);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, BLEOTA_KIND_NODE_BAL),
             DEVIMG_BAL);
    /* Each image in its own default role. */
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, BLEOTA_KIND_NODE_POWER),
             DEVIMG_PNODE);
    CHECK_EQ(devimg_node_image(DEVIMG_BAL, BLEOTA_KIND_NODE_BAL), DEVIMG_BAL);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE_S3, BLEOTA_KIND_NODE_POWER_S3),
             DEVIMG_PNODE_S3);
    /* A node built before the kind: the row's image. */
    CHECK_EQ(devimg_node_image(DEVIMG_BAL, 0u), DEVIMG_BAL);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, 0u), DEVIMG_PNODE);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE_S3, 0u), DEVIMG_PNODE_S3);
    /* A kind no node image has: the row's image. */
    CHECK_EQ(devimg_node_image(DEVIMG_BAL, BLEOTA_KIND_DIAL), DEVIMG_BAL);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, BLEOTA_KIND_DIAL_K518),
             DEVIMG_PNODE);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, 15u), DEVIMG_PNODE);
    /* The 1.85 in either of its roles: its own image. */
    CHECK_EQ(devimg_node_image(DEVIMG_NODE_WS185, BLEOTA_KIND_NODE_WS185),
             DEVIMG_NODE_WS185);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, BLEOTA_KIND_NODE_WS185),
             DEVIMG_NODE_WS185);
    /* The 1.69 in either of its roles: its own image. */
    CHECK_EQ(devimg_node_image(DEVIMG_NODE_WS169, BLEOTA_KIND_NODE_WS169),
             DEVIMG_NODE_WS169);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, BLEOTA_KIND_NODE_WS169),
             DEVIMG_NODE_WS169);
    /* The discontinued C6-1.47's kind: no image, from either row. */
    CHECK_EQ(devimg_node_image(DEVIMG_BAL, BLEOTA_KIND_NODE_C6147),
             DEVIMG_COUNT);
    CHECK_EQ(devimg_node_image(DEVIMG_PNODE, BLEOTA_KIND_NODE_C6147),
             DEVIMG_COUNT);
    /* A board no image is for stays without one. */
    CHECK_EQ(devimg_node_image(DEVIMG_COUNT, BLEOTA_KIND_NODE_POWER),
             DEVIMG_COUNT);
}

/* ---------------------------------------------- the check before sending */

TEST_CASE(each_board_takes_its_own_image_before_sending)
{
    uint32_t len = display("0.23.18");
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_OK);
    /* The display image for a C6 node: the board takes another image. */
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_E_ID);
    len = c6_power("0.23.18");
    CHECK_EQ(devimg_fits(DEVIMG_PNODE, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_OK);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ID);
    /* The C6-Zero takes the balance image too: a balance image switched
     * to the power role is bound to the power node's row. */
    len = make(FW_CHIP_ESP32C6, DEVUPD_PROJECT_NODE, "0.23.18",
               BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(devimg_fits(DEVIMG_BAL, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_OK);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_E_ROLE);
}

/* The Dial's row: the M5Stack Dial's image for an M5 (and for no INFO
 * yet, as before the K518 existed), the K518's image for a K518, never
 * the other's. */
TEST_CASE(the_dial_row_picks_the_image_of_its_boards_info)
{
    CHECK_EQ(devimg_dial_image(0u), DEVIMG_DIAL);
    CHECK_EQ(devimg_dial_image(DK_HW_DIAL11), DEVIMG_DIAL);
    CHECK_EQ(devimg_dial_image(DK_HW_K518), DEVIMG_DIAL_K518);
    CHECK_EQ(devimg_dial_image(DK_HW_MAX + 1u), DEVIMG_COUNT);
    CHECK_EQ(devimg_dial_image(0xFFu), DEVIMG_COUNT);
}

TEST_CASE(each_dial_takes_its_own_image_before_sending)
{
    uint32_t len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_DIAL, "0.23.18",
                        BLEOTA_KIND_DIAL);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL, DK_HW_DIAL11, g_img, len), DEVIMG_OK);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL, 0u, g_img, len), DEVIMG_OK);
    /* The M5's image for a K518: the board takes the other image. */
    CHECK_EQ(devimg_fits(DEVIMG_DIAL, DK_HW_K518, g_img, len), DEVIMG_E_ID);
    /* The M5's bytes in the K518's place: the head names another kind. */
    CHECK_EQ(devimg_fits(DEVIMG_DIAL_K518, DK_HW_K518, g_img, len),
             DEVIMG_E_ROLE);
    len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_DIAL, "0.23.18",
               BLEOTA_KIND_DIAL_K518);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL_K518, DK_HW_K518, g_img, len),
             DEVIMG_OK);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL_K518, DK_HW_DIAL11, g_img, len),
             DEVIMG_E_ID);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL_K518, 0u, g_img, len), DEVIMG_E_ID);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL, DK_HW_DIAL11, g_img, len),
             DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL, 0xFFu, g_img, len), DEVIMG_E_ID);
}

TEST_CASE(a_head_of_another_chip_or_kind_is_refused_before_sending)
{
    /* The C6 image in the display node's place: wrong chip and kind. */
    uint32_t len = c6_power("0.23.18");
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ROLE);
    /* The ESP32-S3 with the C6 node's kind: wrong kind only. */
    len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_NODE, "0.23.18",
               BLEOTA_KIND_NODE_POWER);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ROLE);
    /* The C6 with the display node's kind: wrong chip only. */
    len = make(FW_CHIP_ESP32C6, DEVUPD_PROJECT_NODE, "0.23.18",
               BLEOTA_KIND_NODE_POWER_S3);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_E_ROLE);
    /* The Dial's and the balance node's images. */
    len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_DIAL, "0.23.18",
               BLEOTA_KIND_DIAL);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ROLE);
    len = make(FW_CHIP_ESP32C6, DEVUPD_PROJECT_NODE, "0.23.18",
               BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_E_ROLE);
}

TEST_CASE(no_board_no_image_or_a_short_head_is_refused_before_sending)
{
    const uint32_t len = display("0.23.18");
    /* No INFO on the link that reported the version. */
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, 0u, g_img, len), DEVIMG_E_ID);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE, 0u, g_img, len), DEVIMG_E_ID);
    /* A board no image is for, an image number out of range, the other
     * rows' images. */
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, 0xFFu, g_img, len), DEVIMG_E_ID);
    CHECK_EQ(devimg_fits(DEVIMG_COUNT, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ID);
    CHECK_EQ(devimg_fits(DEVIMG_DIAL, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ID);
    /* The balance image is a C6 image too: the board takes it, the
     * display head is refused. */
    CHECK_EQ(devimg_fits(DEVIMG_BAL, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_BAL, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ID);
    /* No bytes, and a head one byte short of the role. */
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, NULL, len),
             DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img, 0u),
             DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img,
                         BLEOTA_HEAD_LEN - 1u), DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_ES3C28P, g_img,
                         BLEOTA_HEAD_LEN), DEVIMG_OK);
}

/* ------------------------------------------------- the download's checks */

TEST_CASE(a_display_image_passes_its_checks_and_the_c6_ones_do_not)
{
    uint32_t len = display("0.23.18");
    uint8_t want[BASE_SHA256_BYTES], sha[BASE_SHA256_BYTES];
    base_sha256(g_img, len, want);
    fw_image_info_t info;
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, want, &info,
                           sha, NULL), DEVIMG_OK);
    CHECK_EQ(memcmp(sha, want, sizeof(sha)), 0);
    CHECK_EQ(info.version.patch, 18u);
    /* The display image offered as the C6 node's: another chip. */
    fw_err_t why = FW_OK;
    CHECK_EQ(devimg_verify(DEVIMG_PNODE, g_img, len, k_rel, NULL, NULL, NULL,
                           &why), DEVIMG_E_CHECK);
    CHECK(why != FW_OK);
    /* The C6 node's image offered as the display node's: another chip. */
    len = c6_power("0.23.18");
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_CHECK);
    /* The ESP32-S3 with the C6 node's kind: the role in the head. */
    len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_NODE, "0.23.18",
               BLEOTA_KIND_NODE_POWER);
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_ROLE);
    /* The Dial's image: same chip, another project. */
    len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_DIAL, "0.23.18",
               BLEOTA_KIND_DIAL);
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_CHECK);
}

/* The release's own version only, as for the C6 node: an older or a newer
 * file is refused; the device decides on a reinstall of the version it
 * runs. */
TEST_CASE(a_display_image_of_another_version_is_refused_as_the_c6_nodes)
{
    static const char *const k_other[] = { "0.23.17", "0.23.19", "0.22.18",
                                           "1.23.18" };
    for (unsigned i = 0; i < sizeof(k_other) / sizeof(k_other[0]); ++i) {
        uint32_t len = display(k_other[i]);
        CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, NULL,
                               NULL, NULL, NULL), DEVIMG_E_VERSION);
        len = c6_power(k_other[i]);
        CHECK_EQ(devimg_verify(DEVIMG_PNODE, g_img, len, k_rel, NULL, NULL,
                               NULL, NULL), DEVIMG_E_VERSION);
    }
}

TEST_CASE(the_display_image_is_held_to_the_node_slot_at_one_byte_over)
{
    const uint32_t len = display("0.23.18");
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, DEVUPD_SLOT_NODE + 1u,
                           k_rel, NULL, NULL, NULL, NULL), DEVIMG_E_SIZE);
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, 0u, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_SIZE);
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_OK);
}

/* ------------------------------------------------------- the signature */

TEST_CASE(the_display_files_card_sig_takes_the_path_of_every_image)
{
    fw_sig_t v = FW_SIG_OK;
    CHECK(!devimg_card_sig(false, NULL, 0u, &v));
    CHECK_EQ(v, FW_SIG_NONE);
    uint8_t sig[FW_SIG_MAX];
    memset(sig, 0x30, sizeof(sig));
    CHECK(!devimg_card_sig(true, sig, FW_SIG_MIN - 1u, &v));
    CHECK_EQ(v, FW_SIG_FORM);
    CHECK(devimg_card_sig(true, sig, FW_SIG_MIN, &v));
    CHECK(devimg_card_sig(true, sig, FW_SIG_MAX, &v));
    CHECK(!devimg_card_sig(true, sig, FW_SIG_MAX + 1u, &v));
    /* Warn while not enforced, refuse while enforced. */
    CHECK_EQ(devimg_sig_policy(FW_SIG_NONE, false), DEVIMG_OK);
    CHECK_EQ(devimg_sig_policy(FW_SIG_NONE, true), DEVIMG_E_SIG);
    CHECK_EQ(devimg_sig_policy(FW_SIG_OK, true), DEVIMG_OK);
    /* The display file's signature name fits beside its longest name. */
    char n[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_PNODE_S3,
                      (fw_version_t){ 65535u, 65535u, 65535u, 0u }, n,
                      sizeof(n)));
    char s[DEVIMG_NAME_MAX + 4u];
    CHECK_EQ((size_t)snprintf(s, sizeof(s), "%s.sig", n), strlen(n) + 4u);
    CHECK(strlen(s) < sizeof(s));
}

/* ------------------------------------------------- the two Dial boards */

TEST_CASE(the_k518_image_has_its_release_asset_name_card_path_and_slot)
{
    char n[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_DIAL_K518, k_rel, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-dial-k518-0.23.18.bin");
    char p[DEVIMG_PATH_MAX];
    CHECK(devimg_card_path(DEVIMG_DIAL_K518, k_rel, p, sizeof(p)));
    CHECK_STR_EQ(p, "BENCH/UPDATES/rcbench-dial-k518-0.23.18.bin");
    CHECK_EQ(devimg_slot(DEVIMG_DIAL_K518), DEVUPD_SLOT_DIAL);
    /* The widest version's name stays inside DEVIMG_NAME_MAX. */
    const fw_version_t wide = { 65535u, 65535u, 65535u, 0u };
    CHECK(devimg_name(DEVIMG_DIAL_K518, wide, n, sizeof(n)));
    CHECK_EQ(strlen(n), 39u);
    /* The M5Stack Dial keeps its own name. */
    CHECK(devimg_name(DEVIMG_DIAL, k_rel, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-dial-0.23.18.bin");
}

TEST_CASE(each_dial_boards_image_passes_as_its_own_and_not_as_the_other)
{
    uint32_t len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_DIAL, "0.23.18",
                        BLEOTA_KIND_DIAL_K518);
    CHECK_EQ(devimg_verify(DEVIMG_DIAL_K518, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_OK);
    CHECK_EQ(devimg_verify(DEVIMG_DIAL, g_img, len, k_rel, NULL, NULL, NULL,
                           NULL), DEVIMG_E_ROLE);
    len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_DIAL, "0.23.18",
               BLEOTA_KIND_DIAL);
    CHECK_EQ(devimg_verify(DEVIMG_DIAL, g_img, len, k_rel, NULL, NULL, NULL,
                           NULL), DEVIMG_OK);
    CHECK_EQ(devimg_verify(DEVIMG_DIAL_K518, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_ROLE);
}

/* ------------------------------------------------------ the 1.85 node */

TEST_CASE(the_ws185_image_has_its_release_asset_name_card_path_and_slot)
{
    char n[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_NODE_WS185, k_rel, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-node-ws185-0.23.18.bin");
    char p[DEVIMG_PATH_MAX];
    CHECK(devimg_card_path(DEVIMG_NODE_WS185, k_rel, p, sizeof(p)));
    CHECK_STR_EQ(p, "BENCH/UPDATES/rcbench-node-ws185-0.23.18.bin");
    CHECK_EQ(devimg_slot(DEVIMG_NODE_WS185), DEVUPD_SLOT_NODE);
    /* The widest version's name stays inside DEVIMG_NAME_MAX. */
    const fw_version_t wide = { 65535u, 65535u, 65535u, 0u };
    CHECK(devimg_name(DEVIMG_NODE_WS185, wide, n, sizeof(n)));
    CHECK_EQ(strlen(n), 40u);
}

TEST_CASE(the_ws185_image_goes_to_its_board_only_and_takes_no_other_kind)
{
    uint32_t len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_NODE, "0.23.18",
                        BLEOTA_KIND_NODE_WS185);
    CHECK_EQ(devimg_fits(DEVIMG_NODE_WS185, RCNODE_BOARD_WS185, g_img, len),
             DEVIMG_OK);
    CHECK_EQ(devimg_verify(DEVIMG_NODE_WS185, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_OK);
    /* Not for the ES3C28P's display node, whose devota takes kind 4. */
    CHECK_EQ(devimg_fits(DEVIMG_NODE_WS185, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ID);
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_ROLE);
    /* The display node's image is not the 1.85's. */
    len = display("0.23.18");
    CHECK_EQ(devimg_fits(DEVIMG_NODE_WS185, RCNODE_BOARD_WS185, g_img, len),
             DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_WS185, g_img, len),
             DEVIMG_E_ID);
}

/* ------------------------------------------------------ the 1.69 node */

TEST_CASE(the_ws169_image_has_its_release_asset_name_card_path_and_slot)
{
    char n[DEVIMG_NAME_MAX];
    CHECK(devimg_name(DEVIMG_NODE_WS169, k_rel, n, sizeof(n)));
    CHECK_STR_EQ(n, "rcbench-node-ws169-0.23.18.bin");
    char p[DEVIMG_PATH_MAX];
    CHECK(devimg_card_path(DEVIMG_NODE_WS169, k_rel, p, sizeof(p)));
    CHECK_STR_EQ(p, "BENCH/UPDATES/rcbench-node-ws169-0.23.18.bin");
    CHECK_EQ(devimg_slot(DEVIMG_NODE_WS169), DEVUPD_SLOT_NODE);
    /* The widest version's name stays inside DEVIMG_NAME_MAX. */
    const fw_version_t wide = { 65535u, 65535u, 65535u, 0u };
    CHECK(devimg_name(DEVIMG_NODE_WS169, wide, n, sizeof(n)));
    CHECK_EQ(strlen(n), 40u);
}

TEST_CASE(the_ws169_image_goes_to_its_board_only_and_takes_no_other_kind)
{
    uint32_t len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_NODE, "0.23.18",
                        BLEOTA_KIND_NODE_WS169);
    CHECK_EQ(devimg_fits(DEVIMG_NODE_WS169, RCNODE_BOARD_WS169, g_img, len),
             DEVIMG_OK);
    CHECK_EQ(devimg_verify(DEVIMG_NODE_WS169, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_OK);
    /* Not for the ES3C28P's display node, whose devota takes kind 4. */
    CHECK_EQ(devimg_fits(DEVIMG_NODE_WS169, RCNODE_BOARD_ES3C28P, g_img, len),
             DEVIMG_E_ID);
    CHECK_EQ(devimg_verify(DEVIMG_PNODE_S3, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_ROLE);
    /* The 1.85's image, the same chip and project, does not cross. */
    CHECK_EQ(devimg_verify(DEVIMG_NODE_WS185, g_img, len, k_rel, NULL, NULL,
                           NULL, NULL), DEVIMG_E_ROLE);
    len = make(DEVUPD_CHIP_ESP32S3, DEVUPD_PROJECT_NODE, "0.23.18",
               BLEOTA_KIND_NODE_WS185);
    CHECK_EQ(devimg_fits(DEVIMG_NODE_WS169, RCNODE_BOARD_WS169, g_img, len),
             DEVIMG_E_ROLE);
    /* The display node's image is not the 1.69's. */
    len = display("0.23.18");
    CHECK_EQ(devimg_fits(DEVIMG_NODE_WS169, RCNODE_BOARD_WS169, g_img, len),
             DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE_S3, RCNODE_BOARD_WS169, g_img, len),
             DEVIMG_E_ID);
}

/* ------------------------------------------ the discontinued C6-1.47 */

/* A node on the discontinued Waveshare ESP32-C6-Touch-LCD-1.47 (board 4,
 * kind 7) is offered no image, and every image is refused for it before the
 * first byte: its own kind from an older release as well as the C6-Zero's,
 * the same chip with another kind. */
TEST_CASE(the_discontinued_c6147_takes_no_image)
{
    char n[DEVIMG_NAME_MAX];
    CHECK(!devimg_name(DEVIMG_COUNT, k_rel, n, sizeof(n)));
    /* Its number stays, without a name, a path, a slot or a kind. */
    CHECK_EQ(DEVIMG_HOLE_C6147, BLEOTA_KIND_NODE_C6147);
    CHECK(!devimg_name(DEVIMG_HOLE_C6147, k_rel, n, sizeof(n)));
    char p[DEVIMG_PATH_MAX];
    CHECK(!devimg_card_path(DEVIMG_HOLE_C6147, k_rel, p, sizeof(p)));
    CHECK_EQ(devimg_slot(DEVIMG_HOLE_C6147), 0u);
    const uint8_t k_kinds[] = { BLEOTA_KIND_NODE_POWER, BLEOTA_KIND_NODE_BAL,
                                BLEOTA_KIND_NODE_C6147 };
    for (size_t k = 0u; k < sizeof(k_kinds); ++k) {
        const uint32_t len = make(FW_CHIP_ESP32C6, DEVUPD_PROJECT_NODE,
                                  "0.23.18", k_kinds[k]);
        for (unsigned id = 0u; id <= (unsigned)DEVIMG_COUNT; ++id) {
            CHECK_EQ(devimg_fits((devimg_id_t)id, RCNODE_BOARD_C6147, g_img,
                                 len), DEVIMG_E_ID);
        }
    }
    CHECK_EQ(devimg_verify(DEVIMG_HOLE_C6147, g_img, DEVUPD_SLOT_NODE, k_rel,
                           NULL, NULL, NULL, NULL), DEVIMG_E_ID);
    /* Its image from an older release is no other board's either. */
    const uint32_t len = make(FW_CHIP_ESP32C6, DEVUPD_PROJECT_NODE, "0.23.18",
                              BLEOTA_KIND_NODE_C6147);
    CHECK_EQ(devimg_verify(DEVIMG_PNODE, g_img, len, k_rel, NULL, NULL, NULL,
                           NULL), DEVIMG_E_ROLE);
    CHECK_EQ(devimg_fits(DEVIMG_PNODE, RCNODE_BOARD_C6_ZERO, g_img, len),
             DEVIMG_E_ROLE);
}

/* ------------------------------------------------ the roles of an image */

TEST_CASE(each_node_image_runs_the_roles_of_its_board_and_kind)
{
    const uint8_t pwr = DEVIMG_ROLE_BIT(RCNODE_ROLE_POWER);
    const uint8_t bal = DEVIMG_ROLE_BIT(RCNODE_ROLE_BALANCE);
    const uint8_t ang = DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER),
             pwr | bal);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_BAL),
             pwr | bal);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_ES3C28P,
                               BLEOTA_KIND_NODE_POWER_S3), pwr);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_WS185, BLEOTA_KIND_NODE_WS185),
             pwr | ang);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_C6147, BLEOTA_KIND_NODE_C6147),
             pwr | ang);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_WS169, BLEOTA_KIND_NODE_WS169),
             pwr | ang);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_WS169, BLEOTA_KIND_NODE_WS185),
             0u);
    /* Kind 0 (the servo image, a node built before the kind), a Dial's
     * kind, a kind of another board, a board out of range: none. */
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_ES3C28P, 0u), 0u);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_C6_ZERO, 0u), 0u);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_DIAL), 0u);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_ES3C28P, BLEOTA_KIND_NODE_POWER),
             0u);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_C6147),
             0u);
    CHECK_EQ(devimg_node_roles(RCNODE_BOARD_WS185, BLEOTA_KIND_NODE_POWER_S3),
             0u);
    CHECK_EQ(devimg_node_roles(0u, BLEOTA_KIND_NODE_POWER), 0u);
    CHECK_EQ(devimg_node_roles(0xFFu, BLEOTA_KIND_NODE_WS185), 0u);
    CHECK_EQ(DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE),
             NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE));
}

/* The panel's list and the node's own table name the same roles for every
 * board and kind, so NODE ROLE offers only what the node takes.  The
 * discontinued C6-1.47 is in the panel's list alone: no image is built for
 * it, and its nodes in use keep their role choice. */
TEST_CASE(the_panels_roles_are_the_node_tables_for_every_board_and_kind)
{
    unsigned rows = 0u;
    for (unsigned board = 0u; board <= 8u; ++board) {
        for (unsigned kind = 0u; kind <= 15u; ++kind) {
            const ncore_role_image_t *img =
                node_image((uint8_t)board, (uint8_t)kind);
            uint8_t want = (img != NULL && kind != 0u) ? img->offered : 0u;
            if (board == RCNODE_BOARD_C6147
                && kind == BLEOTA_KIND_NODE_C6147) {
                CHECK(img == NULL);
                want = DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE)
                       | DEVIMG_ROLE_BIT(RCNODE_ROLE_POWER);
            }
            CHECK_EQ(devimg_node_roles((uint8_t)board, (uint8_t)kind), want);
            rows += (img != NULL) ? 1u : 0u;
        }
    }
    CHECK_EQ(rows, 6u);                 /* every image of node_roles.c */
}

TEST_CASE(a_k518_below_0_24_1_needs_usb_first)
{
    const fw_version_t v240 = { 0u, 24u, 0u, 0u };
    const fw_version_t v241 = { 0u, 24u, 1u, 0u };
    CHECK(devimg_usb_first(DEVIMG_DIAL_K518, v240));
    CHECK(devimg_usb_first(DEVIMG_DIAL_K518, (fw_version_t){ 0u, 23u, 18u,
                                                             0u }));
    CHECK(!devimg_usb_first(DEVIMG_DIAL_K518, v241));
    CHECK(!devimg_usb_first(DEVIMG_DIAL_K518, (fw_version_t){ 0u, 25u, 0u,
                                                              0u }));
    /* The M5Stack Dial has its button on every release. */
    CHECK(!devimg_usb_first(DEVIMG_DIAL, v240));
}

int main(void)
{
    g_img = malloc(DEVUPD_SLOT_DIAL);
    REQUIRE_ALLOC(g_img);
    RUN(the_display_image_has_its_release_asset_name_and_card_path);
    RUN(the_longest_display_name_fits_DEVIMG_NAME_MAX_and_a_byte_less_fails);
    RUN(a_widest_releases_sums_hold_every_asset_and_find_the_display_image);
    RUN(a_release_without_the_display_image_has_no_sums_line_for_it);
    RUN(the_power_node_row_picks_the_image_of_its_boards_info);
    RUN(each_image_names_the_kind_its_device_takes);
    RUN(the_kind_a_node_names_picks_its_image_over_its_row);
    RUN(each_board_takes_its_own_image_before_sending);
    RUN(the_dial_row_picks_the_image_of_its_boards_info);
    RUN(each_dial_takes_its_own_image_before_sending);
    RUN(a_head_of_another_chip_or_kind_is_refused_before_sending);
    RUN(no_board_no_image_or_a_short_head_is_refused_before_sending);
    RUN(a_display_image_passes_its_checks_and_the_c6_ones_do_not);
    RUN(a_display_image_of_another_version_is_refused_as_the_c6_nodes);
    RUN(the_display_image_is_held_to_the_node_slot_at_one_byte_over);
    RUN(the_display_files_card_sig_takes_the_path_of_every_image);
    RUN(the_k518_image_has_its_release_asset_name_card_path_and_slot);
    RUN(each_dial_boards_image_passes_as_its_own_and_not_as_the_other);
    RUN(the_ws185_image_has_its_release_asset_name_card_path_and_slot);
    RUN(the_ws185_image_goes_to_its_board_only_and_takes_no_other_kind);
    RUN(the_ws169_image_has_its_release_asset_name_card_path_and_slot);
    RUN(the_ws169_image_goes_to_its_board_only_and_takes_no_other_kind);
    RUN(the_discontinued_c6147_takes_no_image);
    RUN(each_node_image_runs_the_roles_of_its_board_and_kind);
    RUN(the_panels_roles_are_the_node_tables_for_every_board_and_kind);
    RUN(a_k518_below_0_24_1_needs_usb_first);
    free(g_img);
    return test_summary("devimg_board");
}
