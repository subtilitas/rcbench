/**
 * @file
 * @brief A plane's types, counts, positions and what they hold.  See
 *        plane.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane.h"

#include <string.h>

#include "bleuart.h"
#include "servo_rudder_auto.h"

_Static_assert(sizeof(plane_t) <= PLANE_BYTES_MAX, "the size plane.h states");
_Static_assert(PLANE_ADDR_SIZE == BLEU_ADDR_TEXT_MAX,
               "a node's address as bleu_addr_format() writes it");
_Static_assert(PLANE_KEYS <= UINT8_MAX, "a key fits a byte");

/** @brief What a position is, whatever the counts. */
typedef struct {
    const char  *text;     /**< plane_key_text()                           */
    plane_kind_t kind;     /**< the kind of surface                        */
    plane_ask_t  ask;      /**< the count it depends on                    */
    uint8_t      nth;      /**< the smallest count that has it             */
    plane_side_t side;     /**< its side when its partner is there         */
    plane_key_t  partner;  /**< its counterpart; PLANE_K_NONE for none     */
    plane_name_t one;      /**< its name at a count of 1                   */
    plane_name_t many;     /**< its name at a higher count                 */
} pos_def_t;

/** @brief The positions, by plane_key_t. */
static const pos_def_t k_pos[PLANE_KEYS] = {
    [PLANE_K_AILERON_L1] = { "aileron_l1", PLANE_KIND_AILERON,
        PLANE_ASK_AILERONS, 1u, PLANE_SIDE_LEFT,
        PLANE_K_AILERON_R1, PLANE_NAME_AILERON_L, PLANE_NAME_AILERON_OUTER_L },
    [PLANE_K_AILERON_L2] = { "aileron_l2", PLANE_KIND_AILERON,
        PLANE_ASK_AILERONS, 2u, PLANE_SIDE_LEFT,
        PLANE_K_AILERON_R2, PLANE_NAME_AILERON_INNER_L, PLANE_NAME_AILERON_INNER_L },
    [PLANE_K_FLAP_L1] = { "flap_l1", PLANE_KIND_FLAP,
        PLANE_ASK_FLAPS, 1u, PLANE_SIDE_LEFT,
        PLANE_K_FLAP_R1, PLANE_NAME_FLAP_L, PLANE_NAME_FLAP_OUTER_L },
    [PLANE_K_FLAP_L2] = { "flap_l2", PLANE_KIND_FLAP,
        PLANE_ASK_FLAPS, 2u, PLANE_SIDE_LEFT,
        PLANE_K_FLAP_R2, PLANE_NAME_FLAP_INNER_L, PLANE_NAME_FLAP_INNER_L },
    [PLANE_K_AIRBRAKE_L] = { "airbrake_l", PLANE_KIND_AIRBRAKE,
        PLANE_ASK_AIRBRAKES, 1u, PLANE_SIDE_LEFT,
        PLANE_K_AIRBRAKE_R, PLANE_NAME_AIRBRAKE_L, PLANE_NAME_AIRBRAKE_L },
    [PLANE_K_AIRBRAKE_R] = { "airbrake_r", PLANE_KIND_AIRBRAKE,
        PLANE_ASK_AIRBRAKES, 1u, PLANE_SIDE_RIGHT,
        PLANE_K_AIRBRAKE_L, PLANE_NAME_AIRBRAKE_R, PLANE_NAME_AIRBRAKE_R },
    [PLANE_K_FLAP_R2] = { "flap_r2", PLANE_KIND_FLAP,
        PLANE_ASK_FLAPS, 2u, PLANE_SIDE_RIGHT,
        PLANE_K_FLAP_L2, PLANE_NAME_FLAP_INNER_R, PLANE_NAME_FLAP_INNER_R },
    [PLANE_K_FLAP_R1] = { "flap_r1", PLANE_KIND_FLAP,
        PLANE_ASK_FLAPS, 1u, PLANE_SIDE_RIGHT,
        PLANE_K_FLAP_L1, PLANE_NAME_FLAP_R, PLANE_NAME_FLAP_OUTER_R },
    [PLANE_K_AILERON_R2] = { "aileron_r2", PLANE_KIND_AILERON,
        PLANE_ASK_AILERONS, 2u, PLANE_SIDE_RIGHT,
        PLANE_K_AILERON_L2, PLANE_NAME_AILERON_INNER_R, PLANE_NAME_AILERON_INNER_R },
    [PLANE_K_AILERON_R1] = { "aileron_r1", PLANE_KIND_AILERON,
        PLANE_ASK_AILERONS, 1u, PLANE_SIDE_RIGHT,
        PLANE_K_AILERON_L1, PLANE_NAME_AILERON_R, PLANE_NAME_AILERON_OUTER_R },
    [PLANE_K_ELEVON_L1] = { "elevon_l1", PLANE_KIND_ELEVON,
        PLANE_ASK_ELEVONS, 1u, PLANE_SIDE_LEFT,
        PLANE_K_ELEVON_R1, PLANE_NAME_ELEVON_L, PLANE_NAME_ELEVON_OUTER_L },
    [PLANE_K_ELEVON_L2] = { "elevon_l2", PLANE_KIND_ELEVON,
        PLANE_ASK_ELEVONS, 2u, PLANE_SIDE_LEFT,
        PLANE_K_ELEVON_R2, PLANE_NAME_ELEVON_INNER_L, PLANE_NAME_ELEVON_INNER_L },
    [PLANE_K_ELEVON_R2] = { "elevon_r2", PLANE_KIND_ELEVON,
        PLANE_ASK_ELEVONS, 2u, PLANE_SIDE_RIGHT,
        PLANE_K_ELEVON_L2, PLANE_NAME_ELEVON_INNER_R, PLANE_NAME_ELEVON_INNER_R },
    [PLANE_K_ELEVON_R1] = { "elevon_r1", PLANE_KIND_ELEVON,
        PLANE_ASK_ELEVONS, 1u, PLANE_SIDE_RIGHT,
        PLANE_K_ELEVON_L1, PLANE_NAME_ELEVON_R, PLANE_NAME_ELEVON_OUTER_R },
    [PLANE_K_VTAIL_L] = { "vtail_l", PLANE_KIND_VTAIL,
        PLANE_ASK_TAIL, PLANE_TAIL_V, PLANE_SIDE_LEFT,
        PLANE_K_VTAIL_R, PLANE_NAME_VTAIL_L, PLANE_NAME_VTAIL_L },
    [PLANE_K_VTAIL_R] = { "vtail_r", PLANE_KIND_VTAIL,
        PLANE_ASK_TAIL, PLANE_TAIL_V, PLANE_SIDE_RIGHT,
        PLANE_K_VTAIL_L, PLANE_NAME_VTAIL_R, PLANE_NAME_VTAIL_R },
    [PLANE_K_ELEVATOR_1] = { "elevator_1", PLANE_KIND_ELEVATOR,
        PLANE_ASK_ELEVATORS, 1u, PLANE_SIDE_LEFT,
        PLANE_K_ELEVATOR_2, PLANE_NAME_ELEVATOR, PLANE_NAME_ELEVATOR_L },
    [PLANE_K_ELEVATOR_2] = { "elevator_2", PLANE_KIND_ELEVATOR,
        PLANE_ASK_ELEVATORS, 2u, PLANE_SIDE_RIGHT,
        PLANE_K_ELEVATOR_1, PLANE_NAME_ELEVATOR_R, PLANE_NAME_ELEVATOR_R },
    [PLANE_K_SERVO_1] = { "servo_1", PLANE_KIND_SERVO,
        PLANE_ASK_SERVOS, 1u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SERVO_1, PLANE_NAME_SERVO_1 },
    [PLANE_K_SERVO_2] = { "servo_2", PLANE_KIND_SERVO,
        PLANE_ASK_SERVOS, 2u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SERVO_2, PLANE_NAME_SERVO_2 },
    [PLANE_K_SERVO_3] = { "servo_3", PLANE_KIND_SERVO,
        PLANE_ASK_SERVOS, 3u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SERVO_3, PLANE_NAME_SERVO_3 },
    [PLANE_K_SERVO_4] = { "servo_4", PLANE_KIND_SERVO,
        PLANE_ASK_SERVOS, 4u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SERVO_4, PLANE_NAME_SERVO_4 },
    [PLANE_K_SWASH_1] = { "swash_1", PLANE_KIND_SWASH,
        PLANE_ASK_SWASH, 1u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SWASH_1, PLANE_NAME_SWASH_1 },
    [PLANE_K_SWASH_2] = { "swash_2", PLANE_KIND_SWASH,
        PLANE_ASK_SWASH, 2u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SWASH_2, PLANE_NAME_SWASH_2 },
    [PLANE_K_SWASH_3] = { "swash_3", PLANE_KIND_SWASH,
        PLANE_ASK_SWASH, 3u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SWASH_3, PLANE_NAME_SWASH_3 },
    [PLANE_K_SWASH_4] = { "swash_4", PLANE_KIND_SWASH,
        PLANE_ASK_SWASH, 4u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_SWASH_4, PLANE_NAME_SWASH_4 },
    [PLANE_K_TAIL_ROTOR] = { "tail_rotor", PLANE_KIND_TAIL_ROTOR,
        PLANE_ASK_TAIL_ROTOR, 1u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_TAIL_ROTOR, PLANE_NAME_TAIL_ROTOR },
    [PLANE_K_OTHER_1] = { "other_1", PLANE_KIND_OTHER,
        PLANE_ASK_OTHERS, 1u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_OTHER_1, PLANE_NAME_OTHER_1 },
    [PLANE_K_OTHER_2] = { "other_2", PLANE_KIND_OTHER,
        PLANE_ASK_OTHERS, 2u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_OTHER_2, PLANE_NAME_OTHER_2 },
    [PLANE_K_OTHER_3] = { "other_3", PLANE_KIND_OTHER,
        PLANE_ASK_OTHERS, 3u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_OTHER_3, PLANE_NAME_OTHER_3 },
    [PLANE_K_OTHER_4] = { "other_4", PLANE_KIND_OTHER,
        PLANE_ASK_OTHERS, 4u, PLANE_SIDE_NONE,
        PLANE_K_NONE, PLANE_NAME_OTHER_4, PLANE_NAME_OTHER_4 },
    [PLANE_K_RUDDER_1] = { "rudder_1", PLANE_KIND_RUDDER,
        PLANE_ASK_RUDDERS, 1u, PLANE_SIDE_LEFT,
        PLANE_K_RUDDER_2, PLANE_NAME_RUDDER, PLANE_NAME_RUDDER_L },
    [PLANE_K_RUDDER_2] = { "rudder_2", PLANE_KIND_RUDDER,
        PLANE_ASK_RUDDERS, 2u, PLANE_SIDE_RIGHT,
        PLANE_K_RUDDER_1, PLANE_NAME_RUDDER_R, PLANE_NAME_RUDDER_R },
};

