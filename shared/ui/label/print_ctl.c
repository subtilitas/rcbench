/**
 * @file
 * @brief The label printer's controller (print_ctl.h), the `blec`
 *        task's.  The frame task's requests and view are print_req.c's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "print_ctl.h"
#include "print_ctl_test.h"

#include <stdio.h>
#include <string.h>

_Static_assert(PRINT_BLE_OWNER < BLEU_OWNER_MAX, "the owner fits a token");
_Static_assert(PRN_CMD_MAX <= BLEU_WRITE_EXT_MAX,
               "a command fits a long write");
_Static_assert(PRINT_NAME_SIZE >= BLEU_ADDR_TEXT_MAX,
               "the view's printer holds an address text");

/** @brief The heap block's start: the encoder and the layout's result;
 *         the bitmap, one page and the stream follow. */
typedef struct {
    lzlit_t      z;    /**< the encoder */
    label_info_t info; /**< the layout's result */
} print_head_t;

/**
 * @brief Round up to 8 bytes.
 * @param n Bytes.
 * @return n rounded up.
 */
static size_t align8(size_t n)
{
    return (n + 7u) & ~(size_t)7u;
}

/**
 * @brief Copy a text into a field, cut to fit.
 * @param dst The field.
 * @param n   Its size.
 * @param src The text; NULL is "".
 */
static void copy_text(char *dst, size_t n, const char *src)
{
    if (src == NULL) {
        src = "";
    }
    size_t k = strlen(src);
    if (k >= n) {
        k = n - 1u;
    }
    memcpy(dst, src, k);
    dst[k] = '\0';
}

/**
 * @brief Whether a phase is a request in work.
 * @param phase print_phase_t.
 * @return true from CONNECTING to CHECKING.
 */
static bool in_work(uint8_t phase)
{
    return phase >= PRINT_CONNECTING && phase <= PRINT_CHECKING;
}

/**
 * @brief Ask the central for the link, hurried; it connects once the
 *        radio is synced.  A central that waits out a retry gap (a printer
 *        that was off during the linger: up to BLEU_BACKOFF_MAX_MS) is
 *        bound again, which drops the gap and the backoff: the request's
 *        connect goes at once.  A connect under way is left to run.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void link_on(print_ctl_t *c, uint32_t now_ms)
{
    bleu_addr_t a;
    if (!bleu_addr_parse(c->addr, &a)) {
        return;
    }
    bleu_bind(&c->b, &a, now_ms);
    bleu_hurry(&c->b);
    c->on = true;
    bleu_enable(&c->b, c->radio == IMU_RADIO_READY, now_ms);
}

/**
 * @brief End the link and the connects.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void link_off(print_ctl_t *c, uint32_t now_ms)
{
    if (c->on) {
        bleu_enable(&c->b, false, now_ms);
        c->on = false;
    }
}

/**
 * @brief Hand the block back and forget its parts.
 * @param c The controller.
 */
static void drop_block(print_ctl_t *c)
{
    if (c->blk != NULL) {
        c->blk_free = c->blk;
    }
    c->blk = NULL;
    c->blk_want = 0u;
    c->z = NULL;
    c->info = NULL;
    c->buf = NULL;
    c->stream = NULL;
    memset(&c->bmp, 0, sizeof(c->bmp));
}

/**
 * @brief End the request.
 * @param c      The controller.
 * @param err    print_err_t; PRINT_OK is DONE.
 * @param now_ms The clock, ms.
 */
static void finish(print_ctl_t *c, uint8_t err, uint32_t now_ms)
{
    const bool linking = c->phase == PRINT_CONNECTING;
    c->phase = (err == PRINT_OK) ? PRINT_DONE : PRINT_FAILED;
    c->err = err;
    c->job_on = false;
    c->t_quiet = now_ms;
    drop_block(c);
    /* A link that never took a job is not kept: an abort while it was
     * being made ends the connect too. */
    if (err == PRINT_ERR_NOT_FOUND || err == PRINT_ERR_RADIO
        || err == PRINT_ERR_NO_LINK || err == PRINT_ERR_NOT_PRINTER || err == PRINT_ERR_MTU
        || err == PRINT_ERR_UPDATE
        || (err == PRINT_ERR_ABORTED && linking)) {
        link_off(c, now_ms);
    }
    ++c->rev;
}

/**
 * @brief Set the phase.
 * @param c     The controller.
 * @param phase print_phase_t.
 */
static void to_phase(print_ctl_t *c, uint8_t phase)
{
    if (c->phase != phase) {
        c->phase = phase;
        ++c->rev;
    }
}

/**
 * @brief The request's error for a job's.
 * @param e        prn_err_t.
 * @param counted  The counter was read three times after a link drop
 *                 and stayed: not printed.  Without it a link error
 *                 gives no verdict.
 * @return print_err_t.
 */
