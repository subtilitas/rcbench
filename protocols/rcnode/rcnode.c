/**
 * @file
 * @brief The rcbench sensor nodes' packets: encode, decode, control writes
 * and the wrap arithmetic.  See rcnode.h for the layouts.
 *
 * SPDX-License-Identifier: MIT
 */

#include "rcnode.h"
#include "rcnode_int.h"

#include <string.h>

/* ------------------------------------------------------------ bytes */

/**
 * @brief Write a 16-bit value, little-endian.
 *
 * @param b The destination.
 * @param v The value.
 */
static void put16(uint8_t *b, uint16_t v)
{
    b[0] = (uint8_t)(v & 0xFFu);
    b[1] = (uint8_t)(v >> 8);
}

/**
 * @brief Write a 32-bit value, little-endian.
 *
 * @param b The destination.
 * @param v The value.
 */
static void put32(uint8_t *b, uint32_t v)
{
    for (unsigned i = 0; i < 4u; ++i) {
        b[i] = (uint8_t)((v >> (8u * i)) & 0xFFu);
    }
}

/**
 * @brief Write the low 40 bits of a value, little-endian.
 *
 * @param b The destination.
 * @param v The value.
 */
static void put40(uint8_t *b, uint64_t v)
{
    for (unsigned i = 0; i < 5u; ++i) {
        b[i] = (uint8_t)((v >> (8u * i)) & 0xFFu);
    }
}

/**
 * @brief Read a 16-bit value, little-endian.
 *
 * @param b The source.
 * @return 0 to 65535.
 */
static uint16_t get16(const uint8_t *b)
{
    return (uint16_t)(b[0] | ((unsigned)b[1] << 8));
}

/**
 * @brief Read a 32-bit value, little-endian.
 *
 * @param b The source.
 * @return 0 to 4294967295.
 */
static uint32_t get32(const uint8_t *b)
{
    uint32_t v = 0u;
    for (unsigned i = 0; i < 4u; ++i) {
        v |= (uint32_t)b[i] << (8u * i);
    }
    return v;
}

/**
 * @brief Read a 40-bit value, little-endian.
 *
 * @param b The source.
 * @return The value in bits 39-0.
 */
static uint64_t get40(const uint8_t *b)
{
    uint64_t v = 0u;
    for (unsigned i = 0; i < 5u; ++i) {
        v |= (uint64_t)b[i] << (8u * i);
    }
    return v;
}

/**
 * @brief A uint32 as int32, two's complement, without implementation-defined
 * conversion.
 *
 * @param u The bits.
 * @return The signed value.
 */
static int32_t as_i32(uint32_t u)
{
    if (u <= (uint32_t)INT32_MAX) {
        return (int32_t)u;
    }
    return -(int32_t)(~u) - 1;
}

/**
 * @brief A uint16 as int16, two's complement.
 *
 * @param u The bits.
 * @return The signed value.
 */
static int16_t as_i16(uint16_t u)
{
    return (int16_t)(u <= 0x7FFFu ? (int32_t)u : (int32_t)u - 65536);
}

/**
 * @brief Write the header.
 *
 * @param b The destination.
 * @param type The packet type.
 * @param h The header; its type is ignored.
 */
static void put_hdr(uint8_t *b, uint8_t type, const rcnode_hdr_t *h)
{
    b[0] = type;
    b[1] = h->seq;
    put32(b + 2, h->t_node);
}

/**
 * @brief Read the header.
 *
 * @param b The source.
 * @param h Receives the header.
 */
static void get_hdr(const uint8_t *b, rcnode_hdr_t *h)
{
    h->type   = b[0];
    h->seq    = b[1];
    h->t_node = get32(b + 2);
}

/* ------------------------------------------------------------- uuid */

void rcnode_uuid(uint16_t id, uint8_t out[16])
{
    /* 72636265-6E63-6800-XXXX-000000000000, least significant byte first. */
    static const uint8_t k_base[16] = {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x68, 0x63, 0x6E, 0x65, 0x62, 0x63, 0x72,
    };
    if (out == NULL) {
        return;
    }
    memcpy(out, k_base, sizeof k_base);
    out[6] = (uint8_t)(id & 0xFFu);
    out[7] = (uint8_t)(id >> 8);
}

