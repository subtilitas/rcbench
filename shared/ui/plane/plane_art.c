/**
 * @file
 * @brief The drawing of a plane from above.  See plane_art.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_art.h"

#include <stddef.h>

#include "ui_theme.h"

/** @brief The drawing's middle, units: the axis it is mirrored about. */
#define MID (PLANE_ART_W / 2)

/** @brief A line of the right half: x is counted from the middle. */
typedef struct {
    int16_t x0;  /**< first end, from the middle */
    int16_t y0;  /**< first end                  */
    int16_t x1;  /**< second end, from the middle */
    int16_t y1;  /**< second end                 */
} stroke_t;

/** @brief A wing's or a tailplane's right half. */
typedef struct {
    int16_t root;     /**< the root's x from the middle   */
    int16_t tip;      /**< the tip's x from the middle    */
    int16_t root_le;  /**< the leading edge at the root   */
    int16_t root_te;  /**< the trailing edge at the root  */
    int16_t tip_le;   /**< the leading edge at the tip    */
    int16_t tip_te;   /**< the trailing edge at the tip   */
} wing_t;

/** @brief A glider's fuselage. */
static const stroke_t k_glider[] = {
    { 0, 6, 8, 26 },     { 8, 26, 13, 70 },   { 13, 70, 13, 200 },
    { 13, 200, 5, 270 }, { 5, 270, 4, 360 },
};
/** @brief An aerobatics plane's fuselage, its spinner and propeller. */
static const stroke_t k_aero[] = {
    { 0, 22, 8, 38 },     { 0, 38, 50, 38 },   { 8, 38, 20, 42 },
    { 20, 42, 23, 120 },  { 23, 120, 19, 230 }, { 19, 230, 7, 330 },
    { 7, 330, 5, 360 },
};
/** @brief A motor plane's fuselage, its spinner and propeller. */
static const stroke_t k_motor[] = {
    { 0, 24, 8, 38 },     { 0, 38, 44, 38 },   { 8, 38, 24, 48 },
    { 24, 48, 26, 190 },  { 26, 190, 8, 320 }, { 8, 320, 5, 360 },
};
/** @brief A flying wing's outline. */
static const stroke_t k_delta[] = {
    { 0, 14, 26, 36 },    { 26, 36, 286, 170 }, { 286, 170, 290, 220 },
    { 290, 220, 0, 236 },
};
/** @brief A helicopter's body and tail boom. */
static const stroke_t k_heli[] = {
    { 0, 34, 26, 48 },    { 26, 48, 42, 96 },   { 42, 96, 42, 190 },
    { 42, 190, 14, 252 }, { 14, 252, 7, 270 },  { 7, 270, 5, 366 },
    { 5, 366, 0, 366 },
};

/** @brief The wings, by plane_type_t; tip 0 for a type without. */
static const wing_t k_wing[PLANE_TYPE_COUNT] = {
    [PLANE_GLIDER] = { 13, 306, 118, 182, 138, 168 },
    [PLANE_AEROBATICS] = { 22, 284, 112, 194, 124, 182 },
    [PLANE_MOTOR] = { 25, 300, 114, 188, 114, 188 },
};
/** @brief The tailplane of a cross tail, and of a T tail drawn over the
 *         fuselage's end. */
static const wing_t k_tail[2] = {
    { 5, 104, 308, 352, 316, 352 }, { 0, 104, 324, 366, 332, 366 },
};
/** @brief A V tail's right surface. */
static const wing_t k_vtail = { 5, 92, 306, 340, 352, 380 };

/**
 * @brief A value on the line from (@p x0, @p y0) to (@p x1, @p y1).
 * @param x where, units
 * @param x0 the line's first end
 * @param y0 its value there
 * @param x1 the other end; equal to @p x0 gives @p y0
 * @param y1 its value there
 * @return the value at @p x, units
 */
static int on_line(int x, int x0, int y0, int x1, int y1)
{
    return (x1 == x0) ? y0 : y0 + (y1 - y0) * (x - x0) / (x1 - x0);
}

/**
 * @brief Count @p ask of the plane.
 * @param p the plane
 * @param ask which count
 * @return the count
 */
static int count_of(const plane_t *p, plane_ask_t ask)
{
    return p->count[ask];
}

/**
 * @brief Whether the plane has a V tail.
 * @param p the plane
 * @return false for a type that has no choice of tail
 */