static uint8_t err_of_job(uint8_t e, bool counted)
{
    switch (e) {
    case PRN_OK:
    case PRN_SENT:           return PRINT_OK;
    case PRN_COVER:          return PRINT_ERR_COVER;
    case PRN_NO_LABEL:       return PRINT_ERR_NO_LABEL;
    case PRN_LABEL:          return PRINT_ERR_LABEL;
    case PRN_BATTERY:        return PRINT_ERR_BATTERY;
    case PRN_HOT:            return PRINT_ERR_HOT;
    case PRN_BUSY:           return PRINT_ERR_BUSY;
    case PRN_WRITE:          return PRINT_ERR_WRITE;
    case PRN_LINK:
        return counted ? PRINT_ERR_LINK_NOT_PRINTED : PRINT_ERR_LINK;
    case PRN_NOT_PRINTED:    return PRINT_ERR_NOT_PRINTED;
    case PRN_ROLL:           return PRINT_ERR_ROLL;
    case PRN_SMALL:          return PRINT_ERR_SMALL;
    case PRN_LARGE:          return PRINT_ERR_LARGE;
    case PRN_ABORTED:        return PRINT_ERR_ABORTED;
    case PRN_MEMORY:         return PRINT_ERR_MEMORY;
    case PRN_ENGINE:         return PRINT_ERR_ENGINE;
    case PRN_SILENT:
    default:                 return PRINT_ERR_SILENT;
    }
}

/**
 * @brief The request's error for a layout's.
 * @param e label_err_t.
 * @return print_err_t.
 */
static uint8_t err_of_label(label_err_t e)
{
    switch (e) {
    case LABEL_NO_LABEL:  return PRINT_ERR_NO_LABEL;
    case LABEL_TOO_LARGE: return PRINT_ERR_LARGE;
    case LABEL_MEMORY:    return PRINT_ERR_MEMORY;
    case LABEL_TOO_SMALL:
    case LABEL_QR:
    default:              return PRINT_ERR_SMALL;
    }
}

/**
 * @brief Make the spec in c->spec the driver: its profile, its geometry,
 *        the central set up with them, its scan listing what the file's
 *        `match` lines take.
 * @param c The controller.
 * @return false, and no valid file held, for a spec the checks refuse.
 */
static bool spec_take(print_ctl_t *c)
{
    c->spec_ok = prn_spec_check(&c->spec) == 0u
                 && prn_profile_of(&c->spec, &c->prof)
                 && bleu_setup(&c->b, &c->prof.p, PRINT_BLE_OWNER);
    print_geom_of(&c->spec, &c->geom);
    c->specs[0] = &c->spec;
    c->files.spec = c->specs;
    c->files.n = 1u;
    bleu_set_match(&c->b, c->spec_ok ? prn_ble_match : NULL, &c->files);
    return c->spec_ok;
}

void print_ctl_init(print_ctl_t *c, const char *version)
{
    if (c == NULL) {
        return;
    }
    memset(c, 0, sizeof(*c));
    bleu_init(&c->b);
    prn_perr_t err;
    if (print_builtin_spec(PRINT_BUILTIN_T50M, &c->spec, &err)) {
        (void)spec_take(c);
    }
    copy_text(c->version, sizeof(c->version), version);
    c->left = -1;
}

bool print_ctl_driver(print_ctl_t *c, const prn_spec_t *s, uint32_t now_ms)
{
    if (c == NULL || s == NULL || in_work(c->phase) || c->scan_due
        || c->scan_on || prn_spec_check(s) != 0u) {
        return false;
    }
    prn_ble_profile_t prof;
    if (!prn_profile_of(s, &prof)) {
        return false;
    }
    /* The link was made with the old profile: it ends, and the central is
     * set up anew while it is off. */
    link_off(c, now_ms);
    bleu_bind(&c->b, NULL, now_ms);
    c->spec = *s;
    if (!spec_take(c)) {
        return false;
    }
    c->roll_known = false;
    c->left = -1;
    ++c->rev;
    return true;
}

void print_ctl_drv_wait(print_ctl_t *c, bool wait)
{
    if (c != NULL) {
        c->drv_wait = wait;
    }
}

bool print_ctl_no_driver(print_ctl_t *c, uint32_t now_ms)
{
    if (c == NULL || in_work(c->phase) || c->scan_due || c->scan_on) {
        return false;
    }
    link_off(c, now_ms);
    bleu_bind(&c->b, NULL, now_ms);
    c->spec_ok = false;
    c->roll_known = false;
    c->left = -1;
    ++c->rev;
    return true;
}

void print_ctl_index(print_ctl_t *c, const prn_index_t *x)
{
    if (c != NULL) {
        c->index = x;
        ++c->rev;
    }
}

/**
 * @brief The file's roll the pick names: of its width and height, else
 *        the first.
 * @param c The controller.
 * @return Its index in the spec's rolls.
 */
static uint8_t roll_pick(const print_ctl_t *c)
{
    for (uint8_t i = 0u; i < c->spec.nroll && i < PRN_ROLLS; ++i) {
        if (c->spec.roll[i].w == c->roll_w && c->spec.roll[i].h == c->roll_h) {
            return i;
        }
    }
    return 0u;
}

