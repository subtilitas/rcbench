/**
 * @file
 * @brief The panel's settings in NVS (settings_nvs.c) with the power cut
 *        after every write of a save that moves the port numbers.
 *
 * NVS writes one key whole or not at all, so the stub keeps a key a call and
 * a cut lets no later call through.
 *
 * Cases:
 * - a_cut_while_the_version_moves_leaves_every_number_on_its_gpio
 * - a_cut_while_the_old_order_moves_leaves_every_number_on_its_gpio
 * - the_start_after_a_cut_asks_for_the_save_that_ends_it
 * - a_save_without_a_move_writes_no_blob
 * - a_blob_that_does_not_go_writes_nothing
 * - a_save_writes_the_receiver_map_in_its_order
 * - a_refused_key_ends_the_receiver_maps_save
 *
 * SPDX-License-Identifier: MIT
 */
#include "outputs_screen_rig.h"

#include "link_version.h"
#include "nvs_flash.h"
#include "prog_choice.h"
#include "settings.h"
#include "settings_sensors.h"
#include "ui_board.h"
#include "../../shared/ui/supply/prog_choice_test.h"

/* ------------------------------------------------------------------ NVS */

#define KEYS 512u

/** @brief A key and what it holds. */
typedef struct {
    char    key[16];
    uint8_t data[SETTINGS_TEXT_MAX + 72u];
    size_t  len;
} entry_t;

static entry_t  g_nvs[KEYS];
static unsigned g_writes;   /* the writes that landed */
static unsigned g_cut;      /* the power goes after this many; 0 never */
static unsigned g_blobs;
static bool     g_no_blob;  /* the flash has no room for a blob */
static const char *g_refused;   /* the key it takes no value for; NULL none */

static entry_t *find(const char *key)
{
    for (unsigned i = 0; i < KEYS; ++i) {
        if (g_nvs[i].len != 0u && strcmp(g_nvs[i].key, key) == 0) {
            return &g_nvs[i];
        }
    }
    return NULL;
}

static bool power(void)
{
    if (g_cut != 0u && g_writes >= g_cut) {
        return false;
    }
    ++g_writes;
    return true;
}

static esp_err_t put(const char *key, const void *data, size_t len)
{
    CHECK(strlen(key) <= 15u);
    CHECK(len <= sizeof(g_nvs[0].data));
    if (g_refused != NULL && strcmp(key, g_refused) == 0) {
        return ESP_FAIL;
    }
    if (!power()) {
        return ESP_FAIL;
    }
    entry_t *e = find(key);
    for (unsigned i = 0; e == NULL && i < KEYS; ++i) {
        e = (g_nvs[i].len == 0u) ? &g_nvs[i] : NULL;
    }
    CHECK(e != NULL);
    if (e == NULL) {
        return ESP_FAIL;
    }
    (void)snprintf(e->key, sizeof(e->key), "%s", key);
    memcpy(e->data, data, len);
    e->len = len;
    return ESP_OK;
}

static esp_err_t get(const char *key, void *out, size_t *len)
{
    const entry_t *e = find(key);
    if (e == NULL) {
        return ESP_ERR_NVS_NOT_FOUND;
    }
    if (*len < e->len) {
        return ESP_FAIL;
    }
    memcpy(out, e->data, e->len);
    *len = e->len;
    return ESP_OK;
}

const char *esp_err_to_name(esp_err_t err) { return err == 0 ? "OK" : "ERR"; }
esp_err_t nvs_open(const char *space, nvs_open_mode_t mode, nvs_handle_t *h)
{
    (void)space;
    (void)mode;
    *h = 1u;
    return ESP_OK;
}
void nvs_close(nvs_handle_t h) { (void)h; }
esp_err_t nvs_commit(nvs_handle_t h)
{
    (void)h;
    return ESP_OK;
}
esp_err_t nvs_erase_key(nvs_handle_t h, const char *key)
{
    (void)h;
    entry_t *e = find(key);
    if (e == NULL) {
        return ESP_ERR_NVS_NOT_FOUND;
    }
    if (!power()) {
        return ESP_FAIL;
    }
    e->len = 0u;
    return ESP_OK;
}
esp_err_t nvs_get_i32(nvs_handle_t h, const char *key, int32_t *out)
{
    size_t len = sizeof(*out);
    (void)h;
    return get(key, out, &len);
}
esp_err_t nvs_set_i32(nvs_handle_t h, const char *key, int32_t value)
{
    (void)h;
    return put(key, &value, sizeof(value));
}
esp_err_t nvs_get_str(nvs_handle_t h, const char *key, char *out, size_t *len)
{
    (void)h;
    return get(key, out, len);
}
esp_err_t nvs_set_str(nvs_handle_t h, const char *key, const char *value)
{
    (void)h;
    return put(key, value, strlen(value) + 1u);
}
esp_err_t nvs_get_blob(nvs_handle_t h, const char *key, void *out,
                       size_t *len)
{
    (void)h;
    return get(key, out, len);
}
esp_err_t nvs_set_blob(nvs_handle_t h, const char *key, const void *value,
                       size_t len)
{
    (void)h;
    if (g_no_blob) {
        return ESP_FAIL;
    }
    ++g_blobs;
    return put(key, value, len);
}
esp_err_t nvs_flash_init(void) { return ESP_OK; }
esp_err_t nvs_flash_erase(void) { return ESP_OK; }