/** @brief The range of each count, by type; {0, 0, 0} is not asked and has
 *         none, one value alone is not asked either. */
static const plane_range_t k_ask[PLANE_TYPE_COUNT][PLANE_ASK_COUNT] = {
    [PLANE_GLIDER] = {
        [PLANE_ASK_AILERONS]  = { 1u, 2u, 1u },
        [PLANE_ASK_FLAPS]     = { 0u, 2u, 1u },
        [PLANE_ASK_AIRBRAKES] = { 0u, 1u, 0u },
        [PLANE_ASK_TAIL]      = { PLANE_TAIL_CROSS, PLANE_TAIL_V,
                                  PLANE_TAIL_CROSS },
        [PLANE_ASK_ELEVATORS] = { 1u, 1u, 1u },
        [PLANE_ASK_RUDDERS]   = { 1u, 1u, 1u },
        [PLANE_ASK_OTHERS]    = { 0u, 4u, 0u },
    },
    [PLANE_AEROBATICS] = {
        [PLANE_ASK_AILERONS]  = { 1u, 2u, 1u },
        [PLANE_ASK_ELEVATORS] = { 1u, 2u, 2u },
        [PLANE_ASK_RUDDERS]   = { 1u, 2u, 1u },
        [PLANE_ASK_OTHERS]    = { 0u, 4u, 0u },
    },
    [PLANE_MOTOR] = {
        [PLANE_ASK_AILERONS]  = { 1u, 2u, 1u },
        [PLANE_ASK_FLAPS]     = { 0u, 2u, 1u },
        [PLANE_ASK_TAIL]      = { PLANE_TAIL_CROSS, PLANE_TAIL_V,
                                  PLANE_TAIL_CROSS },
        [PLANE_ASK_ELEVATORS] = { 1u, 2u, 1u },
        [PLANE_ASK_RUDDERS]   = { 1u, 1u, 1u },
        [PLANE_ASK_OTHERS]    = { 0u, 4u, 0u },
    },
    [PLANE_DELTA] = {
        [PLANE_ASK_ELEVONS]   = { 1u, 2u, 1u },
        [PLANE_ASK_RUDDERS]   = { 0u, 2u, 0u },
        [PLANE_ASK_OTHERS]    = { 0u, 4u, 0u },
    },
    [PLANE_HELICOPTER] = {
        [PLANE_ASK_SWASH]      = { 3u, 4u, 3u },
        [PLANE_ASK_TAIL_ROTOR] = { 1u, 1u, 1u },
        [PLANE_ASK_OTHERS]     = { 0u, 4u, 0u },
    },
    [PLANE_SERVOS] = {
        [PLANE_ASK_SERVOS]    = { 1u, 4u, 1u },
    },
};