void print_ctl_roll(print_ctl_t *c, uint8_t w_mm, uint8_t h_mm)
{
    if (c == NULL || (c->roll_w == w_mm && c->roll_h == h_mm)) {
        return;
    }
    c->roll_w = w_mm;
    c->roll_h = h_mm;
    if (c->spec_ok && c->spec.roll_fixed) {
        /* The roll read was the last pick's: the next job states it. */
        c->roll_known = false;
        memset(&c->roll, 0, sizeof(c->roll));
    }
    ++c->rev;
}

const bleu_profile_t *print_ctl_profile(const print_ctl_t *c)
{
    return (c != NULL && c->spec_ok) ? &c->prof.p : NULL;
}

void print_ctl_bind(print_ctl_t *c, const char *addr, const char *name,
                    uint32_t now_ms)
{
    bleu_addr_t a;
    /* A printer's address is public: a random one binds nothing.  The
     * address is kept as bleu_addr_format() writes it, so a bind of the
     * bound printer in other letters is the same address. */
    const bool ok = addr != NULL && bleu_addr_parse(addr, &a)
                    && a.type == BLEU_ADDR_PUBLIC;
    char text[BLEU_ADDR_TEXT_MAX] = "";
    if (ok) {
        (void)bleu_addr_format(&a, true, text, sizeof(text));
    }
    if (strcmp(text, c->addr) == 0 && strcmp(name != NULL ? name : "",
                                             c->name) == 0) {
        return;
    }
    const bool moved = strcmp(text, c->addr) != 0;
    copy_text(c->addr, sizeof(c->addr), text);
    copy_text(c->name, sizeof(c->name), name);
    c->bound = ok;
    ++c->rev;
    if (!moved) {
        return;
    }
    /* Another printer: its roll is not known, also while a job for the
     * old one runs; that job's end leaves them so (job_end()). */
    c->roll_known = false;
    c->left = -1;
    if (!in_work(c->phase)) {
        link_off(c, now_ms);
        bleu_bind(&c->b, NULL, now_ms);
        /* The last request was the old printer's: State reads IDLE. */
        c->phase = PRINT_IDLE;
        c->err = PRINT_OK;
        c->req.kind = PRINT_REQ_NONE;
    }
}

void print_ctl_radio(print_ctl_t *c, imu_radio_t radio, uint32_t now_ms)
{
    if (c->radio == radio) {
        return;
    }
    c->radio = radio;
    if (c->on) {
        bleu_enable(&c->b, radio == IMU_RADIO_READY, now_ms);
    }
}

/**
 * @brief End the scan: its list stays in the central.  A central the scan
 *        switched on with no link up goes off.
 * @param c      The controller.
 * @param cut    The bench ARMED stopped it.
 * @param now_ms The clock, ms.
 */
static void scan_end(print_ctl_t *c, bool cut, uint32_t now_ms)
{
    if (c->scan_on && c->b.scanning) {
        bleu_scan_stop(&c->b, now_ms);
    }
    c->scan_due = false;
    c->scan_on = false;
    c->scan_done = true;
    c->scan_cut = cut;
    if (!in_work(c->phase) && !bleu_link_up(&c->b)) {
        link_off(c, now_ms);
    }
    ++c->rev;
}

/**
 * @brief Start the scan that waits: the central on and unbound, so no
 *        connect follows the scan.  A lingering link ends first: a linked
 *        printer does not advertise, and the scan would miss the bound
 *        one.  The central holds the scan until the disconnect settles
 *        (BLEU_SETTLE_MS at most); its BLEU_SCAN_MS run from then.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void scan_go(print_ctl_t *c, uint32_t now_ms)
{
    c->scan_due = false;
    link_off(c, now_ms);
    bleu_bind(&c->b, NULL, now_ms);
    c->on = true;
    bleu_enable(&c->b, true, now_ms);
    if (c->index != NULL) {
        bleu_set_match(&c->b, prn_index_match, (void *)c->index);
    } else {
        bleu_set_match(&c->b, c->spec_ok ? prn_ble_match : NULL, &c->files);
    }
    c->scan_on = bleu_scan(&c->b, now_ms);
    if (!c->scan_on) {
        ++c->scan_refused;
        scan_end(c, false, now_ms);
        c->scan_done = false;
    }
    ++c->rev;
}

/**
 * @brief A scan request: refused while a job or a scan runs, while ARMED
 *        and while an update runs; else it starts, or waits for Bluetooth.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return false when refused.
 */
static bool scan_ask(print_ctl_t *c, uint32_t now_ms)
{
    if (in_work(c->phase) || c->held_on || c->scan_due || c->scan_on
        || c->armed || c->update || c->radio == IMU_RADIO_NO_LINK) {
        ++c->scan_refused;
        ++c->rev;
        return false;
    }
    c->scan_done = false;
    c->scan_cut = false;
    c->scan_due = true;
    c->t_scan = now_ms;
    ++c->rev;
    if (c->radio == IMU_RADIO_READY) {
        scan_go(c, now_ms);
    }
    return true;
}