static bool is_v(const plane_t *p)
{
    return plane_ask((plane_type_t)p->type, PLANE_ASK_TAIL, NULL)
           && count_of(p, PLANE_ASK_TAIL) == (int)PLANE_TAIL_V;
}

/**
 * @brief Whether it has a T tail.
 * @param p the plane
 * @return false for a type that has no choice of tail
 */
static bool is_t(const plane_t *p)
{
    return plane_ask((plane_type_t)p->type, PLANE_ASK_TAIL, NULL)
           && count_of(p, PLANE_ASK_TAIL) == (int)PLANE_TAIL_T;
}

/**
 * @brief Whether the type is drawn with a wing and a tail.
 * @param p the plane
 * @return false for a flying wing, a helicopter and servos on a table
 */
static bool winged(const plane_t *p)
{
    return p->type < PLANE_TYPE_COUNT && k_wing[p->type].tip != 0;
}

/**
 * @brief A label's box around @p cx from @p y, kept in the drawing.
 * @param s the spot; receives the box
 * @param cx the box's middle, units
 * @param y its top, units
 */
static void label_at(plane_spot_t *s, int cx, int y)
{
    int x = cx - PLANE_ART_LABEL_W / 2;
    x = (x < 0) ? 0 : x;
    x = (x > PLANE_ART_W - PLANE_ART_LABEL_W)
            ? PLANE_ART_W - PLANE_ART_LABEL_W : x;
    s->label = gfx_rect_make(x, y, PLANE_ART_LABEL_W, PLANE_ART_LABEL_H);
    s->align = (uint8_t)GFX_ALIGN_CENTER;
}

/**
 * @brief A label beside the dot, on the right or on the left of @p x.
 * @param s the spot, its dot placed; receives the box
 * @param x the box's edge beside the dot, units
 * @param right true for a label on the dot's right
 */
static void label_beside(plane_spot_t *s, int x, bool right)
{
    s->label = gfx_rect_make(right ? x : x - PLANE_ART_LABEL_W,
                             s->y - PLANE_ART_LABEL_H / 2, PLANE_ART_LABEL_W,
                             PLANE_ART_LABEL_H);
    s->align = (uint8_t)(right ? GFX_ALIGN_LEFT : GFX_ALIGN_RIGHT);
}

/** @brief The right wing's surfaces from the tip to the root. */
static const plane_key_t k_right[] = {
    PLANE_K_AILERON_R1, PLANE_K_AILERON_R2, PLANE_K_AIRBRAKE_R,
    PLANE_K_FLAP_R1, PLANE_K_FLAP_R2,
};

/**
 * @brief The counterpart on the right wing of a position of the wing.
 * @param key   The position.
 * @param right Receives whether it is the right one itself.
 * @return PLANE_K_NONE for none of the wing's.
 */
static plane_key_t right_of(plane_key_t key, bool *right)
{
    static const plane_key_t k_left[] = {
        PLANE_K_AILERON_L1, PLANE_K_AILERON_L2, PLANE_K_AIRBRAKE_L,
        PLANE_K_FLAP_L1, PLANE_K_FLAP_L2,
    };
    for (unsigned i = 0u; i < sizeof(k_right) / sizeof(k_right[0]); ++i) {
        if (key == k_right[i] || key == k_left[i]) {
            *right = key == k_right[i];
            return k_right[i];
        }
    }
    return PLANE_K_NONE;
}

/**
 * @brief A spot mirrored about the middle: its dot, its label and its surface.
 * @param s the spot
 */
static void mirror(plane_spot_t *s)
{
    s->x = (int16_t)(PLANE_ART_W - s->x);
    s->label.x = (int16_t)(PLANE_ART_W - s->label.x - s->label.w);
    if (s->align == (uint8_t)GFX_ALIGN_LEFT) {
        s->align = (uint8_t)GFX_ALIGN_RIGHT;
    } else if (s->align == (uint8_t)GFX_ALIGN_RIGHT) {
        s->align = (uint8_t)GFX_ALIGN_LEFT;
    }
    s->edge[0] = (int16_t)(PLANE_ART_W - s->edge[0]);
    s->edge[2] = (int16_t)(PLANE_ART_W - s->edge[2]);
}

/**
 * @brief A surface of the wing.  The wing is shared out evenly; the labels
 *        stand under the wing and above it in turn, the third of 5 a row
 *        lower.
 * @param p the plane
 * @param key the position
 * @param s receives the dot, the label and the surface
 * @return false for a position that is none of the wing's
 */