size_t rcnode_len(uint8_t type)
{
    static const struct {
        uint8_t type;   /* RCNODE_T_* */
        uint8_t len;    /* its length */
    } k_len[] = {
        { RCNODE_T_PWR_WIN,    RCNODE_PWR_WIN_LEN },
        { RCNODE_T_PWR_ACC,    RCNODE_PWR_ACC_LEN },
        { RCNODE_T_PWR_RUN,    RCNODE_PWR_RUN_LEN },
        { RCNODE_T_PWR_FRONT,  RCNODE_PWR_FRONT_LEN },
        { RCNODE_T_BAL_REPORT, RCNODE_BAL_REPORT_LEN },
        { RCNODE_T_STATUS,     RCNODE_STATUS_LEN },
        { RCNODE_T_INFO,       RCNODE_INFO_LEN },
        { RCNODE_T_CONFIG,     RCNODE_CONFIG_LEN },
        { RCNODE_T_ANG,        RCNODE_ANG_LEN },
        { RCNODE_T_SRV,        RCNODE_SRV_LEN },
        { RCNODE_T_ANG_SET,    RCNODE_ANG_SET_LEN },
        { RCNODE_T_SRV_PW,     RCNODE_SRV_PW_LEN },
        { RCNODE_T_SRV_WIN,    RCNODE_SRV_WIN_LEN },
        { RCNODE_T_SRV_PASS,   RCNODE_SRV_PASS_LEN },
        { RCNODE_T_SRV_LIM,    RCNODE_SRV_LIM_LEN },
    };
    for (size_t k = 0; k < sizeof k_len / sizeof k_len[0]; ++k) {
        if (k_len[k].type == type) {
            return k_len[k].len;
        }
    }
    return 0u;
}

/* ----------------------------------------------------------- encode */

size_t rcnode_enc_pwr_win(const rcnode_pwr_win_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_PWR_WIN_LEN) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_PWR_WIN, &p->hdr);
    out[6] = p->flags;
    out[7] = p->n;
    put32(out + 8, (uint32_t)p->i_mean);
    put32(out + 12, (uint32_t)p->i_max);
    put16(out + 16, p->v_mean);
    put16(out + 18, p->v_min);
    return RCNODE_PWR_WIN_LEN;
}

size_t rcnode_enc_pwr_acc(const rcnode_pwr_acc_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_PWR_ACC_LEN) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_PWR_ACC, &p->hdr);
    out[6] = p->flags;
    out[7] = p->epoch;
    put40(out + 8, p->charge);
    put40(out + 13, p->energy);
    put16(out + 18, (uint16_t)p->temp);
    return RCNODE_PWR_ACC_LEN;
}

size_t rcnode_enc_pwr_run(const rcnode_pwr_run_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_PWR_RUN_LEN) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_PWR_RUN, &p->hdr);
    out[6] = p->tag;
    out[7] = p->flags;
    put32(out + 8, (uint32_t)p->i_max);
    put16(out + 12, p->v_min);
    put32(out + 14, p->windows);
    return RCNODE_PWR_RUN_LEN;
}

size_t rcnode_enc_pwr_front(const rcnode_pwr_front_t *p, uint8_t *out,
                            size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_PWR_FRONT_LEN
        || (p->factor != RCNODE_FACTOR_NONE && !rcnode_factor_ok(p->factor))) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_PWR_FRONT, &p->hdr);
    out[6] = p->flags;
    out[7] = 0u;
    put16(out + 8, p->factor);
    return RCNODE_PWR_FRONT_LEN;
}

size_t rcnode_enc_bal_report(const rcnode_bal_report_t *p, uint8_t *out,
                             size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_BAL_REPORT_LEN
        || p->quality > 100u) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_BAL_REPORT, &p->hdr);
    put16(out + 6, p->flags);
    out[8] = p->quality;
    out[9] = p->revs;
    put16(out + 10, p->rpm);
    put16(out + 12, p->spread_pm);
    put16(out + 14, p->mag_1x);
    put16(out + 16, (uint16_t)(p->phase_1x % RCNODE_PHASE_STEPS));
    put16(out + 18, p->mag_2x);
    put16(out + 20, p->mag_blade);
    put16(out + 22, p->rms);
    return RCNODE_BAL_REPORT_LEN;
}