/**
 * @brief The scan's course each poll: its start once Bluetooth is ready,
 *        its give-up PRINT_FIND_MS after the ask, its end.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void scan_follow(print_ctl_t *c, uint32_t now_ms)
{
    if (c->scan_due) {
        if (c->radio == IMU_RADIO_READY) {
            scan_go(c, now_ms);
        } else if (now_ms - c->t_scan >= PRINT_FIND_MS
                   || c->radio == IMU_RADIO_NO_LINK) {
            ++c->scan_refused;
            scan_end(c, false, now_ms);
            c->scan_done = false;
        }
    } else if (c->scan_on && !c->b.scanning) {
        scan_end(c, false, now_ms);
    }
}

void print_ctl_gate(print_ctl_t *c, bool armed, bool update,
                    uint32_t now_ms)
{
    if (c->update != update) {
        ++c->rev;
    }
    c->armed = armed;
    c->update = update;
    if (armed && (c->scan_due || c->scan_on)) {
        scan_end(c, true, now_ms);
    }
    if (update && !in_work(c->phase) && !c->scan_on) {
        link_off(c, now_ms);
    }
}

/**
 * @brief Start a QUERY job on the link that is up, after the MTU check.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void start_query(print_ctl_t *c, uint32_t now_ms)
{
    const uint16_t mtu = c->b.mtu >= 23u ? c->b.mtu : 23u;
    if (mtu < c->spec.mtu_min) {
        finish(c, PRINT_ERR_MTU, now_ms);
        return;
    }
    if (!prn_job_start(&c->job, &c->spec, PRN_JOB_QUERY, NULL, now_ms)) {
        finish(c, PRINT_ERR_NOT_PRINTER, now_ms);
        return;
    }
    c->job_on = true;
    c->wr_out = false;
    c->t_quiet = now_ms;
    to_phase(c, PRINT_READING);
}

bool print_ctl_request(print_ctl_t *c, const print_req_t *r,
                       uint32_t now_ms)
{
    if (c == NULL || r == NULL) {
        return false;
    }
    if (r->kind == PRINT_REQ_SCAN) {
        return scan_ask(c, now_ms);
    }
    if (r->kind == PRINT_REQ_ABORT) {
        if (c->held_on) {
            c->held_on = false;
            finish(c, PRINT_ERR_ABORTED, now_ms);
            return true;
        }
        if (!in_work(c->phase)) {
            return false;
        }
        if (c->job_on) {
            prn_job_abort(&c->job, now_ms);
        } else {
            finish(c, PRINT_ERR_ABORTED, now_ms);
        }
        return true;
    }
    if (in_work(c->phase) || c->held_on || r->kind < PRINT_REQ_LABEL
        || r->kind > PRINT_REQ_QUERY) {
        return false;
    }
    servo_id_t id;
    if (r->kind == PRINT_REQ_LABEL && !servo_id_parse(r->id, &id)) {
        return false;
    }
    if (c->scan_due || c->scan_on) {
        /* The label wins: the scan ends with the list it has. */
        scan_end(c, false, now_ms);
    }
    if (c->drv_wait) {
        /* The bound printer's driver is on its way: the request runs
         * with it (print_ctl_poll()). */
        c->held = *r;
        c->held_on = true;
        ++c->rev;
        return true;
    }
    c->req = *r;
    c->req.id[sizeof(c->req.id) - 1u] = '\0';
    c->req.dut[sizeof(c->req.dut) - 1u] = '\0';
    c->t_req = now_ms;
    ++c->jobs;
    c->relinked = false;
    c->seen_frame = 0u;
    bleu_addr_t a;
    if (c->on && (!bleu_addr_parse(c->addr, &a)
                  || !bleu_addr_eq(&a, &c->b.addr))) {
        /* Bound anew during the last job: the old link ends first. */
        link_off(c, now_ms);
    }
    c->phase = PRINT_CONNECTING;
    ++c->rev;
    if (!c->bound) {
        finish(c, PRINT_ERR_NO_PRINTER, now_ms);
    } else if (!c->spec_ok) {
        finish(c, PRINT_ERR_NO_FILE, now_ms);
    } else if (c->update) {
        finish(c, PRINT_ERR_UPDATE, now_ms);
    } else if (c->armed && r->kind != PRINT_REQ_QUERY) {
        finish(c, PRINT_ERR_ARMED, now_ms);
    } else if (c->radio == IMU_RADIO_NO_LINK
               || c->radio == IMU_RADIO_NO_SYNC) {
        finish(c, PRINT_ERR_RADIO, now_ms);
    } else if (bleu_link_up(&c->b)) {
        start_query(c, now_ms);
    } else {
        link_on(c, now_ms);
    }
    return true;
}