static bool wing_spot(const plane_t *p, plane_key_t key, plane_spot_t *s)
{
    bool right = false;
    const plane_key_t want = right_of(key, &right);
    if (want == PLANE_K_NONE || !winged(p)) {
        return false;
    }
    int n = 0, at = -1;
    for (unsigned i = 0u; i < sizeof(k_right) / sizeof(k_right[0]); ++i) {
        if (plane_pos(p, k_right[i]) != NULL) {
            at = (k_right[i] == want) ? n : at;
            ++n;
        }
    }
    if (at < 0) {
        return false;
    }
    const wing_t *w = &k_wing[p->type];
    const int from = w->root + 4, span = w->tip - 4 - from;
    const int out = w->tip - 4 - span * at / n;
    const int in = w->tip - 4 - span * (at + 1) / n;
    const int x = (out + in) / 2;
    const int le = on_line(x, w->root, w->root_le, w->tip, w->tip_le);
    const int te = on_line(x, w->root, w->root_te, w->tip, w->tip_te);
    s->x = (int16_t)(MID + x);
    s->y = (int16_t)((le + te) / 2);
    s->surface = true;
    s->edge[0] = (int16_t)(MID + in + 4);
    s->edge[2] = (int16_t)(MID + out - 4);
    if (want == PLANE_K_AIRBRAKE_R) {   /* on the wing, before the middle */
        s->edge[1] = (int16_t)(le + 10);
        s->edge[3] = s->edge[1];
    } else {
        s->edge[1] = (int16_t)on_line(in + 4, w->root, w->root_te, w->tip,
                                      w->tip_te);
        s->edge[3] = (int16_t)on_line(out - 4, w->root, w->root_te, w->tip,
                                      w->tip_te);
    }
    const bool above = n > 2 && (at == 1 || (n > 3 && at == n - 1));
    const bool low = n == 5 && at == 2;
    const int under = w->root_te + 10;
    /* On a short wing two labels above it are closer than a label is wide:
     * the inner one takes the row over the other. */
    const int over = (at == n - 1 && n > 3 && span * 2 / n < 160)
                         ? w->root_le - 28 - 26 : w->root_le - 28;
    label_at(s, MID + x, above ? over : low ? under + 26 : under);
    if (s->label.x < MID + w->root + 6) {   /* clear of the fuselage */
        s->label.x = (int16_t)(MID + w->root + 6);
        s->align = (uint8_t)GFX_ALIGN_LEFT;
    }
    if (!right) {
        mirror(s);
    }
    return true;
}

/**
 * @brief A surface of the tail.
 * @param p the plane
 * @param key the position
 * @param s receives the dot, the label and the surface
 * @return false for a position that is none of the tail's
 */
static bool tail_spot(const plane_t *p, plane_key_t key, plane_spot_t *s)
{
    const wing_t *w = is_v(p) ? &k_vtail : &k_tail[is_t(p) ? 1 : 0];
    const int mid_x = (w->root + w->tip) / 2 + 8;
    const int le = on_line(mid_x, w->root, w->root_le, w->tip, w->tip_le);
    const int te = on_line(mid_x, w->root, w->root_te, w->tip, w->tip_te);
    s->surface = true;
    switch (key) {
    case PLANE_K_VTAIL_L:
    case PLANE_K_VTAIL_R:
    case PLANE_K_ELEVATOR_1:
    case PLANE_K_ELEVATOR_2: {
        const bool one = key == PLANE_K_ELEVATOR_1
                         && plane_pos(p, PLANE_K_ELEVATOR_2) == NULL;
        s->x = (int16_t)(MID + mid_x);
        s->y = (int16_t)((le + te) / 2);
        s->edge[0] = (int16_t)(MID + w->root + 3);
        s->edge[1] = (int16_t)on_line(w->root + 3, w->root, w->root_te,
                                      w->tip, w->tip_te);
        s->edge[2] = (int16_t)(MID + w->tip - 3);
        s->edge[3] = w->tip_te;
        label_beside(s, MID + w->tip + 10, true);
        if (one || key == PLANE_K_VTAIL_L
            || (key == PLANE_K_ELEVATOR_1)) {
            mirror(s);
        }
        if (one) {              /* one servo moves both halves */
            s->edge[2] = (int16_t)(MID + w->tip - 3);
            s->edge[0] = (int16_t)(MID - w->tip + 3);
            s->edge[1] = w->tip_te;
        }
        return true;
    }
    case PLANE_K_RUDDER_1:
    case PLANE_K_RUDDER_2: {
        const bool two = plane_pos(p, PLANE_K_RUDDER_2) != NULL;
        const int off = two ? 30 : 0;
        s->x = (int16_t)(MID + off);
        s->y = 392;
        s->edge[0] = s->x;
        s->edge[2] = s->x;
        s->edge[1] = (int16_t)(is_t(p) ? 368 : 354);
        s->edge[3] = 418;
        label_beside(s, s->x + PLANE_ART_DOT + 8, true);
        if (two && key == PLANE_K_RUDDER_1) {
            mirror(s);
        }
        return true;
    }
    default:
        return false;
    }
}