size_t rcnode_enc_status(const rcnode_status_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_STATUS_LEN) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_STATUS, &p->hdr);
    out[6] = (uint8_t)(p->flags & RCNODE_ST_MASK);
    out[7] = p->fw_rc;
    put16(out + 8, p->vbat);
    out[10] = p->fw[0];
    out[11] = p->fw[1];
    out[12] = p->fw[2];
    out[13] = p->sensor;
    put16(out + 14, p->errors);
    put16(out + 16, p->resets);
    put16(out + 18, p->dropped);
    return RCNODE_STATUS_LEN;
}

size_t rcnode_enc_info(const rcnode_info_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL || cap < RCNODE_INFO_LEN) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_INFO, &p->hdr);
    out[6] = p->proto;
    out[7] = p->role;
    out[8] = p->board;
    out[9] = p->addr_type;
    memcpy(out + 10, p->addr, 6);
    out[16] = p->i228_addr;
    out[17] = p->adcrange;
    put16(out + 18, p->shunt_uohm);
    return RCNODE_INFO_LEN;
}

/**
 * @brief Write a name into its 16 bytes, NUL padded.
 *
 * @param b The 16 bytes.
 * @param name The name, NUL-terminated, RCNODE_UNAME_MAX characters at most.
 */
static void put_name(uint8_t *b, const char *name)
{
    memset(b, 0, RCNODE_UNAME_MAX);
    const size_t n = rcnode_name_len(name, RCNODE_UNAME_MAX);
    memcpy(b, name, n);
}

/**
 * @brief Read a name from its 16 bytes: the characters up to the first
 *        NUL, every byte after it NUL.
 *
 * @param b The 16 bytes.
 * @param out Receives the name, NUL-terminated.
 * @return true when the padding is all NUL and rcnode_uname_ok() takes
 *         the name.
 */
static bool get_name(const uint8_t *b, char out[RCNODE_UNAME_MAX + 1u])
{
    size_t n = 0u;
    while (n < RCNODE_UNAME_MAX && b[n] != 0u) {
        out[n] = (char)b[n];
        ++n;
    }
    out[n] = '\0';
    for (size_t k = n; k < RCNODE_UNAME_MAX; ++k) {
        if (b[k] != 0u) {
            return false;
        }
    }
    return rcnode_uname_ok(out);
}

size_t rcnode_enc_config(const rcnode_config_t *p, uint8_t *out, size_t cap)
{
    if (p == NULL || out == NULL) {
        return 0u;
    }
    const size_t len = p->has_len ? RCNODE_CONFIG_LEN2 : RCNODE_CONFIG_LEN;
    if (cap < len || rcnode_name_len(p->name, sizeof p->name) > RCNODE_UNAME_MAX
        || !rcnode_uname_ok(p->name) || !rcnode_i228_ok(p->i228_set)
        || (p->has_len && !rcnode_len_ok(p->len_mm))) {
        return 0u;
    }
    put_hdr(out, RCNODE_T_CONFIG, &p->hdr);
    out[6] = p->flags;
    out[7] = p->i228_set;
    put16(out + 8, p->shunt_uohm);
    put16(out + 10, p->shunt_agreed);
    put16(out + 12, p->shunt_age_s);
    put_name(out + 14, p->name);
    if (p->has_len) {
        put16(out + RCNODE_CONFIG_LEN, p->len_mm);
    }
    return len;
}

/* ----------------------------------------------------------- decode */

/**
 * @brief Decode the body of a packet whose type and length are checked.
 *
 * @param b The bytes.
 * @param p Receives the packet.
 * @return RCNODE_OK or RCNODE_ERR_RANGE.
 */