/**
 * @brief Whether a tail in V form takes the place of what @p ask counts.
 * @param p   The plane.
 * @param ask The count.
 * @return true for elevators and rudders of a V tail.
 */
static bool vtail_replaces(const plane_t *p, plane_ask_t ask)
{
    return p->count[PLANE_ASK_TAIL] == (uint8_t)PLANE_TAIL_V
           && (ask == PLANE_ASK_ELEVATORS || ask == PLANE_ASK_RUDDERS);
}

/**
 * @brief Whether the plane has position @p key.
 * @param p   The plane.
 * @param key The position.
 * @return false for a NULL, a key out of range and a hidden position.
 */
static bool shown(const plane_t *p, plane_key_t key)
{
    if (p == NULL || (unsigned)key >= PLANE_KEYS) {
        return false;
    }
    const pos_def_t *d = &k_pos[key];
    return p->count[d->ask] >= d->nth && !vtail_replaces(p, d->ask);
}

/**
 * @brief The first rule a write to position @p key breaks.
 * @param p   The plane.
 * @param key The position.
 * @return PLANE_OK, PLANE_ERR_ARG for a NULL, or PLANE_ERR_POSITION.
 */
static plane_err_t writable(const plane_t *p, plane_key_t key)
{
    if (p == NULL) {
        return PLANE_ERR_ARG;
    }
    return shown(p, key) ? PLANE_OK : PLANE_ERR_POSITION;
}