/**
 * @brief A surface of a flying wing.
 * @param p the plane
 * @param key the position
 * @param s receives the dot, the label and the surface
 * @return false for a position a flying wing does not have
 */
static bool delta_spot(const plane_t *p, plane_key_t key, plane_spot_t *s)
{
    const bool two = count_of(p, PLANE_ASK_ELEVONS) == 2;
    s->surface = true;
    int in = 0, out = 0;
    bool right = false;
    switch (key) {
    case PLANE_K_ELEVON_R1:
    case PLANE_K_ELEVON_L1:
        in = two ? 170 : 90;
        out = 282;
        right = key == PLANE_K_ELEVON_R1;
        break;
    case PLANE_K_ELEVON_R2:
    case PLANE_K_ELEVON_L2:
        in = 50;
        out = 162;
        right = key == PLANE_K_ELEVON_R2;
        break;
    case PLANE_K_RUDDER_1:
    case PLANE_K_RUDDER_2: {
        const bool pair = plane_pos(p, PLANE_K_RUDDER_2) != NULL;
        s->x = (int16_t)(MID + (pair ? 60 : 0));
        s->y = 286;
        s->edge[0] = s->x;
        s->edge[2] = s->x;
        s->edge[1] = 236;
        s->edge[3] = 324;
        label_at(s, s->x + (pair ? 10 : 0), 330);
        if (pair && key == PLANE_K_RUDDER_1) {
            mirror(s);
        }
        return true;
    }
    default:
        return false;
    }
    const int x = (in + out) / 2;
    s->x = (int16_t)(MID + x);
    s->y = 194;
    s->edge[0] = (int16_t)(MID + in);
    s->edge[1] = (int16_t)on_line(in, 0, 236, 290, 220);
    s->edge[2] = (int16_t)(MID + out);
    s->edge[3] = (int16_t)on_line(out, 0, 236, 290, 220);
    /* The inner one's label is on the wing, over the dot. */
    label_at(s, s->x, (two && in == 50) ? 144 : 242);
    if (!right) {
        mirror(s);
    }
    return true;
}

/**
 * @brief A helicopter's servo: the swash plate's round the mast, the
 *         tail's at the boom's end.
 * @param p the plane
 * @param key the position
 * @param s receives the dot and the label
 * @return false for a position a helicopter does not have
 */
static bool heli_spot(const plane_t *p, plane_key_t key, plane_spot_t *s)
{
    static const int16_t k_three[3][2] = { { -44, 96 }, { 44, 96 },
                                           { 0, 192 } };
    static const int16_t k_four[4][2] = { { 0, 78 }, { 58, 142 },
                                          { 0, 206 }, { -58, 142 } };
    if (key == PLANE_K_TAIL_ROTOR) {
        s->x = MID;
        s->y = 380;
        label_beside(s, MID + PLANE_ART_DOT + 8, true);
        return true;
    }
    if (key < PLANE_K_SWASH_1 || key > PLANE_K_SWASH_4) {
        return false;
    }
    const int i = (int)key - (int)PLANE_K_SWASH_1;
    const bool four = count_of(p, PLANE_ASK_SWASH) == 4;
    const int16_t *at = four ? k_four[i] : k_three[i];
    s->x = (int16_t)(MID + at[0]);
    s->y = at[1];
    const int side = (at[0] < 0 ? -at[0] : at[0]) 
                     + PLANE_ART_DOT + ((at[0] == 0) ? 26 : 8);
    if (at[0] < 0) {
        label_beside(s, MID - side, false);
    } else {
        label_beside(s, MID + side, true);
    }
    return true;
}

/**
 * @brief A servo on the table: 1 to 4 in a row.
 * @param p the plane
 * @param key the position
 * @param s receives the dot and the label
 * @return false for a position that is none of the 4
 */