static rcnode_err_t decode_body(const uint8_t *b, rcnode_pkt_t *p)
{
    switch (b[0]) {
    case RCNODE_T_PWR_WIN: {
        rcnode_pwr_win_t *w = &p->u.win;
        get_hdr(b, &w->hdr);
        w->flags  = b[6];
        w->n      = b[7];
        w->i_mean = as_i32(get32(b + 8));
        w->i_max  = as_i32(get32(b + 12));
        w->v_mean = get16(b + 16);
        w->v_min  = get16(b + 18);
        return RCNODE_OK;
    }
    case RCNODE_T_PWR_ACC: {
        rcnode_pwr_acc_t *a = &p->u.acc;
        get_hdr(b, &a->hdr);
        a->flags  = b[6];
        a->epoch  = b[7];
        a->charge = get40(b + 8);
        a->energy = get40(b + 13);
        a->temp   = as_i16(get16(b + 18));
        return RCNODE_OK;
    }
    case RCNODE_T_PWR_RUN: {
        rcnode_pwr_run_t *r = &p->u.run;
        get_hdr(b, &r->hdr);
        r->tag     = b[6];
        r->flags   = b[7];
        r->i_max   = as_i32(get32(b + 8));
        r->v_min   = get16(b + 12);
        r->windows = get32(b + 14);
        return RCNODE_OK;
    }
    case RCNODE_T_PWR_FRONT: {
        rcnode_pwr_front_t *f = &p->u.front;
        get_hdr(b, &f->hdr);
        f->flags  = b[6];
        f->factor = get16(b + 8);
        return (f->factor == RCNODE_FACTOR_NONE || rcnode_factor_ok(f->factor))
               ? RCNODE_OK : RCNODE_ERR_RANGE;
    }
    case RCNODE_T_BAL_REPORT: {
        rcnode_bal_report_t *r = &p->u.bal;
        get_hdr(b, &r->hdr);
        r->flags     = get16(b + 6);
        r->quality   = b[8];
        r->revs      = b[9];
        r->rpm       = get16(b + 10);
        r->spread_pm = get16(b + 12);
        r->mag_1x    = get16(b + 14);
        r->phase_1x  = get16(b + 16);
        r->mag_2x    = get16(b + 18);
        r->mag_blade = get16(b + 20);
        r->rms       = get16(b + 22);
        return (r->phase_1x < RCNODE_PHASE_STEPS && r->quality <= 100u)
               ? RCNODE_OK : RCNODE_ERR_RANGE;
    }
    case RCNODE_T_STATUS: {
        rcnode_status_t *s = &p->u.status;
        get_hdr(b, &s->hdr);
        s->flags   = b[6];
        s->fw_rc   = b[7];
        s->vbat    = get16(b + 8);
        s->fw[0]   = b[10];
        s->fw[1]   = b[11];
        s->fw[2]   = b[12];
        s->sensor  = b[13];
        s->errors  = get16(b + 14);
        s->resets  = get16(b + 16);
        s->dropped = get16(b + 18);
        return s->sensor < (uint8_t)RCNODE_SENSOR_COUNT ? RCNODE_OK
                                                        : RCNODE_ERR_RANGE;
    }
    case RCNODE_T_CONFIG: {
        rcnode_config_t *c = &p->u.config;
        get_hdr(b, &c->hdr);
        c->flags        = b[6];
        c->i228_set     = b[7];
        c->shunt_uohm   = get16(b + 8);
        c->shunt_agreed = get16(b + 10);
        c->shunt_age_s  = get16(b + 12);
        const bool name_ok = get_name(b + 14, c->name);
        return (name_ok && rcnode_i228_ok(c->i228_set)) ? RCNODE_OK
                                                        : RCNODE_ERR_RANGE;
    }
    case RCNODE_T_ANG:
        return rcnode_ang_body(b, &p->u.ang);
    case RCNODE_T_SRV:
        return rcnode_srv_body(b, &p->u.srv);
    case RCNODE_T_SRV_PW:
        return rcnode_srv_pw_body(b, &p->u.srv_pw);
    case RCNODE_T_SRV_WIN:
        return rcnode_srv_win_body(b, &p->u.srv_win);
    case RCNODE_T_SRV_PASS:
        rcnode_srv_pass_body(b, &p->u.srv_pass);
        return RCNODE_OK;
    case RCNODE_T_SRV_LIM:
        return rcnode_srv_lim_body(b, &p->u.srv_lim);
    case RCNODE_T_ANG_SET:
        return rcnode_ang_set_body(b, &p->u.ang_set);
    default: {   /* RCNODE_T_INFO: the only other type with a length */
        rcnode_info_t *i = &p->u.info;
        get_hdr(b, &i->hdr);
        i->proto      = b[6];
        i->role       = b[7];
        i->board      = b[8];
        i->addr_type  = b[9];
        memcpy(i->addr, b + 10, 6);
        i->i228_addr  = b[16];
        i->adcrange   = b[17];
        i->shunt_uohm = get16(b + 18);
        return (i->proto != 0u && i->role != 0u) ? RCNODE_OK : RCNODE_ERR_RANGE;
    }
    }
}

