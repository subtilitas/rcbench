/**
 * @file
 * @brief The node core's NVS (non-volatile storage) backend
 *        (firmware/nodecore/store/nc_nvs.c) on a stand-in of ESP-IDF's calls:
 *        a record never stored is told from one that cannot be read, each kind
 *        goes through its own call, and every write is committed and every
 *        handle closed.
 *
 * Cases:
 * - each_kind_comes_back_as_it_was_written
 * - a_missing_namespace_or_key_is_none_and_any_other_result_an_error
 * - a_blob_of_another_size_is_an_error
 * - a_write_counts_only_once_it_is_committed
 * - an_erase_of_a_record_not_stored_is_done
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "nc_nvs.h"
#include "nvs.h"

/** @brief One entry, and the results of the calls. */
static struct {
    uint8_t   val[16];
    size_t    len;                   /* 0: none stored                    */
    esp_err_t open_rc, get_rc, set_rc, commit_rc, erase_rc;
    int       open;                  /* handles open                      */
    unsigned  commits;
} g;

esp_err_t nvs_open(const char *ns, nvs_open_mode_t mode, nvs_handle_t *out)
{
    (void)ns; (void)mode;
    if (g.open_rc == ESP_OK) {
        ++g.open;
        *out = 1u;
    }
    return g.open_rc;
}
void nvs_close(nvs_handle_t h) { (void)h; --g.open; }
esp_err_t nvs_commit(nvs_handle_t h) { (void)h; ++g.commits; return g.commit_rc; }
esp_err_t nvs_erase_key(nvs_handle_t h, const char *key)
{
    (void)h; (void)key;
    if (g.erase_rc != ESP_OK) {
        return g.erase_rc;
    }
    const bool had = g.len != 0u;
    g.len = 0u;
    return had ? ESP_OK : ESP_ERR_NVS_NOT_FOUND;
}
/** @brief The entry read into @p n bytes.  @return ESP-IDF's result. */
static esp_err_t get(void *out, size_t n)
{
    if (g.get_rc != ESP_OK) {
        return g.get_rc;
    }
    if (g.len == 0u) {
        return ESP_ERR_NVS_NOT_FOUND;
    }
    if (g.len > n) {
        return ESP_ERR_NVS_INVALID_LENGTH;
    }
    memcpy(out, g.val, g.len);
    return ESP_OK;
}
/** @brief The entry written.  @return ESP-IDF's result. */
static esp_err_t set(const void *v, size_t n)
{
    if (g.set_rc == ESP_OK) {
        memcpy(g.val, v, n);
        g.len = n;
    }
    return g.set_rc;
}
esp_err_t nvs_get_u8(nvs_handle_t h, const char *key, uint8_t *out) { (void)h; (void)key; return get(out, 1u); }
esp_err_t nvs_get_u16(nvs_handle_t h, const char *key, uint16_t *out) { (void)h; (void)key; return get(out, 2u); }
esp_err_t nvs_get_blob(nvs_handle_t h, const char *key, void *out, size_t *len)
{
    (void)h; (void)key;
    const esp_err_t e = get(out, *len);
    *len = g.len;
    return e;
}
esp_err_t nvs_get_str(nvs_handle_t h, const char *key, char *out, size_t *len) { return nvs_get_blob(h, key, out, len); }
esp_err_t nvs_set_u8(nvs_handle_t h, const char *key, uint8_t v) { (void)h; (void)key; return set(&v, 1u); }
esp_err_t nvs_set_u16(nvs_handle_t h, const char *key, uint16_t v) { (void)h; (void)key; return set(&v, 2u); }
esp_err_t nvs_set_str(nvs_handle_t h, const char *key, const char *v) { (void)h; (void)key; return set(v, strlen(v) + 1u); }
esp_err_t nvs_set_blob(nvs_handle_t h, const char *key, const void *v, size_t n) { (void)h; (void)key; return set(v, n); }

static const ncore_rec_t k_u8 = { "n", "a", NCORE_REC_U8, 0u };
static const ncore_rec_t k_u16 = { "n", "b", NCORE_REC_U16, 0u };
static const ncore_rec_t k_str = { "n", "c", NCORE_REC_STR, 8u };
static const ncore_rec_t k_blob = { "n", "d", NCORE_REC_BLOB, 7u };