const settings_store_t *settings_nvs_store(void);

/* ---------------------------------------------------------------- the panel */

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)

/* The panel starts on what NVS holds, linked to a carrier of @p rev. */
static void start(uint8_t rev)
{
    settings_set_store(settings_nvs_store());
    settings_init();
    outbind_rbmod_rev_set((uint8_t)settings_get_int(SET_RBMOD_REV));
    ui_board_set(RBMOD);
    prog_choice_reset();
    prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
    (void)ui_board_rev_step(rev, NULL);
}

/* SERVO TESTER, the watch and the receiver's port, 1 to 4 each. */
static void numbers(int target, int watch, int rx)
{
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), target);
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1 + watch - 1);
    CHECK_EQ(settings_get_int(SET_RX_PORT), rx - 1);
}

/* NVS as a saved V2 panel left it, its numbers in order @p ports. */
static void kept(int ports)
{
    memset(g_nvs, 0, sizeof(g_nvs));
    g_cut = 0u;
    g_no_blob = false;
    settings_set_store(settings_nvs_store());
    settings_init();
    settings_set(SET_RBMOD_PORTS, (float)ports);
    settings_set(SET_RBMOD_REV, 2.0f);
    settings_set(SET_SERVO_TARGET, 1.0f);
    settings_set(SET_INA_W(3), (float)(SENS_W_PORT_1 + 3));
    settings_set(SET_RX_PORT, 0.0f);
    CHECK(settings_save());
    CHECK(find("ports_move") == NULL);
    g_writes = 0u;
}

static void panel_done(void)
{
    g_cut = 0u;
    settings_set_store(NULL);
    settings_init();
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog_choice_reset();
}

/* The save of the move cut after every write in turn, and a second one cut
 * on the way as well: the numbers are right at each start. */
static void cut_everywhere(int ports, int target, int watch, int rx)
{
    kept(ports);
    start(OUTBIND_RBMOD_V1);
    numbers(target, watch, rx);
    g_writes = 0u;
    CHECK(settings_save());
    const unsigned all = g_writes;
    CHECK(all > (unsigned)SETTING_COUNT / 2u);
    CHECK(find("ports_move") == NULL);
    for (unsigned cut = 1u; cut < all; ++cut) {
        kept(ports);
        start(OUTBIND_RBMOD_V1);
        g_cut = cut;
        (void)settings_save();
        g_cut = 0u;
        start(OUTBIND_RBMOD_V1);
        numbers(target, watch, rx);
        /* The person chooses another port, and that save is cut too. */
        settings_set(SET_SERVO_TARGET, 3.0f);
        g_writes = 0u;
        g_cut = 1u + cut % 7u;
        (void)settings_save();
        g_cut = 0u;
        start(OUTBIND_RBMOD_V1);
        const int t = settings_get_int(SET_SERVO_TARGET);
        CHECK(t == target || t == 3);
        numbers(t, watch, rx);
        CHECK(settings_save());
        CHECK(find("ports_move") == NULL);
        start(OUTBIND_RBMOD_V1);
        numbers(t, watch, rx);
    }
    panel_done();
}

TEST_CASE(a_cut_while_the_version_moves_leaves_every_number_on_its_gpio)
{
    cut_everywhere(2, 2, 1, 2);
}

TEST_CASE(a_cut_while_the_old_order_moves_leaves_every_number_on_its_gpio)
{
    /* PORT 1 of the order before 4.48 is GPIO 13, V1's PORT 3; PORT 4 is
     * GPIO 0, V1's PORT 2.  The receiver's port is younger. */
    cut_everywhere(0, 3, 2, 1);
}