/**
 * @brief The link's state and the job's write, after the central moved:
 *        a drop goes to the job before the write's end, so the job waits
 *        for the link instead of ending on a refused write.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void follow(print_ctl_t *c, uint32_t now_ms)
{
    const bool up = bleu_link_up(&c->b);
    if (up != c->was_up) {
        c->was_up = up;
        ++c->rev;
        if (c->job_on) {
            c->wr_out = false;
            prn_job_link(&c->job, up, now_ms);
            if (!up) {
                /* The reconnect of section 4.3: once, hurried. */
                bleu_hurry(&c->b);
            }
        }
    }
    if (c->wr_out && c->b.wr != BLEU_WR_BUSY) {
        c->wr_out = false;
        if (c->job_on) {
            prn_job_written(&c->job, c->b.wr == BLEU_WR_OK, now_ms);
        }
    }
}

void print_ctl_event(print_ctl_t *c, const bleu_evt_t *e, uint32_t now_ms)
{
    if (c == NULL || e == NULL) {
        return;
    }
    const bool stream = bleu_event(&c->b, e, now_ms);
    follow(c, now_ms);
    if (stream) {
        c->t_quiet = now_ms;
        if (c->job_on) {
            prn_job_rx(&c->job, e->data, e->len, now_ms);
        }
    }
}

/**
 * @brief Hand a job's write to the central: a write request of up to
 *        BLEU_WRITE_MAX bytes as a command write, the CMD's properties
 *        deciding whether it is answered; a longer one as the long write
 *        with response; a write without response of any length as the
 *        long write without response.  A long write's bytes are kept for
 *        print_ctl_ext().
 * @param c      The controller.
 * @param d      The bytes.
 * @param n      Their count.
 * @param kind   prn_write_t.
 * @param now_ms The clock, ms.
 * @return true when the central took it.
 */
static bool send(print_ctl_t *c, const uint8_t *d, uint16_t n,
                 prn_write_t kind, uint32_t now_ms)
{
    if (kind == PRN_W_REQ && n <= BLEU_WRITE_MAX) {
        return bleu_send(&c->b, d, n, now_ms);
    }
    if (n > sizeof(c->frag)) {
        return false;
    }
    memcpy(c->frag, d, n);
    c->frag_n = n;
    return kind == PRN_W_NR ? bleu_send_ext_nr(&c->b, n, now_ms)
                            : bleu_send_ext(&c->b, n, now_ms);
}

bool print_ctl_step(print_ctl_t *c, uint32_t now_ms, bleu_act_t *out)
{
    if (c == NULL || out == NULL) {
        return false;
    }
    if (c->job_on && !c->wr_out && bleu_can_send(&c->b)) {
        const uint8_t *d = NULL;
        uint16_t n = 0u;
        prn_write_t kind = PRN_W_REQ;
        if (prn_job_tx(&c->job, now_ms, &d, &n, &kind)) {
            if (send(c, d, n, kind, now_ms)) {
                c->wr_out = true;
            } else {
                prn_job_written(&c->job, false, now_ms);
            }
        }
    }
    const bool any = bleu_step(&c->b, now_ms, out);
    follow(c, now_ms);
    return any;
}

const uint8_t *print_ctl_ext(const print_ctl_t *c, const bleu_act_t *a)
{
    if (c == NULL || a == NULL || a->h2 == 0u || a->h2 != c->frag_n) {
        return NULL;
    }
    return c->frag;
}

/**
 * @brief The roll as the layout takes it.
 * @param c The controller.
 * @return The roll.
 */
static label_roll_t roll_of(const print_ctl_t *c)
{
    const label_roll_t r = { .w_mm = c->roll.w_mm, .h_mm = c->roll.h_mm };
    return r;
}

/**
 * @brief The roll against the file's limits, as the printer's answers give
 *        it.
 * @param s The spec.
 * @param r The roll.
 * @return PRINT_OK, PRINT_ERR_NO_LABEL for a zero, PRINT_ERR_SMALL or
 *         PRINT_ERR_LARGE.
 */
static uint8_t roll_check(const prn_spec_t *s, const print_roll_t *r)
{
    if (r->w_mm == 0u || r->h_mm == 0u) {
        return PRINT_ERR_NO_LABEL;
    }
    if (r->w_mm < s->roll_lim[0] || r->h_mm < s->roll_lim[2]) {
        return PRINT_ERR_SMALL;
    }
    if (r->w_mm > s->roll_lim[1] || r->h_mm > s->roll_lim[3]) {
        return PRINT_ERR_LARGE;
    }
    return PRINT_OK;
}