/**
 * @brief Whether the angle node measures at a kind of surface.
 * @param kind The kind.
 * @return false for a helicopter's servos and the other ones.
 */
static bool has_hinge(plane_kind_t kind)
{
    return kind != PLANE_KIND_SWASH && kind != PLANE_KIND_TAIL_ROTOR
           && kind != PLANE_KIND_OTHER;
}

plane_err_t plane_init(plane_t *p, plane_type_t type)
{
    if (p == NULL || (unsigned)type >= PLANE_TYPE_COUNT) {
        return PLANE_ERR_ARG;
    }
    memset(p, 0, sizeof(*p));
    p->type = (uint8_t)type;
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        p->count[a] = k_ask[type][a].def;
    }
    return PLANE_OK;
}

bool plane_ask(plane_type_t type, plane_ask_t ask, plane_range_t *r)
{
    if ((unsigned)type >= PLANE_TYPE_COUNT
        || (unsigned)ask >= PLANE_ASK_COUNT) {
        return false;
    }
    const plane_range_t *d = &k_ask[type][ask];
    if (d->min == d->max) {
        return false;
    }
    if (r != NULL) {
        *r = *d;
    }
    return true;
}

bool plane_asks(const plane_t *p, plane_ask_t ask)
{
    return p != NULL && plane_ask((plane_type_t)p->type, ask, NULL)
           && !vtail_replaces(p, ask);
}