static bool table_spot(const plane_t *p, plane_key_t key, plane_spot_t *s)
{
    if (key < PLANE_K_SERVO_1 || key > PLANE_K_SERVO_4) {
        return false;
    }
    const int n = count_of(p, PLANE_ASK_SERVOS);
    const int i = (int)key - (int)PLANE_K_SERVO_1;
    s->x = (int16_t)(MID + (2 * i - (n - 1)) * 74);
    s->y = 190;
    label_at(s, s->x, 260);
    return true;
}

/**
 * @brief A servo without a surface: the lower corners, 2 a side.
 * @param key the position
 * @param s receives the dot and the label
 * @return false for a position that is none of the 4
 */
static bool other_spot(plane_key_t key, plane_spot_t *s)
{
    if (key < PLANE_K_OTHER_1 || key > PLANE_K_OTHER_4) {
        return false;
    }
    const int i = (int)key - (int)PLANE_K_OTHER_1;
    s->x = (int16_t)((i < 2) ? 45 : PLANE_ART_W - 45);
    s->y = (int16_t)((i % 2 == 0) ? 296 : 372);
    s->label = gfx_rect_make(s->x - 45, s->y + PLANE_ART_DOT + 2, 90,
                             PLANE_ART_LABEL_H);
    s->align = (uint8_t)GFX_ALIGN_CENTER;
    return true;
}

bool plane_art_spot(const plane_t *p, plane_key_t key, plane_spot_t *out)
{
    if (p == NULL || out == NULL || plane_pos(p, key) == NULL) {
        return false;
    }
    plane_spot_t s = { .surface = false };
    bool have = other_spot(key, &s);
    if (!have && p->type == (uint8_t)PLANE_DELTA) {
        have = delta_spot(p, key, &s);
    } else if (!have && p->type == (uint8_t)PLANE_HELICOPTER) {
        have = heli_spot(p, key, &s);
    } else if (!have && p->type == (uint8_t)PLANE_SERVOS) {
        have = table_spot(p, key, &s);
    } else if (!have) {
        have = wing_spot(p, key, &s) || tail_spot(p, key, &s);
    }
    if (have) {
        *out = s;
    }
    return have;
}

/* =============================================================== drawing */

/**
 * @brief The drawing's scale in a box: units to px as num / den.
 * @param box the box, px
 * @param num receives the numerator: the side that decides, px
 * @param den receives the denominator: that side, units
 */
static void scale_of(gfx_rect_t box, int *num, int *den)
{
    if ((int)box.w * PLANE_ART_H <= (int)box.h * PLANE_ART_W) {
        *num = box.w;
        *den = PLANE_ART_W;
    } else {
        *num = box.h;
        *den = PLANE_ART_H;
    }
}

void plane_art_map(gfx_rect_t box, int *x, int *y)
{
    int num = 0, den = 1;
    scale_of(box, &num, &den);
    *x = box.x + box.w / 2 + (*x - MID) * num / den;
    *y = box.y + box.h / 2 + (*y - PLANE_ART_H / 2) * num / den;
}

/**
 * @brief A line of the drawing.
 * @param c the canvas
 * @param box the drawing's box, body pixels
 * @param e its ends, units: x0, y0, x1, y1
 * @param thick its width, px
 * @param ink its colour
 */
static void line(gfx_canvas_t *c, gfx_rect_t box, const int16_t e[4],
                 int thick, gfx_color_t ink)
{
    int x0 = e[0], y0 = e[1], x1 = e[2], y1 = e[3];
    plane_art_map(box, &x0, &y0);
    plane_art_map(box, &x1, &y1);
    gfx_capsule_aa(c, x0, y0, x1, y1, thick, ink);
}

/**
 * @brief A line of the right half and its mirror image.
 * @param c the canvas
 * @param box the drawing's box, body pixels
 * @param s the line, x from the middle
 * @param ink its colour
 */
static void both(gfx_canvas_t *c, gfx_rect_t box, stroke_t s, gfx_color_t ink)
{
    const int16_t r[4] = { (int16_t)(MID + s.x0), s.y0, (int16_t)(MID + s.x1),
                           s.y1 };
    const int16_t l[4] = { (int16_t)(MID - s.x0), s.y0, (int16_t)(MID - s.x1),
                           s.y1 };
    line(c, box, r, 2, ink);
    line(c, box, l, 2, ink);
}

/**
 * @brief A wing's outline, both halves.
 * @param c the canvas
 * @param box the drawing's box, body pixels
 * @param w the right half
 * @param ink its colour
 */