/**
 * @brief After the QUERY: the roll's check, then the block asked for: the
 *        head, the bitmap, one page when the file has pages and the stream
 *        is compressed, and the stream's room.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void begin_build(print_ctl_t *c, uint32_t now_ms)
{
    const prn_spec_t *s = &c->spec;
    const uint8_t r = roll_check(s, &c->roll);
    if (r != PRINT_OK) {
        finish(c, r, now_ms);
        return;
    }
    const label_roll_t roll = roll_of(c);
    uint16_t lines = 0u;
    const label_err_t e = label_roll_check_geom(&c->geom, &roll, NULL, NULL,
                                                &lines);
    if (e != LABEL_OK) {
        finish(c, err_of_label(e), now_ms);
        return;
    }
    const size_t bmp = (size_t)lines * c->geom.line_bytes;
    c->bufs = (uint16_t)prn_page_count(s, lines);
    c->raw = c->bufs != 0u ? (uint32_t)c->bufs * s->page_size
                           : (uint32_t)bmp;
    const bool page = c->bufs != 0u && s->lzma;
    c->cap = s->lzma ? LZLIT_BOUND((size_t)c->raw)
                     : (c->bufs != 0u ? c->raw : 0u);
    c->blk_want = align8(sizeof(print_head_t)) + align8(bmp)
                  + (page ? s->page_size : 0u) + c->cap;
    if (c->blk_want > PRINT_BLOCK_MAX) {
        c->blk_want = 0u;
        finish(c, PRINT_ERR_LARGE, now_ms);
        return;
    }
    memset(&c->pctx, 0, sizeof(c->pctx));
    c->pctx.var[PRN_V_MLEAD] = s->mlead;
    c->pctx.var[PRN_V_MTRAIL] = s->mtrail;
    c->pctx.var[PRN_V_DENSITY] = s->density;
    c->pctx.var[PRN_V_LINE_BYTES] = s->line_bytes;
    c->pctx.var[PRN_V_HEAD_DOTS] = s->head_dots;
    c->pctx.var[PRN_V_ROLL_W] = c->roll.w_mm;
    c->pctx.var[PRN_V_ROLL_H] = c->roll.h_mm;
    c->pctx.var[PRN_V_ROLL_GAP] = c->roll.gap_mm;
    c->pctx.var[PRN_V_LAY_W] = c->roll.w_mm;
    c->pctx.var[PRN_V_LAY_H] = c->roll.h_mm;
    c->next = (uint16_t)(c->bufs + 1u);
    c->t_build = now_ms;
    to_phase(c, PRINT_BUILDING);
}

size_t print_ctl_block_want(const print_ctl_t *c)
{
    return (c != NULL && c->blk == NULL && c->phase == PRINT_BUILDING)
               ? c->blk_want : 0u;
}

void print_ctl_block_give(print_ctl_t *c, void *blk, uint32_t now_ms)
{
    if (c == NULL || c->phase != PRINT_BUILDING || c->blk != NULL) {
        if (c != NULL && blk != NULL) {
            c->blk_free = blk;
        }
        return;
    }
    if (blk == NULL) {
        finish(c, PRINT_ERR_MEMORY, now_ms);
        return;
    }
    const label_roll_t roll = roll_of(c);
    const size_t bmp = label_bmp_bytes_geom(&c->geom, &roll);
    const prn_spec_t *s = &c->spec;
    print_head_t *head = blk;
    c->blk = blk;
    c->z = &head->z;
    c->info = &head->info;
    uint8_t *p = c->blk + align8(sizeof(print_head_t));
    c->bmp.bits = p;
    c->bmp.cap = bmp;
    p += align8(bmp);
    c->buf = NULL;
    if (c->bufs != 0u && s->lzma) {
        c->buf = p;
        p += s->page_size;
    }
    /* Neither pages nor compression: the packed lines are the stream. */
    c->stream = c->cap != 0u ? p : c->bmp.bits;
}

void *print_ctl_block_back(print_ctl_t *c)
{
    if (c == NULL) {
        return NULL;
    }
    void *p = c->blk_free;
    c->blk_free = NULL;
    return p;
}

/**
 * @brief One step of the build: the layout, then one page filled and
 *        encoded (or filled into the stream), then the PRINT job.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void build_step(print_ctl_t *c, uint32_t now_ms)
{
    if (c->blk == NULL) {
        return;
    }
    const prn_spec_t *s = &c->spec;
    const label_roll_t roll = roll_of(c);
    if (c->next > c->bufs) {
        label_err_t e;
        if (c->req.kind == PRINT_REQ_TEST) {
            e = label_layout_test_geom(&c->geom, &roll, c->version, &c->bmp,
                                       c->info);
        } else {
            const label_text_t t = { .id = c->req.id, .dut = c->req.dut };
            e = label_layout_geom(&c->geom, &roll, &t, &c->bmp, c->info);
        }
        if (e != LABEL_OK) {
            finish(c, err_of_label(e), now_ms);
            return;
        }
        if (s->lzma) {
            lzlit_begin(c->z, c->stream, c->cap, c->raw);
        }
        c->next = 0u;
        return;
    }
    if (c->next < c->bufs) {
        uint8_t *page = s->lzma ? c->buf
                                : c->stream + (size_t)c->next * s->page_size;
        if (!prn_page_fill(s, &c->pctx, c->bmp.bits, c->bmp.lines, c->next,
                           page)) {
            finish(c, PRINT_ERR_SILENT, now_ms);
            return;
        }
        if (s->lzma) {
            lzlit_put(c->z, page, s->page_size);
        }
        ++c->next;
        return;
    }
    if (s->lzma) {
        if (c->bufs == 0u) {
            lzlit_put(c->z, c->bmp.bits, c->raw);
        }
        c->zlen = (uint32_t)lzlit_end(c->z);
        if (c->zlen != 0u) {
            /* the file's dictionary in header bytes 1 to 4 */
            for (unsigned i = 0u; i < 4u; ++i) {
                c->stream[1u + i] = (uint8_t)(s->lzma_dict >> (8u * i));
            }
        }
    } else {
        c->zlen = c->raw;
    }
    c->build_ms = now_ms - c->t_build;
    ++c->builds;
    if (!bleu_link_up(&c->b)) {
        finish(c, PRINT_ERR_LINK, now_ms);
        return;
    }
    const prn_stream_t z = {
        .data = c->stream, .len = c->zlen, .pages = c->bufs,
        .lines = c->bmp.lines, .w_mm = c->roll.w_mm, .h_mm = c->roll.h_mm,
    };
    if (c->zlen == 0u
        || !prn_job_start(&c->job, s, PRN_JOB_PRINT, &z, now_ms)) {
        finish(c, PRINT_ERR_MEMORY, now_ms);
        return;
    }
    c->job_on = true;
    c->wr_out = false;
    to_phase(c, PRINT_SENDING);
}