plane_err_t plane_set_count(plane_t *p, plane_ask_t ask, unsigned value)
{
    plane_range_t r;
    if (p == NULL || (unsigned)ask >= PLANE_ASK_COUNT) {
        return PLANE_ERR_ARG;
    }
    if (!plane_ask((plane_type_t)p->type, ask, &r)) {
        return PLANE_ERR_ASK;
    }
    if (value < r.min || value > r.max) {
        return PLANE_ERR_COUNT;
    }
    p->count[ask] = (uint8_t)value;
    return PLANE_OK;
}

size_t plane_list(const plane_t *p, plane_key_t keys[PLANE_SHOWN_MAX])
{
    size_t n = 0u;
    for (unsigned k = 0u; k < PLANE_KEYS && n < PLANE_SHOWN_MAX; ++k) {
        if (shown(p, (plane_key_t)k)) {
            if (keys != NULL) {
                keys[n] = (plane_key_t)k;
            }
            ++n;
        }
    }
    return n;
}

bool plane_pos_info(const plane_t *p, plane_key_t key, plane_pos_info_t *info)
{
    if (!shown(p, key)) {
        return false;
    }
    if (info != NULL) {
        const pos_def_t *d = &k_pos[key];
        const bool paired = shown(p, d->partner);
        info->kind = d->kind;
        info->side = paired ? d->side : PLANE_SIDE_NONE;
        info->name = (p->count[d->ask] > 1u) ? d->many : d->one;
        info->partner = paired ? d->partner : PLANE_K_NONE;
        info->hinge = has_hinge(d->kind);
        info->vertical = d->kind == PLANE_KIND_RUDDER;
    }
    return true;
}

const plane_pos_t *plane_pos(const plane_t *p, plane_key_t key)
{
    return shown(p, key) ? &p->pos[key] : NULL;
}

const char *plane_key_text(plane_key_t key)
{
    return ((unsigned)key < PLANE_KEYS) ? k_pos[key].text : "";
}

/**
 * @brief Take every port off, those of hidden positions too.
 * @param p The plane.
 */
static void drop_ports(plane_t *p)
{
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        p->pos[k].port = PLANE_PORT_NONE;
    }
}

plane_err_t plane_set_bench(plane_t *p)
{
    if (p == NULL) {
        return PLANE_ERR_ARG;
    }
    if (p->target != (uint8_t)PLANE_ON_BENCH) {
        drop_ports(p);
    }
    p->target = (uint8_t)PLANE_ON_BENCH;
    p->node_addr[0] = '\0';
    p->node_name[0] = '\0';
    return PLANE_OK;
}

/**
 * @brief Whether @p s is a name plane_set_node() takes.
 * @param s The name.
 * @return true for "" and up to 23 of its characters without a space at
 *         either end.
 */
static bool node_name_ok(const char *s)
{
    size_t n = 0u;
    for (; s[n] != '\0'; ++n) {
        const char c = s[n];
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
                        || (c >= '0' && c <= '9') || c == ' ' || c == '-'
                        || c == '_' || c == '.';
        if (!ok || n + 1u >= PLANE_NODE_NAME_SIZE) {
            return false;
        }
    }
    return n == 0u || (s[0] != ' ' && s[n - 1u] != ' ');
}

plane_err_t plane_set_node(plane_t *p, const char *addr, const char *name)
{
    bleu_addr_t a;
    char text[PLANE_ADDR_SIZE] = "";
    if (p == NULL || addr == NULL || name == NULL) {
        return PLANE_ERR_ARG;
    }
    if (!bleu_addr_parse(addr, &a)
        || bleu_addr_format(&a, true, text, sizeof(text)) == 0u) {
        return PLANE_ERR_ADDR;
    }
    if (!node_name_ok(name)) {
        return PLANE_ERR_NODE_NAME;
    }
    if (p->target != (uint8_t)PLANE_ON_NODE) {
        drop_ports(p);
    }
    p->target = (uint8_t)PLANE_ON_NODE;
    memcpy(p->node_addr, text, sizeof(text));
    /* name may be p->node_name itself. */
    memmove(p->node_name, name, strlen(name) + 1u);
    return PLANE_OK;
}