rcnode_err_t rcnode_decode(const uint8_t *b, size_t n, rcnode_pkt_t *out)
{
    if (b == NULL || out == NULL) {
        return RCNODE_ERR_ARG;
    }
    if (n == 0u) {
        return RCNODE_ERR_LEN;
    }
    const size_t want = rcnode_len(b[0]);
    if (want == 0u) {
        return RCNODE_ERR_TYPE;
    }
    /* CONFIG's 32-byte form carries LENGTH after the 30 bytes. */
    const bool cfg_len = b[0] == RCNODE_T_CONFIG && n == RCNODE_CONFIG_LEN2;
    if (n != want && !cfg_len) {
        return RCNODE_ERR_LEN;
    }
    rcnode_pkt_t p;
    memset(&p, 0, sizeof p);
    const rcnode_err_t e = decode_body(b, &p);
    if (e != RCNODE_OK) {
        return e;
    }
    if (cfg_len) {
        p.u.config.has_len = true;
        p.u.config.len_mm = get16(b + RCNODE_CONFIG_LEN);
        if (!rcnode_len_ok(p.u.config.len_mm)) {
            return RCNODE_ERR_RANGE;
        }
    }
    get_hdr(b, &p.hdr);
    *out = p;
    return RCNODE_OK;
}

/* ---------------------------------------------------------- control */

/**
 * @brief The length of a control operation.
 *
 * @param op RCNODE_OP_*.
 * @return The bytes, 0 for an unknown operation.
 */
static size_t ctl_len(uint8_t op)
{
    switch (op) {
    case RCNODE_OP_SLEEP:
    case RCNODE_OP_OFF:
    case RCNODE_OP_CONFIG:
    case RCNODE_OP_ZERO:
    case RCNODE_OP_SRV_STOP:
    case RCNODE_OP_SRV_SAFE:
    case RCNODE_OP_SRV_PWREP:
    case RCNODE_OP_SRV_ACCEPT: return 1u;
    case RCNODE_OP_AXIS:
    case RCNODE_OP_ARC:    return 2u;
    case RCNODE_OP_OWNLEN:
    case RCNODE_OP_CAL:    return 3u;
    case RCNODE_OP_RUN:
    case RCNODE_OP_BLADES:
    case RCNODE_OP_LANG:
    case RCNODE_OP_I228:
    case RCNODE_OP_RANGE:
    case RCNODE_OP_ROLE:
    case RCNODE_OP_SRV_KA: return 2u;
    case RCNODE_OP_RPM:
    case RCNODE_OP_SHUNT:
    case RCNODE_OP_LENGTH:
    case RCNODE_OP_SRV_ARM: return 3u;
    case RCNODE_OP_FRONT:
    case RCNODE_OP_SRV_POWER: return 4u;
    case RCNODE_OP_NAME:   return 1u + RCNODE_UNAME_MAX;
    default:               return rcnode_srv_ctl_len(op);
    }
}

/**
 * @brief Whether a control write's value is in range.
 *
 * @param c The write.
 * @return true when a control write's value is in range.
 */