/* An image before 4.61 writes the single keys and knows no blob. */
TEST_CASE(the_start_after_a_cut_asks_for_the_save_that_ends_it)
{
    kept(2);
    start(OUTBIND_RBMOD_V1);
    g_cut = 40u;
    CHECK(!settings_save());
    g_cut = 0u;
    CHECK(find("ports_move") != NULL);
    start(OUTBIND_RBMOD_V1);
    CHECK(settings_save_asked());
    CHECK(settings_save());
    CHECK(find("ports_move") == NULL);
    const int32_t four = 4000;
    CHECK_EQ(nvs_set_i32(1u, settings_def(SET_SERVO_TARGET)->key, four),
             ESP_OK);
    start(OUTBIND_RBMOD_V1);
    numbers(4, 1, 2);
    /* A whole store asks for none. */
    CHECK(!settings_save_asked());
    panel_done();
}

TEST_CASE(a_save_without_a_move_writes_no_blob)
{
    kept(2);
    g_blobs = 0u;
    settings_set(SET_SERVO_TARGET, 4.0f);
    CHECK(settings_save());
    CHECK_EQ(g_blobs, 0u);
    start(OUTBIND_RBMOD_V2);
    numbers(4, 4, 1);
    panel_done();
}

TEST_CASE(a_blob_that_does_not_go_writes_nothing)
{
    kept(2);
    start(OUTBIND_RBMOD_V1);
    g_no_blob = true;
    CHECK(!settings_save());
    CHECK_EQ(g_writes, 0u);
    g_no_blob = false;
    start(OUTBIND_RBMOD_V1);
    numbers(2, 1, 2);
    panel_done();
}

/** @brief What NVS holds under setting @p id, whole. */
static int nvs_int(setting_id_t id)
{
    int32_t raw = -1;
    (void)nvs_get_i32(1u, settings_def(id)->key, &raw);
    return (int)(raw / 1000);
}

/* The receiver map leans on it (rx_pass_map.c, by_outputs()): a save writes
 * the first sum, the outputs, the channels and the last sum in this order, and
 * each value comes back as it was. */
TEST_CASE(a_save_writes_the_receiver_map_in_its_order)
{
    kept(1);
    for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
        settings_set((setting_id_t)i, settings_def((setting_id_t)i)->max);
    }
    g_writes = 0u;
    CHECK(settings_save());
    const unsigned all = g_writes;
    for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
        CHECK_EQ(nvs_int((setting_id_t)i),
                 (int)settings_def((setting_id_t)i)->max);
    }
    for (unsigned cut = 1u; cut <= all; ++cut) {
        kept(1);
        for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
            settings_set((setting_id_t)i, 7.0f);
        }
        g_writes = 0u;
        g_cut = cut;
        (void)settings_save();
        for (int i = (int)SET_RXP_SUM; i < (int)SET_RXP_SUM_END; ++i) {
            /* None is there before the one ahead of it. */
            CHECK(nvs_int((setting_id_t)(i + 1)) != 7
                  || nvs_int((setting_id_t)i) == 7);
        }
    }
    panel_done();
}

/* One key refused, of the map or ahead of it: no key of the map goes after it,
 * so the last sum vouches for no map that is not whole. */
TEST_CASE(a_refused_key_ends_the_receiver_maps_save)
{
    for (int key = (int)SET_RXP_SUM - 1; key <= (int)SET_RXP_SUM_END; ++key) {
        kept(1);
        for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
            settings_set((setting_id_t)i, 7.0f);
        }
        g_refused = settings_def((setting_id_t)key)->key;
        CHECK(!settings_save());
        g_refused = NULL;
        for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
            CHECK_EQ(nvs_int((setting_id_t)i), i < key ? 7 : 0);
        }
        CHECK(settings_save());                 /* and the next one is whole */
        CHECK_EQ(nvs_int(SET_RXP_SUM_END), 7);
    }
    panel_done();
}

int main(void)
{
    ui_text_set_language(UI_LANG_EN);
    RUN(a_cut_while_the_version_moves_leaves_every_number_on_its_gpio);
    RUN(a_cut_while_the_old_order_moves_leaves_every_number_on_its_gpio);
    RUN(the_start_after_a_cut_asks_for_the_save_that_ends_it);
    RUN(a_save_without_a_move_writes_no_blob);
    RUN(a_blob_that_does_not_go_writes_nothing);
    RUN(a_save_writes_the_receiver_map_in_its_order);
    RUN(a_refused_key_ends_the_receiver_maps_save);
    return test_summary("settings_nvs");
}