unsigned plane_ports(const plane_t *p)
{
    if (p == NULL) {
        return 0u;
    }
    return (p->target == (uint8_t)PLANE_ON_NODE) ? PLANE_NODE_PORTS
                                                 : PLANE_BENCH_PORTS;
}

plane_key_t plane_port_owner(const plane_t *p, unsigned port)
{
    for (unsigned k = 0u; k < PLANE_KEYS && port != PLANE_PORT_NONE; ++k) {
        if (shown(p, (plane_key_t)k) && p->pos[k].port == port) {
            return (plane_key_t)k;
        }
    }
    return PLANE_K_NONE;
}

/**
 * @brief Take a position's servo off, and what was found with it.
 * @param s The position.
 */
static void drop_servo(plane_pos_t *s)
{
    s->servo[0] = '\0';
    s->run[0] = '\0';
    s->state = (uint8_t)PLANE_OPEN;
    memset(&s->learned, 0, sizeof(s->learned));
}

/**
 * @brief Write an out key.
 * @param who The place; NULL for none.
 * @param key The key.
 */
static void tell(plane_key_t *who, plane_key_t key)
{
    if (who != NULL) {
        *who = key;
    }
}

plane_err_t plane_set_servo(plane_t *p, plane_key_t key, const char *id,
                            plane_key_t *who)
{
    servo_id_t want = { 0 };
    tell(who, PLANE_K_NONE);
    const plane_err_t e = writable(p, key);
    if (e != PLANE_OK) {
        return e;
    }
    if (id == NULL) {
        return PLANE_ERR_ARG;
    }
    if (id[0] == '\0') {
        drop_servo(&p->pos[key]);
        return PLANE_OK;
    }
    if (!servo_id_parse(id, &want)) {
        return PLANE_ERR_SERVO;
    }
    if (strcmp(p->pos[key].servo, want.text) == 0) {
        return PLANE_OK;
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        if (strcmp(p->pos[k].servo, want.text) != 0) {
            continue;
        }
        if (shown(p, (plane_key_t)k)) {
            tell(who, (plane_key_t)k);
            return PLANE_ERR_SERVO_TAKEN;
        }
        drop_servo(&p->pos[k]);     /* at most one position has it */
    }
    drop_servo(&p->pos[key]);
    memcpy(p->pos[key].servo, want.text, sizeof(want.text));
    return PLANE_OK;
}

plane_err_t plane_set_port(plane_t *p, plane_key_t key, unsigned port,
                           plane_key_t *who)
{
    tell(who, PLANE_K_NONE);
    const plane_err_t e = writable(p, key);
    if (e != PLANE_OK) {
        return e;
    }
    if (port > plane_ports(p)) {
        return PLANE_ERR_PORT;
    }
    const plane_key_t owner = plane_port_owner(p, port);
    if (owner != PLANE_K_NONE && owner != key) {
        tell(who, owner);
        return PLANE_ERR_PORT_TAKEN;
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        if (p->pos[k].port == port) {    /* a hidden position's */
            p->pos[k].port = PLANE_PORT_NONE;
        }
    }
    p->pos[key].port = (uint8_t)port;
    return PLANE_OK;
}

plane_err_t plane_goals_check(const plane_goals_t *g)
{
    if (g == NULL) {
        return PLANE_ERR_ARG;
    }
    float deg[2];
    for (unsigned i = 0u; i < 2u; ++i) {
        if (g->throw_ddeg[i] < PLANE_THROW_MIN_DDEG
            || g->throw_ddeg[i] > PLANE_THROW_MAX_DDEG) {
            return PLANE_ERR_THROW;
        }
        deg[i] = (float)g->throw_ddeg[i] / 10.0f;
    }
    if (g->reserve_pct > SERVO_RAUTO_MARGIN_MAX) {
        return PLANE_ERR_RESERVE;
    }
    if (g->tol_ddeg < SERVO_RAUTO_TOL_MIN_DDEG
        || g->tol_ddeg > SERVO_RAUTO_TOL_MAX_DDEG) {
        return PLANE_ERR_TOLERANCE;
    }
    return servo_rauto_goals_ok(deg, g->tol_ddeg) ? PLANE_OK
                                                  : PLANE_ERR_THROW_SMALL;
}