static void wing(gfx_canvas_t *c, gfx_rect_t box, const wing_t *w,
                 gfx_color_t ink)
{
    both(c, box, (stroke_t){ w->root, w->root_le, w->tip, w->tip_le }, ink);
    both(c, box, (stroke_t){ w->tip, w->tip_le, w->tip, w->tip_te }, ink);
    both(c, box, (stroke_t){ w->root, w->root_te, w->tip, w->tip_te }, ink);
}

/**
 * @brief The servos on the table: a case and its two lugs each.
 * @param c the canvas
 * @param p the plane
 * @param box the drawing's box, body pixels
 * @param ink their colour
 */
static void table(gfx_canvas_t *c, const plane_t *p, gfx_rect_t box,
                  gfx_color_t ink)
{
    for (int k = (int)PLANE_K_SERVO_1; k <= (int)PLANE_K_SERVO_4; ++k) {
        plane_spot_t s;
        if (!plane_art_spot(p, (plane_key_t)k, &s)) {
            continue;
        }
        const int16_t x0 = (int16_t)(s.x - 32), x1 = (int16_t)(s.x + 32);
        const int16_t e[6][4] = {
            { x0, 150, x1, 150 }, { x1, 150, x1, 244 }, { x1, 244, x0, 244 },
            { x0, 244, x0, 150 }, { (int16_t)(x0 - 10), 170, x0, 170 },
            { x1, 170, (int16_t)(x1 + 10), 170 },
        };
        for (int i = 0; i < 6; ++i) {
            line(c, box, e[i], 2, ink);
        }
    }
}

/**
 * @brief A table of strokes, both halves.
 * @param c the canvas
 * @param box the drawing's box, body pixels
 * @param s the lines of the right half
 * @param n how many
 * @param ink their colour
 */
static void strokes(gfx_canvas_t *c, gfx_rect_t box, const stroke_t *s,
                    size_t n, gfx_color_t ink)
{
    for (size_t i = 0u; i < n; ++i) {
        both(c, box, s[i], ink);
    }
}

/** @brief How many entries a table has. */
#define COUNT(t) (sizeof(t) / sizeof((t)[0]))

/**
 * @brief The outline of the plane's type.
 * @param c the canvas
 * @param p the plane
 * @param box the drawing's box, body pixels
 * @param ink its colour
 */
static void outline(gfx_canvas_t *c, const plane_t *p, gfx_rect_t box,
                    gfx_color_t ink)
{
    switch ((plane_type_t)p->type) {
    case PLANE_GLIDER:
        strokes(c, box, k_glider, COUNT(k_glider), ink);
        break;
    case PLANE_AEROBATICS:
        strokes(c, box, k_aero, COUNT(k_aero), ink);
        break;
    case PLANE_MOTOR:
        strokes(c, box, k_motor, COUNT(k_motor), ink);
        break;
    case PLANE_DELTA:
        strokes(c, box, k_delta, COUNT(k_delta), ink);
        return;
    case PLANE_HELICOPTER: {
        strokes(c, box, k_heli, COUNT(k_heli), ink);
        int x = MID, y = 142, num = 0, den = 1;
        plane_art_map(box, &x, &y);
        scale_of(box, &num, &den);
        gfx_draw_circle(c, x, y, 132 * num / den, UI_GRID_STRONG);
        return;
    }
    case PLANE_SERVOS:
    default:
        table(c, p, box, ink);
        return;
    }
    wing(c, box, &k_wing[p->type], ink);
    if (is_v(p)) {
        wing(c, box, &k_vtail, ink);
    } else {
        wing(c, box, &k_tail[is_t(p) ? 1 : 0], ink);
    }
}

void plane_art_draw(gfx_canvas_t *c, const plane_t *p, gfx_rect_t box,
                    plane_key_t chosen)
{
    if (c == NULL || p == NULL || gfx_rect_empty(box)) {
        return;
    }
    outline(c, p, box, UI_ACCENT);
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        plane_spot_t s;
        if (keys[i] != chosen && plane_art_spot(p, keys[i], &s) && s.surface) {
            line(c, box, s.edge, (box.w >= 400) ? 5 : 3, UI_TEXT);
        }
    }
    plane_spot_t s;
    if (plane_art_spot(p, chosen, &s) && s.surface) {
        line(c, box, s.edge, (box.w >= 400) ? 7 : 4, UI_ACCENT);
    }
}