static bool ctl_in_range(const rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_RUN) {
        return c->tag != 0u;
    }
    if (c->op == RCNODE_OP_BLADES) {
        return c->blades >= RCNODE_BLADES_MIN && c->blades <= RCNODE_BLADES_MAX;
    }
    if (c->op == RCNODE_OP_RPM) {
        return c->rpm <= RCNODE_RPM_MAX;
    }
    if (c->op == RCNODE_OP_LANG) {
        return c->lang <= RCNODE_LANG_DE;
    }
    if (c->op == RCNODE_OP_SHUNT) {
        return c->shunt_uohm >= RCNODE_SHUNT_MIN_UOHM
               && c->shunt_uohm <= RCNODE_SHUNT_MAX_UOHM;
    }
    if (c->op == RCNODE_OP_NAME) {
        return rcnode_name_len(c->name, sizeof c->name) <= RCNODE_UNAME_MAX
               && rcnode_uname_ok(c->name);
    }
    if (c->op == RCNODE_OP_I228) {
        return rcnode_i228_ok(c->i228);
    }
    if (c->op == RCNODE_OP_RANGE) {
        return rcnode_range_ok(c->range);
    }
    if (c->op == RCNODE_OP_FRONT) {
        return c->factor == RCNODE_FACTOR_NONE
               ? c->front_flags == 0u
               : rcnode_factor_ok(c->factor)
                     && (c->front_flags & (uint8_t)~RCNODE_FF_ALL) == 0u;
    }
    if (c->op == RCNODE_OP_ROLE) {
        return c->role == RCNODE_ROLE_POWER || c->role == RCNODE_ROLE_BALANCE
               || c->role == RCNODE_ROLE_ANGLE;
    }
    if (c->op == RCNODE_OP_LENGTH || c->op == RCNODE_OP_OWNLEN) {
        return rcnode_len_ok(c->len_mm);
    }
    if (c->op == RCNODE_OP_SRV_KA) {
        return (c->ka & (uint8_t)~RCNODE_KA_ALL) == 0u;
    }
    if (c->op == RCNODE_OP_SRV_ARM) {
        return c->arm != 0u;
    }
    if (c->op == RCNODE_OP_SRV_POWER) {
        const uint16_t ports = (uint16_t)(c->pw_what & RCNODE_SPT_PORTS);
        const bool one_port = c->pw_what == ports && ports != 0u
                              && (ports & (uint16_t)(ports - 1u)) == 0u;
        return c->pw_on <= 1u && (c->pw_what == RCNODE_SPT_RAIL || one_port);
    }
    if (c->op == RCNODE_OP_AXIS) {
        return c->axis <= RCNODE_AXIS_Y;
    }
    if (c->op == RCNODE_OP_ARC) {
        return rcnode_arc_ok(c->arc_deg);
    }
    if (c->op == RCNODE_OP_CAL) {
        return c->cal_cmd <= RCNODE_CAL_CANCEL
               && (c->cal_cmd == RCNODE_CAL_FACE ? c->cal_face < RCNODE_FACES
                                                 : c->cal_face == 0u);
    }
    return rcnode_srv_ctl_ok(c);
}

size_t rcnode_enc_ctl(const rcnode_ctl_t *c, uint8_t *out, size_t cap)
{
    if (c == NULL || out == NULL) {
        return 0u;
    }
    const size_t n = ctl_len(c->op);
    if (n == 0u || cap < n || !ctl_in_range(c)) {
        return 0u;
    }
    out[0] = c->op;
    if (c->op == RCNODE_OP_RUN) {
        out[1] = c->tag;
    } else if (c->op == RCNODE_OP_BLADES) {
        out[1] = c->blades;
    } else if (c->op == RCNODE_OP_RPM) {
        put16(out + 1, c->rpm);
    } else if (c->op == RCNODE_OP_LANG) {
        out[1] = c->lang;
    } else if (c->op == RCNODE_OP_SHUNT) {
        put16(out + 1, c->shunt_uohm);
    } else if (c->op == RCNODE_OP_NAME) {
        put_name(out + 1, c->name);
    } else if (c->op == RCNODE_OP_I228) {
        out[1] = c->i228;
    } else if (c->op == RCNODE_OP_RANGE) {
        out[1] = c->range;
    } else if (c->op == RCNODE_OP_FRONT) {
        out[1] = c->front_flags;
        put16(out + 2, c->factor);
    } else if (c->op == RCNODE_OP_ROLE) {
        out[1] = c->role;
    } else if (c->op == RCNODE_OP_LENGTH || c->op == RCNODE_OP_OWNLEN) {
        put16(out + 1, c->len_mm);
    } else if (c->op == RCNODE_OP_SRV_KA) {
        out[1] = c->ka;
    } else if (c->op == RCNODE_OP_SRV_ARM) {
        put16(out + 1, c->arm);
    } else if (c->op == RCNODE_OP_SRV_POWER) {
        out[1] = c->pw_on;
        put16(out + 2, c->pw_what);
    } else if (c->op == RCNODE_OP_AXIS) {
        out[1] = c->axis;
    } else if (c->op == RCNODE_OP_ARC) {
        out[1] = c->arc_deg;
    } else if (c->op == RCNODE_OP_CAL) {
        out[1] = c->cal_cmd;
        out[2] = c->cal_face;
    } else {
        rcnode_srv_ctl_put(c, out);
    }
    return n;
}

