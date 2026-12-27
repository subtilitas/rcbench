/**
 * @file
 * @brief The node's own settings on the node (node_store.h over NVS): the
 *        name, the INA228's address setting, the shunt and its agreed
 *        value, the range choice, the last panel's language; the writes from the panel and
 *        from the display node's SETUP; RCNODE_T_CONFIG on STREAM.
 *
 * NVS (non-volatile storage): namespace "pwr", key "shunt_uohm", the
 * shunt, where the release before kept it; namespace "node", keys "name",
 * "i228", "shunt_agr", "range", "lang", "screen" and "light".  A mutex guards the settings: the `node`
 * task takes the panel's writes, `disp` the display node's SETUP, NimBLE's
 * host task reads the name for the advertising and the shunt for INFO.
 *
 * RCNODE_T_CONFIG goes on STREAM once a central wrote RCNODE_OP_CONFIG on
 * the link, at once and after each change; the link's end stops it, so a
 * central built before CONFIG never receives one.  Once the central wrote
 * RCNODE_OP_LENGTH on the link, CONFIG takes its 32-byte form with the
 * angle role's own LENGTH (node_set_own_len()); a central built before
 * LENGTH never writes it and keeps receiving 30 bytes.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nc_nvs.h"

/** @brief The mutex over s_st. */
static SemaphoreHandle_t s_mx;
/** @brief The settings. */
static nst_t s_st;

/** @brief Each key's record: namespace, key, kind (node core,
 *         ncore_store.h), in nst_key_t's order. */
static const ncore_rec_t k_rec[NST_K_COUNT] = {
    [NST_K_NAME]   = { "node", "name", NCORE_REC_STR, RCNODE_UNAME_MAX },
    [NST_K_I228]   = { "node", "i228", NCORE_REC_U8, 0u },
    [NST_K_SHUNT]  = { "pwr", "shunt_uohm", NCORE_REC_U16, 0u },
    [NST_K_AGREED] = { "node", "shunt_agr", NCORE_REC_U16, 0u },
    [NST_K_LANG]   = { "node", "lang", NCORE_REC_U8, 0u },
    [NST_K_RANGE]  = { "node", "range", NCORE_REC_U8, 0u },
    [NST_K_SCREEN] = { "node", "screen", NCORE_REC_U8, 0u },
    [NST_K_LIGHT]  = { "node", "light", NCORE_REC_U8, 0u },
};

/**
 * @brief nst_io_t's read: the key's record from NVS (nc_nvs).
 * @param ctx Unused.  @param k The key.  @param buf Receives the value.
 * @param n Its size.
 * @return NCORE_READ_*.
 */
static ncore_read_t nvs_load(void *ctx, nst_key_t k, void *buf, size_t n)
{
    (void)ctx;
    return (unsigned)k < NST_K_COUNT
               ? ncore_lookup(&nc_nvs, &k_rec[k], buf, n) : NCORE_READ_ERROR;
}

/**
 * @brief nst_io_t's write: the key's record to NVS, committed.
 * @param ctx Unused.  @param k The key.  @param buf The value.
 * @param n Its size.
 * @return false when NVS failed.
 */
static bool nvs_save(void *ctx, nst_key_t k, const void *buf, size_t n)
{
    (void)ctx;
    return (unsigned)k < NST_K_COUNT && ncore_save(&nc_nvs, &k_rec[k], buf, n);
}

/** @brief The settings' store: the records in NVS. */
static const nst_io_t k_io = { nvs_load, nvs_save, NULL };

/** @brief The node's ms clock.  @return ms. */
static uint32_t now_ms(void)
{
    return (uint32_t)(node_us() / 1000u);
}

void node_set_start(bool power)
{
    s_mx = xSemaphoreCreateMutex();
    nst_load(&s_st, &k_io, power);
    ESP_LOGI(NODE_TAG, "set: name \"%s\", INA228 %s 0x%02X, shunt %uuOhm, "
             "agreed %uuOhm, range %u", s_st.v.name,
             s_st.v.i228 == RCNODE_I228_AUTO ? "AUTO" : "at",
             (unsigned)s_st.v.i228, (unsigned)s_st.v.shunt,
             (unsigned)s_st.agreed, (unsigned)s_st.v.range);
    const unsigned no = nst_unread(&s_st.v);
    if (no != 0u) {
        ESP_LOGE(NODE_TAG, "set:%s%s cannot be read: no value goes out until "
                 "it is written",
                 (no & NST_CH_SHUNT) != 0u ? " SHUNT" : "",
                 (no & NST_CH_I228) != 0u ? " INA228 ADDRESS" : "");
    }
}