TEST_CASE(each_kind_comes_back_as_it_was_written)
{
    const uint8_t a = 7u;
    const uint16_t b = 9999u;
    const char c[9] = "RIG 2";
    const uint8_t blob[7] = { 1u, 2u, 3u, 4u, 5u, 6u, 7u };
    uint8_t a2 = 0u;
    uint16_t b2 = 0u;
    char c2[9] = "";
    uint8_t d2[7] = { 0u };
    memset(&g, 0, sizeof g);
    CHECK(ncore_save(&nc_nvs, &k_u8, &a, sizeof a));
    CHECK(ncore_load(&nc_nvs, &k_u8, &a2, sizeof a2));
    CHECK_EQ(a2, a);
    CHECK(ncore_save(&nc_nvs, &k_u16, &b, sizeof b));
    CHECK(ncore_load(&nc_nvs, &k_u16, &b2, sizeof b2));
    CHECK_EQ(b2, b);
    CHECK(ncore_save(&nc_nvs, &k_str, c, sizeof c));
    CHECK(ncore_load(&nc_nvs, &k_str, c2, sizeof c2));
    CHECK_STR_EQ(c2, c);
    CHECK(ncore_save(&nc_nvs, &k_blob, blob, sizeof blob));
    CHECK(ncore_load(&nc_nvs, &k_blob, d2, sizeof d2));
    CHECK(memcmp(d2, blob, sizeof d2) == 0);
    CHECK_EQ(g.commits, 4u);
    CHECK_EQ(g.open, 0);
}

TEST_CASE(a_missing_namespace_or_key_is_none_and_any_other_result_an_error)
{
    static const esp_err_t k_bad[] = { ESP_ERR_NVS_NOT_INITIALIZED, ESP_FAIL,
                                       ESP_ERR_NVS_INVALID_LENGTH };
    uint8_t v = 3u;
    memset(&g, 0, sizeof g);
    CHECK_EQ(ncore_lookup(&nc_nvs, &k_u8, &v, 1u), NCORE_READ_NONE);
    g.open_rc = ESP_ERR_NVS_NOT_FOUND;
    CHECK_EQ(ncore_lookup(&nc_nvs, &k_u8, &v, 1u), NCORE_READ_NONE);
    for (size_t i = 0u; i < sizeof k_bad / sizeof k_bad[0]; ++i) {
        memset(&g, 0, sizeof g);
        g.open_rc = k_bad[i];
        CHECK_EQ(ncore_lookup(&nc_nvs, &k_u8, &v, 1u), NCORE_READ_ERROR);
        g.open_rc = ESP_OK;
        g.get_rc = k_bad[i];
        CHECK_EQ(ncore_lookup(&nc_nvs, &k_u8, &v, 1u), NCORE_READ_ERROR);
        CHECK_EQ(g.open, 0);
    }
    CHECK_EQ(v, 3u);
}

TEST_CASE(a_blob_of_another_size_is_an_error)
{
    uint8_t d[7] = { 0u };
    memset(&g, 0, sizeof g);
    g.len = 6u;
    CHECK_EQ(ncore_lookup(&nc_nvs, &k_blob, d, sizeof d), NCORE_READ_ERROR);
    g.len = 8u;
    CHECK_EQ(ncore_lookup(&nc_nvs, &k_blob, d, sizeof d), NCORE_READ_ERROR);
}

TEST_CASE(a_write_counts_only_once_it_is_committed)
{
    const uint8_t v = 1u;
    memset(&g, 0, sizeof g);
    g.commit_rc = ESP_FAIL;
    CHECK(!ncore_save(&nc_nvs, &k_u8, &v, 1u));
    g.commit_rc = ESP_OK;
    g.set_rc = ESP_FAIL;
    CHECK(!ncore_save(&nc_nvs, &k_u8, &v, 1u));
    CHECK_EQ(g.commits, 1u);
    g.open_rc = ESP_FAIL;
    CHECK(!ncore_save(&nc_nvs, &k_u8, &v, 1u));
    CHECK_EQ(g.open, 0);
}

TEST_CASE(an_erase_of_a_record_not_stored_is_done)
{
    memset(&g, 0, sizeof g);
    CHECK(ncore_erase(&nc_nvs, &k_u8));
    g.len = 1u;
    CHECK(ncore_erase(&nc_nvs, &k_u8));
    CHECK_EQ(g.len, 0u);
    g.erase_rc = ESP_FAIL;
    CHECK(!ncore_erase(&nc_nvs, &k_u8));
    g.open_rc = ESP_FAIL;
    CHECK(!ncore_erase(&nc_nvs, &k_u8));
    CHECK_EQ(g.open, 0);
}

int main(void)
{
    RUN(each_kind_comes_back_as_it_was_written);
    RUN(a_missing_namespace_or_key_is_none_and_any_other_result_an_error);
    RUN(a_blob_of_another_size_is_an_error);
    RUN(a_write_counts_only_once_it_is_committed);
    RUN(an_erase_of_a_record_not_stored_is_done);
    return test_summary("nc_nvs");
}