rcnode_err_t rcnode_dec_ctl(const uint8_t *b, size_t n, rcnode_ctl_t *out)
{
    if (b == NULL || out == NULL) {
        return RCNODE_ERR_ARG;
    }
    if (n == 0u) {
        return RCNODE_ERR_LEN;
    }
    const size_t want = ctl_len(b[0]);
    if (want == 0u) {
        return RCNODE_ERR_TYPE;
    }
    if (n != want) {
        return RCNODE_ERR_LEN;
    }
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = b[0];
    if (c.op == RCNODE_OP_RUN) {
        c.tag = b[1];
    } else if (c.op == RCNODE_OP_BLADES) {
        c.blades = b[1];
    } else if (c.op == RCNODE_OP_RPM) {
        c.rpm = get16(b + 1);
    } else if (c.op == RCNODE_OP_LANG) {
        c.lang = b[1];
    } else if (c.op == RCNODE_OP_SHUNT) {
        c.shunt_uohm = get16(b + 1);
    } else if (c.op == RCNODE_OP_NAME && !get_name(b + 1, c.name)) {
        return RCNODE_ERR_RANGE;
    } else if (c.op == RCNODE_OP_I228) {
        c.i228 = b[1];
    } else if (c.op == RCNODE_OP_RANGE) {
        c.range = b[1];
    } else if (c.op == RCNODE_OP_FRONT) {
        c.front_flags = b[1];
        c.factor = get16(b + 2);
    } else if (c.op == RCNODE_OP_ROLE) {
        c.role = b[1];
    } else if (c.op == RCNODE_OP_LENGTH || c.op == RCNODE_OP_OWNLEN) {
        c.len_mm = get16(b + 1);
    } else if (c.op == RCNODE_OP_SRV_KA) {
        c.ka = b[1];
    } else if (c.op == RCNODE_OP_SRV_ARM) {
        c.arm = get16(b + 1);
    } else if (c.op == RCNODE_OP_SRV_POWER) {
        c.pw_on = b[1];
        c.pw_what = get16(b + 2);
    } else if (c.op == RCNODE_OP_AXIS) {
        c.axis = b[1];
    } else if (c.op == RCNODE_OP_ARC) {
        c.arc_deg = b[1];
    } else if (c.op == RCNODE_OP_CAL) {
        c.cal_cmd = b[1];
        c.cal_face = b[2];
    } else {
        rcnode_srv_ctl_get(b, &c);
    }
    if (!ctl_in_range(&c)) {
        return RCNODE_ERR_RANGE;
    }
    *out = c;
    return RCNODE_OK;
}

bool rcnode_ctl_for_role(uint8_t role, uint8_t op)
{
    if (role == RCNODE_ROLE_SERVO) {
        return op == RCNODE_OP_LANG || op == RCNODE_OP_SRV_KA
               || op == RCNODE_OP_SRV_STOP || op == RCNODE_OP_SRV_ARM
               || op == RCNODE_OP_SRV_SAFE || op == RCNODE_OP_SRV_PWREP
               || op == RCNODE_OP_SRV_POWER || op == RCNODE_OP_SRV_TUN
               || op == RCNODE_OP_SRV_ACCEPT || op == RCNODE_OP_SRV_THR
               || op == RCNODE_OP_SRV_RUN || op == RCNODE_OP_SRV_GRANT
               || op == RCNODE_OP_SRV_WHO
               || op == RCNODE_OP_SRV_SUB || op == RCNODE_OP_SRV_STALL
               || op == RCNODE_OP_SRV_TRIP
               || (op >= RCNODE_OP_SRV_WINREP && op <= RCNODE_OP_SRV_CMD);
    }
    if (role == RCNODE_ROLE_ANGLE) {
        return op == RCNODE_OP_RUN || op == RCNODE_OP_OFF
               || op == RCNODE_OP_CONFIG || op == RCNODE_OP_NAME
               || op == RCNODE_OP_ROLE || op == RCNODE_OP_ZERO
               || op == RCNODE_OP_LENGTH || op == RCNODE_OP_AXIS
               || op == RCNODE_OP_ARC || op == RCNODE_OP_OWNLEN
               || op == RCNODE_OP_CAL;
    }
    if (role != RCNODE_ROLE_POWER && role != RCNODE_ROLE_BALANCE) {
        return false;
    }
    switch (op) {
    case RCNODE_OP_RUN:
    case RCNODE_OP_SLEEP:
    case RCNODE_OP_OFF:
    case RCNODE_OP_CONFIG:
    case RCNODE_OP_NAME:
    case RCNODE_OP_ROLE:
        return true;
    case RCNODE_OP_BLADES:
    case RCNODE_OP_RPM:
        return role == RCNODE_ROLE_BALANCE;
    case RCNODE_OP_LANG:
    case RCNODE_OP_SHUNT:
    case RCNODE_OP_I228:
    case RCNODE_OP_RANGE:
    case RCNODE_OP_FRONT:
        return role == RCNODE_ROLE_POWER;
    default:
        return false;
    }
}