/**
 * @brief The roll the job's answers carried: 0 for each value none gave.
 * @param j The job.
 * @return The roll.
 */
static print_roll_t roll_read(const prn_job_t *j)
{
    uint64_t v[4] = { 0u, 0u, 0u, 0u };
    static const uint8_t k[4] = { PRN_F_ROLL_W, PRN_F_ROLL_H, PRN_F_ROLL_GAP,
                                  PRN_F_LEFT };
    for (unsigned i = 0u; i < 4u; ++i) {
        (void)prn_job_field(j, k[i], &v[i]);
    }
    const print_roll_t r = {
        .w_mm = (uint8_t)v[0], .h_mm = (uint8_t)v[1], .gap_mm = (uint8_t)v[2],
        .left = (uint32_t)v[3],
    };
    return r;
}

/**
 * @brief The phase a running PRINT job shows: PRINTING in the job's last
 *        step (on the T50M Pro the wait for the print's end), CHECKING
 *        in the verdict's reads.
 * @param c The controller.
 */
static void job_phase(print_ctl_t *c)
{
    const prn_job_t *j = &c->job;
    if (j->kind != PRN_JOB_PRINT) {
        return;
    }
    if (j->phase == PRN_PH_STEP && (unsigned)j->pos + 1u == c->spec.nprint) {
        to_phase(c, PRINT_PRINTING);
    } else if (j->phase == PRN_PH_VERDICT) {
        to_phase(c, PRINT_CHECKING);
    }
}

/**
 * @brief A job that ended: the QUERY's roll, the PRINT's verdict.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
static void job_end(print_ctl_t *c, uint32_t now_ms)
{
    c->job_on = false;
    c->wr_out = false;
    const prn_job_t *j = &c->job;
    print_roll_t last = roll_read(j);
    if (c->spec.roll_fixed && c->spec.nroll > 0u && j->err == PRN_OK) {
        /* The printer reports no roll: the operator's pick is it. */
        const prn_roll_t *r = &c->spec.roll[roll_pick(c)];
        last.w_mm = r->w;
        last.h_mm = r->h;
        last.gap_mm = r->gap;
    }
    /* The view shows the roll of the bound printer only: a bind of
     * another address during the job leaves it unknown. */
    bleu_addr_t a;
    const bool ours = c->b.bound && bleu_addr_parse(c->addr, &a)
                      && bleu_addr_eq(&a, &c->b.addr);
    /* A record read: a zeroed one (no label) leaves the roll unknown. */
    if (last.w_mm != 0u || last.h_mm != 0u || last.left != 0u) {
        c->roll = last;
        if (ours) {
            c->roll_known = true;
            uint64_t left = 0u;
            c->left = prn_job_field(j, PRN_F_LEFT, &left) ? (int32_t)left
                                                           : -1;
        }
    } else if (j->err == PRN_NO_LABEL && ours) {
        c->roll_known = false;
    }
    c->relinked = j->relinked;
    const uint8_t err = err_of_job(j->err, j->counted);
    if (err != PRINT_OK || j->kind == PRN_JOB_PRINT
        || c->req.kind == PRINT_REQ_QUERY) {
        finish(c, err, now_ms);
        return;
    }
    begin_build(c, now_ms);
}