plane_err_t plane_set_goals(plane_t *p, plane_key_t key,
                            const plane_goals_t *g)
{
    plane_err_t e = writable(p, key);
    if (e != PLANE_OK) {
        return e;
    }
    plane_pos_t *s = &p->pos[key];
    if (g == NULL) {
        s->own_goals = false;
        memset(&s->goals, 0, sizeof(s->goals));
        return PLANE_OK;
    }
    if (!has_hinge(k_pos[key].kind)) {
        return PLANE_ERR_NO_HINGE;
    }
    e = plane_goals_check(g);
    if (e == PLANE_OK) {
        s->own_goals = true;
        s->goals = *g;
    }
    return e;
}

bool plane_goals(const plane_t *p, plane_key_t key, plane_goals_t *g)
{
    if (!shown(p, key)) {
        return false;
    }
    const plane_pos_t *s = &p->pos[key];
    if (!s->own_goals && shown(p, k_pos[key].partner)) {
        s = &p->pos[k_pos[key].partner];
    }
    if (!s->own_goals) {
        return false;
    }
    if (g != NULL) {
        *g = s->goals;
    }
    return true;
}

plane_err_t plane_set_learned(plane_t *p, plane_key_t key,
                              const plane_learned_t *l)
{
    const plane_err_t e = writable(p, key);
    if (e != PLANE_OK) {
        return e;
    }
    plane_pos_t *s = &p->pos[key];
    if (l == NULL || !l->known) {
        memset(&s->learned, 0, sizeof(s->learned));
        return PLANE_OK;
    }
    if (!has_hinge(k_pos[key].kind)) {
        return PLANE_ERR_NO_HINGE;
    }
    if (l->axis > 1u || l->at_1000us > (uint8_t)PLANE_THROW_DOWN) {
        return PLANE_ERR_ARG;
    }
    if (s->servo[0] == '\0') {
        return PLANE_ERR_NO_SERVO;
    }
    s->learned = *l;
    return PLANE_OK;
}

/**
 * @brief The name of a batch's run as the bench spells it.
 * @param run The name, any case; "" for none.
 * @param out Receives it, "" for "".
 * @return false for a report, a run from SERVO and any other name.
 */
static bool run_name(const char *run, char out[SERVO_NAME_SIZE])
{
    servo_kind_t kind = SERVO_KIND_COUNT;
    bool report = false;
    if (run[0] == '\0') {
        out[0] = '\0';
        return true;
    }
    const int number = servo_run_parse(run, &kind, &report);
    if (number < 0 || report || kind == SERVO_KIND_RUN) {
        return false;
    }
    servo_run_name(out, SERVO_NAME_SIZE, kind, number, false);
    return true;
}

plane_err_t plane_set_result(plane_t *p, plane_key_t key, plane_state_t state,
                             const char *run)
{
    char name[SERVO_NAME_SIZE] = "";
    const plane_err_t e = writable(p, key);
    if (e != PLANE_OK) {
        return e;
    }
    if ((unsigned)state >= PLANE_STATE_COUNT) {
        return PLANE_ERR_ARG;
    }
    plane_pos_t *s = &p->pos[key];
    if (run != NULL && !run_name(run, name)) {
        return PLANE_ERR_RUN;
    }
    if (s->servo[0] == '\0'
        && (name[0] != '\0' || state == PLANE_PASSED
            || state == PLANE_FAILED)) {
        return PLANE_ERR_NO_SERVO;
    }
    s->state = (uint8_t)state;
    if (run != NULL) {
        memcpy(s->run, name, sizeof(name));
    }
    return PLANE_OK;
}