rcnode_bond_t rcnode_srv_bond_class(uint8_t op, uint8_t arg)
{
    switch (op) {
    case RCNODE_OP_SRV_KA:
    case RCNODE_OP_SRV_KAT:
    case RCNODE_OP_SRV_STOP:
    case RCNODE_OP_SRV_SAFE:
    case RCNODE_OP_SRV_PWREP:
    case RCNODE_OP_SRV_WINREP:
    case RCNODE_OP_LANG:
        return RCNODE_BOND_ALWAYS;
    case RCNODE_OP_SRV_POWER:
        return arg == 0u ? RCNODE_BOND_ALWAYS : RCNODE_BOND_APP;
    case RCNODE_OP_SRV_SOURCE:
        return arg == RCNODE_SSRC_OFF ? RCNODE_BOND_ALWAYS : RCNODE_BOND_PANEL;
    case RCNODE_OP_SRV_TRIP:
        return arg == RCNODE_TRIP_REPORT ? RCNODE_BOND_ALWAYS : RCNODE_BOND_APP;
    case RCNODE_OP_SRV_ARM:
    case RCNODE_OP_SRV_PEAKS:
    case RCNODE_OP_SRV_SETMV:   /* the app sets the rail's voltage */
        return RCNODE_BOND_APP;
    case RCNODE_OP_SRV_ACCEPT:
    case RCNODE_OP_SRV_CMD:
    case RCNODE_OP_SRV_TUN:
    case RCNODE_OP_SRV_THR:
    case RCNODE_OP_SRV_SUB:
    case RCNODE_OP_SRV_STALL:
    case RCNODE_OP_SRV_RUN:
    case RCNODE_OP_SRV_GRANT:
    case RCNODE_OP_SRV_WHO:
        return RCNODE_BOND_PANEL;
    default:
        return RCNODE_BOND_NONE;
    }
}

/* ------------------------------------------------------- arithmetic */

uint8_t rcnode_seq_lost(uint8_t prev, uint8_t now)
{
    return (uint8_t)((uint8_t)(now - prev) - 1u);
}

int32_t rcnode_t_diff(uint32_t later, uint32_t earlier)
{
    return as_i32(later - earlier);
}

int64_t rcnode_sext40(uint64_t raw)
{
    const uint64_t v = raw & RCNODE_ACC_MASK;
    if ((v & 0x8000000000ull) == 0u) {
        return (int64_t)v;
    }
    /* v - 2^40, computed without an unsigned value past INT64_MAX. */
    return -(int64_t)(RCNODE_ACC_MASK - v) - 1;
}

uint64_t rcnode_energy_delta(uint64_t prev, uint64_t now)
{
    return (now - prev) & RCNODE_ACC_MASK;
}

int64_t rcnode_charge_delta(uint64_t prev, uint64_t now)
{
    return rcnode_sext40(now - prev);
}

bool rcnode_acc_restarted(const rcnode_pwr_acc_t *prev,
                          const rcnode_pwr_acc_t *now)
{
    if (prev == NULL || now == NULL) {
        return false;
    }
    if (prev->epoch != now->epoch) {
        return true;
    }
    if ((prev->flags & now->flags & RCNODE_AF_ENERGY_OK) == 0u) {
        return false;
    }
    return (now->energy & RCNODE_ACC_MASK) < (prev->energy & RCNODE_ACC_MASK);
}

bool rcnode_fits_mtu(uint16_t mtu, size_t len)
{
    return mtu >= 3u && len <= (size_t)mtu - 3u;
}

uint16_t rcnode_v_field(int32_t uv)
{
    if (uv <= 0) {
        return 0u;
    }
    const uint32_t steps = ((uint32_t)uv + RCNODE_V_STEP_UV / 2u) / RCNODE_V_STEP_UV;
    return steps > UINT16_MAX ? (uint16_t)UINT16_MAX : (uint16_t)steps;
}