void print_ctl_poll(print_ctl_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return;
    }
    c->t_now = now_ms;
    if (c->held_on && !c->drv_wait) {
        const print_req_t r = c->held;
        c->held_on = false;
        ++c->rev;
        (void)print_ctl_request(c, &r, now_ms);
    }
    follow(c, now_ms);
    scan_follow(c, now_ms);
    if (c->phase == PRINT_CONNECTING) {
        if (c->b.st == BLEU_ST_NOT_PEER) {
            finish(c, PRINT_ERR_NOT_PRINTER, now_ms);
        } else if (c->b.err == BLEU_ERR_CONNECT
                   && (c->b.err_status == BLEU_STATUS_CONN_LIMIT
                       || c->b.err_status == BLEU_STATUS_MEM_CAP)) {
            /* Every link the radio holds is taken: no wait for 10s. */
            finish(c, PRINT_ERR_NO_LINK, now_ms);
        } else if (bleu_link_up(&c->b)) {
            start_query(c, now_ms);
        } else if (now_ms - c->t_req >= PRINT_FIND_MS) {
            finish(c, c->radio == IMU_RADIO_READY ? PRINT_ERR_NOT_FOUND
                                                   : PRINT_ERR_RADIO,
                   now_ms);
        } else if (c->radio == IMU_RADIO_NO_LINK
                   || c->radio == IMU_RADIO_NO_SYNC) {
            finish(c, PRINT_ERR_RADIO, now_ms);
        }
    }
    if (c->job_on) {
        prn_job_tick(&c->job, now_ms);
        if ((uint16_t)c->job.frame != c->seen_frame) {
            c->seen_frame = (uint16_t)c->job.frame;
            ++c->rev;
        }
        job_phase(c);
        if (prn_job_ended(&c->job)) {
            job_end(c, now_ms);
        }
    } else if (c->phase == PRINT_BUILDING) {
        build_step(c, now_ms);
    }
    /* The linger's end, or a device update that wants the spare link. */
    if (!in_work(c->phase) && c->on && !c->scan_on
        && (c->update || now_ms - c->t_quiet >= PRINT_LINGER_MS)) {
        link_off(c, now_ms);
    }
}

bool print_ctl_busy(const print_ctl_t *c)
{
    return c != NULL && (in_work(c->phase) || c->held_on || c->scan_due
                         || c->scan_on);
}

void print_ctl_view_of(const print_ctl_t *c, print_view_t *out)
{
    memset(out, 0, sizeof(*out));
    out->phase = c->held_on ? (uint8_t)PRINT_CONNECTING : c->phase;
    out->err = c->err;
    out->kind = c->held_on ? c->held.kind : c->req.kind;
    out->frame = (uint8_t)c->job.frame;
    out->frames = (uint8_t)c->job.frames;
    out->bound = c->bound;
    out->linked = bleu_link_up(&c->b);
    out->relinked = c->relinked;
    copy_text(out->printer, sizeof(out->printer),
              c->name[0] != '\0' ? c->name : c->addr);
    if (c->roll_known) {
        out->w_mm = c->roll.w_mm;
        out->h_mm = c->roll.h_mm;
        out->gap_mm = c->roll.gap_mm;
    }
    out->left = c->left;
    out->mtu = out->linked ? c->b.mtu : 0u;
    copy_text(out->id, sizeof(out->id),
              c->req.kind == PRINT_REQ_LABEL ? c->req.id : "");
    copy_text(out->addr, sizeof(out->addr), c->addr);
    copy_text(out->name, sizeof(out->name), c->name);
    out->update = c->update;
    out->scanning = c->scan_due || c->scan_on;
    out->scan_done = c->scan_done;
    out->scan_cut = c->scan_cut;
    out->scan_left_s =
        c->scan_due ? (uint8_t)(BLEU_SCAN_MS / 1000u)
                    : (uint8_t)((bleu_scan_left_ms(&c->b, c->t_now) + 999u)
                                / 1000u);
    const uint8_t n = c->b.list.found_n < PRINT_FOUND_MAX
                          ? c->b.list.found_n : (uint8_t)PRINT_FOUND_MAX;
    out->found_n = n;
    for (uint8_t i = 0u; i < n; ++i) {
        const bleu_dev_t *d = &c->b.list.found[i];
        (void)bleu_addr_format(&d->addr, true, out->found[i].addr,
                               sizeof(out->found[i].addr));
        copy_text(out->found[i].name, sizeof(out->found[i].name), d->name);
        out->found[i].rssi = d->rssi;
        if (c->index != NULL && d->match < c->index->n) {
            const prn_entry_t *e = &c->index->e[d->match];
            copy_text(out->found[i].drv, sizeof(out->found[i].drv), e->id);
            copy_text(out->found[i].drv_name, sizeof(out->found[i].drv_name),
                      e->name);
        }
    }
    out->heard = c->index != NULL ? c->b.list.hidden : 0u;
    out->has_file = c->spec_ok;
    if (c->spec_ok) {
        copy_text(out->drv, sizeof(out->drv), c->spec.id);
        out->drv_version = c->spec.version;
        out->roll_fixed = c->spec.roll_fixed;
        out->nroll = c->spec.nroll <= PRN_ROLLS ? c->spec.nroll
                                                : (uint8_t)PRN_ROLLS;
        memcpy(out->rolls, c->spec.roll, sizeof(out->rolls));
        out->roll_pick = roll_pick(c);
    }
    out->scan_refused = c->scan_refused;
    out->jobs = c->jobs;
    out->rev = c->rev;
}