/** @brief Take the mutex; before node_set_start() there is none. */
static void lock(void)
{
    if (s_mx != NULL) {
        (void)xSemaphoreTake(s_mx, portMAX_DELAY);
    }
}

/** @brief Give the mutex back. */
static void unlock(void)
{
    if (s_mx != NULL) {
        (void)xSemaphoreGive(s_mx);
    }
}

/** @brief The central wrote LENGTH on this link: CONFIG's 32 bytes.  Under
 *  the lock. */
static bool s_len_link;
/** @brief The angle role's own LENGTH, mm, for CONFIG.  Under the lock. */
static uint16_t s_own_len;

void node_set_vals(nst_vals_t *out)
{
    lock();
    *out = s_st.v;
    unlock();
}

uint8_t node_set_lang(void)
{
    lock();
    const uint8_t l = s_st.lang;
    unlock();
    return l;
}

/** @brief RCNODE_T_CONFIG on STREAM, when a central asked for it. */
static void push_config(void)
{
    rcnode_config_t c;
    lock();
    const bool due = nst_sends_config(&s_st);
    if (due) {
        nst_config(&s_st, now_ms(), &c);
        c.has_len = s_len_link;
        c.len_mm = s_own_len;
    }
    unlock();
    if (!due) {
        return;
    }
    c.hdr.t_node = (uint32_t)node_us();
    /* The image's update kind, for the panel's choice of update image. */
    c.flags = (uint8_t)((c.flags & ~RCNODE_CF_KIND_MASK)
                        | ((NODE_IMAGE_KIND << RCNODE_CF_KIND_SHIFT)
                           & RCNODE_CF_KIND_MASK));
    uint8_t b[RCNODE_CONFIG_LEN2];
    const size_t n = rcnode_enc_config(&c, b, sizeof b);
    if (n != 0u) {
        node_ble_stream(b, n);
    }
}

/**
 * @brief What a change touched, applied: the part's set-up and the
 *        advertised name.
 * @param ch NST_CH_*.
 */
static void apply(unsigned ch)
{
    nst_vals_t v;
    node_set_vals(&v);
#if NODE_HAS_PWR
    if (node_role->role == RCNODE_ROLE_POWER && (ch & NST_CH_SHUNT) != 0u) {
        node_pwr_set_shunt(v.shunt);
    }
    if (node_role->role == RCNODE_ROLE_POWER && (ch & NST_CH_I228) != 0u) {
        node_pwr_set_addr(v.i228);
    }
    if (node_role->role == RCNODE_ROLE_POWER) {
        node_pwr_set_known(nst_unread(&v) == 0u);   /* after the two above */
    }
    if (node_role->role == RCNODE_ROLE_POWER && (ch & NST_CH_RANGE) != 0u) {
        node_pwr_set_range(node_set_range());
    }
#endif
    if ((ch & NST_CH_NAME) != 0u) {
        node_ble_rename();
    }
    if (ch != 0u) {
        push_config();
    }
}

unsigned node_set_setup_save(const nst_vals_t *v)
{
    lock();
    const unsigned ch = nst_setup_save(&s_st, &k_io, v, now_ms());
    const uint32_t failed = s_st.failed;
    unlock();
    ESP_LOGI(NODE_TAG, "set: SETUP saved, changed 0x%X, %u store writes failed",
             ch, (unsigned)failed);
    apply(ch);
    return ch;
}

void node_set_own_len(uint16_t mm)
{
    lock();
    const bool changed = mm != s_own_len;
    s_own_len = mm;
    unlock();
    if (changed) {
        push_config();
    }
}

void node_set_control(const rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_LENGTH) {
        lock();
        const bool first = !s_len_link;
        s_len_link = true;
        unlock();
        if (first) {
            push_config();   /* the 32-byte form, when CONFIG was asked */
        }
        return;
    }
    if (c->op == RCNODE_OP_CONFIG) {
        lock();
        nst_ask(&s_st, true);
        unlock();
        push_config();
        return;
    }
    if (c->op == RCNODE_OP_LANG) {
        lock();
        (void)nst_lang(&s_st, &k_io, c->lang);
        unlock();
        return;
    }
    lock();
    const unsigned ch = nst_panel_op(&s_st, &k_io, c);
    unlock();
    apply(ch);
    if (ch == 0u && c->op == RCNODE_OP_SHUNT) {
        push_config();      /* the same shunt again: the answer still owed */
    }
}

void node_set_link_end(void)
{
    lock();
    nst_ask(&s_st, false);
    s_len_link = false;
    unlock();
}

uint8_t node_set_range(void)
{
    lock();
    const uint8_t r = s_st.v.range;
    unlock();
    return r;
}

uint16_t node_set_shunt(void)
{
    lock();
    const uint16_t v = s_st.v.shunt;
    unlock();
    return v;
}
