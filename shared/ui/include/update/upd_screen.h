/**
 * @file upd_screen.h
 * @brief Panel updates from GitHub: SETUP's UPDATES screen and the reminder.
 *
 * UPDATES (SCREEN_UPDATES, from SETUP) leads through six steps in order:
 * PANEL, IOMCU, C6 RADIO, DIAL, POWER NODE and BALANCE NODE (upd_wizard.h
 * decides them, upd_wiz_view.h draws them).  CHECK FOR UPDATES asks GitHub
 * once which release is the newest, over the home network the panel
 * keeps; the answer stays on the screen.  The step list shows every step's
 * state; the card on the right shows the current step and its one
 * control: HOLD 2s TO DOWNLOAD & INSTALL while a check found a newer
 * release, the IOmcu's, the C6's or a device's 2s hold after it, and SKIP
 * THIS STEP, which passes the step until the panel restarts.  With no step
 * left the card says all firmware is current.  The footer's OPTIONS opens
 * the list of Reminder at start, which switches the start-up check on and
 * off (SET_UPD_REMIND), Releases, STABLE or TESTING (SET_UPD_CHANNEL):
 * which releases a check looks at, and Single updates, which opens SINGLE
 * UPDATES; the application drops a result found on the other channel from
 * the view.
 *
 * SINGLE UPDATES (upd_single.c) covers UPDATES' body.  Its IOmcu section:
 * the version the IOmcu runs, the version of the image this panel
 * carries, and HOLD 2s TO UPDATE THE IOMCU, which starts the update
 * UPDATES' IOmcu step starts, also after its offer was declined.  The
 * hold is live only while coproc_update_section() reads CU_SEC_READY; any
 * other state greys it and says why in the line above it, and a press on
 * it says why on the band.  coproc_update_drive() hands the section in
 * (upd_screen_set_coproc()) and drains the hold
 * (upd_screen_take_coproc()).  The page also holds the C6 RADIO row
 * (upd_c6.h) and the WIRELESS DEVICES entry (upd_dev.h).
 *
 * The reminder (SCREEN_UPD_REMIND): the start-up check found a newer
 * release.  It opens on OVERVIEW only, with the bench SAFE and the supply
 * off, and never while the IOmcu's update is offered or runs: UPDATES
 * opened for the offer, or the progress, comes first.  NOT NOW closes it until the next start; NEVER
 * REMIND ME switches SET_UPD_REMIND off and asks for the save; HOLD 2s
 * TO DOWNLOAD & INSTALL is the same hold as on UPDATES, and the one
 * confirmation: no question follows the download.  Leaving it by the HOME
 * tag is NOT NOW.  The reminder and its driver are upd_remind.c.
 *
 * The screens command nothing.  The application hands them what to show
 * (upd_screen_set()) and drains what they ask for (upd_screen_take()), as
 * FILES & UPDATE does.  The enums mirror shared/webaccess's wa_fetch.h and
 * shared/fwupdate's fw_release.h; the application maps one onto the other
 * and test_upd_screen holds them equal.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_UPD_SCREEN_H
#define RCBENCH_UPD_SCREEN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "coproc_update_screen.h"
#include "ui_screen.h"
#include "wifi_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The job a view reports, value for value wa_job_t. */
typedef enum {
    UPD_JOB_CHECK = 0, /**< looks for a newer release */
    UPD_JOB_DOWNLOAD, /**< fetches the panel's image and checks it */
    UPD_JOB_DEVICE,   /**< a device's image (upd_fetch.h); never PANEL's */
} upd_job_t;

/** @brief Where the job stands, value for value wa_phase_t. */
typedef enum {
    UPD_PH_IDLE = 0, /**< no job since the start */
    UPD_PH_JOINING,  /**< the radio joins the home network and waits for an
                          address */
    UPD_PH_ASKING,   /**< the check's request to GitHub is out */
    UPD_PH_SUMS,     /**< the download fetches SHA256SUMS */
    UPD_PH_IMAGE,    /**< the download fetches the image; done and total
                          count its bytes */
    UPD_PH_CHECKING, /**< the image's SHA-256 and its header are checked */
    UPD_PH_ENDED,    /**< the job is over: upd_view_t.got says how */
} upd_phase_t;

/**
 * @brief How the job ended, value for value wa_got_t.  The members named are
 *        upd_view_t's.
 */
typedef enum {
    UPD_GOT_NONE = 0,    /**< a job is under way, or none has run */
    UPD_GOT_NEWER,       /**< check: a newer release, upd_view_t.found */
    UPD_GOT_CURRENT,     /**< check: no release is newer than the running
                              one */
    UPD_GOT_STAGED,      /**< download: the image is checked and waits for
                              the install */
    UPD_GOT_NO_NET,      /**< nothing started: no home network is kept */
    UPD_GOT_BLOCKED,     /**< nothing started: the bench does not allow it,
                              see why */
    UPD_GOT_ABORTED,     /**< ended from outside, see why */
    UPD_GOT_JOIN,        /**< the network was not joined, see join */
    UPD_GOT_RADIO,       /**< the radio did not come up */
    UPD_GOT_TIMEOUT,     /**< the time ran out, budget_s seconds */
    UPD_GOT_CONNECT,     /**< no connection: the name, TCP or TLS failed */
    UPD_GOT_REFUSED,     /**< the server answered with an HTTP status the
                              step does not take, see status */
    UPD_GOT_UNEXPECTED,  /**< an answer out of form, see rel */
    UPD_GOT_SUMS,        /**< SHA256SUMS is missing, out of form or does not
                              name the image, see rel */
    UPD_GOT_HASH,        /**< the image's SHA-256 is not the one in
                              SHA256SUMS */
    UPD_GOT_IMAGE,       /**< the image checks refused the image */
    UPD_GOT_MEMORY,      /**< no memory for the image */
    UPD_GOT_LIMIT,       /**< check: GitHub's limit of requests without an
                              account, HTTP 403 or 429 */
    UPD_GOT_UNVERSIONED, /**< check: the running version does not parse, so
                              found is shown and not offered */
    UPD_GOT_PAST_LINE,   /**< check: found is newer and past the panel's
                              release line: not offered */
    UPD_GOT_INSTALL,     /**< download: the image was staged, and its
                              install ended without new firmware */
} upd_got_t;

/**
 * @brief Why a job may not start, did not start or was ended from outside,
 *        value for value wa_why_t.
 */
typedef enum {
    UPD_WHY_NONE = 0, /**< nothing: the job may start */
    UPD_WHY_ARMED,    /**< the bench is ARMED, or an arm waits */
    UPD_WHY_SUPPLY,   /**< the supply's output is on or coming on */
    UPD_WHY_RUN,      /**< a log run is open */
    UPD_WHY_STOP,     /**< STOP was pressed */
    UPD_WHY_FILES,    /**< WI-FI was opened and takes the radio */
    UPD_WHY_COPROC,   /**< the IOmcu's update runs */
    UPD_WHY_INSTALL,  /**< a panel image is being installed */
    UPD_WHY_CANCEL,   /**< the operator tapped CANCEL */
    UPD_WHY_BUSY,     /**< another job runs */
    UPD_WHY_DRAWING,  /**< a board drawing is fetched or kept */
} upd_why_t;

/** @brief What was wrong with an answer, value for value fw_rel_err_t. */
typedef enum {
    UPD_REL_OK = 0,
    UPD_REL_MISSING,    /**< a redirect without a Location, or with an empty
                             one */
    UPD_REL_LONG,       /**< longer than its bound, or cut on the way in */
    UPD_REL_CHAR,       /**< a byte outside printable ASCII */
    UPD_REL_PLACE,      /**< not the expected scheme, host or path */
    UPD_REL_VERSION,    /**< the tag is not v + MAJOR.MINOR.PATCH[-rcN] */
    UPD_REL_STATUS,     /**< an HTTP status the step does not take,
                             upd_view_t.status */
    UPD_REL_HOPS,       /**< more redirects than FW_REL_HOPS_MAX */
    UPD_REL_HOST,       /**< a redirect to a host that is not on the list */
    UPD_REL_NO_LENGTH,  /**< no Content-Length, or a chunked body where one
                             is needed */
    UPD_REL_EMPTY,      /**< a Content-Length of 0, or an empty answer */
    UPD_REL_TOO_BIG,    /**< a Content-Length over the cap */
    UPD_REL_SHORT,      /**< the body ended before its Content-Length */
    UPD_REL_OVERRUN,    /**< more body bytes than asked for */
    UPD_REL_SUMS_BAD,   /**< SHA256SUMS has a line out of form */
    UPD_REL_SUMS_NONE,  /**< SHA256SUMS has no line for the file */
    UPD_REL_SUMS_TWICE, /**< SHA256SUMS names the file on two lines */
    UPD_REL_TAG_NONE,   /**< no release with a tag_name, or the answer ended
                             before one */
    UPD_REL_TAG_LONG,   /**< a tag_name over FW_REL_TAG_MAX bytes */
    UPD_REL_TAG_FORM,   /**< a tag_name that is not a plain JSON string, or
                             JSON out of form around it */
    UPD_REL_SCAN_LONG,  /**< the releases do not end within FW_REL_SCAN_MAX
                             bytes */
} upd_rel_t;

/** @brief What the update screens show: what may run, and the last job. */
typedef struct {
    /* What may run. */
    bool        unavailable;   /**< Wi-Fi could not be set up at start    */
    bool        have_net;  /**< a home network is kept */
    char        net[WIFI_SSID_MAX + 1];  /**< its name */
    upd_why_t   block;         /**< why a check may not start now          */
    bool        radio_free;    /**< the radio is off and no session asks
                                    for it (wifi_access_down()): a job
                                    stopped for WI-FI shows no result     */
    upd_why_t   dl_block;      /**< why a download may not start now       */
    char        running[WIFI_VER_MAX + 1];  /**< the release this panel runs, as text */
    bool        line_capped;   /**< the release line ends at 0.22
                                    (fw_release_line_capped()): the card's
                                    foot says so                          */

    /** @brief The last job. */
    upd_job_t   job;
    upd_phase_t phase;  /**< where the job stands */
    upd_got_t   got;  /**< what the job found */
    upd_why_t   why;           /**< BLOCKED, ABORTED                       */
    wifi_join_t join;          /**< JOIN                                   */
    upd_rel_t   rel;           /**< UNEXPECTED, SUMS                       */
    int         status;        /**< REFUSED, LIMIT, and SUMS by status     */
    uint32_t    budget_s;      /**< TIMEOUT: the budget that ran out       */
    char        found[WIFI_VER_MAX + 1];   /**< NEWER, CURRENT, UNVERSIONED,
                                                PAST_LINE; DOWNLOAD's      */
    uint32_t    left_s;        /**< while busy                             */
    uint32_t    done;          /**< IMAGE: bytes received of total         */
    uint32_t    total;  /**< IMAGE: bytes of the whole image */
} upd_view_t;

/** @brief What the screens ask for: bits of upd_screen_take(). */
#define UPD_REQ_CHECK     0x01u   /**< CHECK FOR UPDATES                  */
#define UPD_REQ_CANCEL    0x02u   /**< CANCEL a check                     */
#define UPD_REQ_DOWNLOAD  0x04u   /**< the 2s hold completed              */

/**
 * @brief Hand the screens what to show.
 *
 * @param v what to show
 */
void upd_screen_set(const upd_view_t *v);

/**
 * @brief What UPDATES' IOmcu step shows; coproc_update_drive() fills it once a
 *        frame.
 */
typedef struct {
    cu_sec_t     sec;  /**< the state of the section */
    bool         known;      /**< running is a version an IOmcu named */
    bool         have_image; /**< carried is an image this panel holds     */
    cu_version_t running;  /**< the version the IOmcu runs */
    cu_version_t carried;  /**< the version this panel carries */
    bool         rbmod;    /**< the offer is the rbmod image for the
                                generic image on the carrier
                                (CU_CHECK_RBMOD)                          */
    /** @brief The offer the section shows (cu_feed_t.offer_gen).  A press
     *         on an IOmcu hold keeps the one it began on; another one
     *         handed in ends every IOmcu hold under way unfired. */
    uint32_t     offer_gen;
} upd_cu_view_t;

/**
 * @brief Hand UPDATES its IOmcu section; a hold the state no longer
 *  allows ends unfired.
 *
 * @param v the section
 */
void upd_screen_set_coproc(const upd_cu_view_t *v);

/**
 * @brief What the section shows, for the driver and the tests.
 *
 * @return the section
 */
const upd_cu_view_t *upd_screen_coproc(void);

/**
 * @brief Whether HOLD 2s: UPDATE IOMCU completed, once.
 * @return true once after the hold completed; false until the next one
 */
bool upd_screen_take_coproc(void);

/**
 * @brief The offer the hold upd_screen_take_coproc() hands over was pressed
 *        on: upd_cu_view_t.offer_gen when its press began.
 * @return The offer_gen; 0 before any hold completed.
 */
uint32_t upd_screen_coproc_gen(void);

/**
 * @brief The section's state line for @p v, and its colour; defined
 *        beside the IOmcu's update driver (coproc_update_screen.c).
 *
 * @param v the section
 * @param line receives the line
 * @param col receives its color
 */
void upd_cu_text(const upd_cu_view_t *v, const char **line,
                 gfx_color_t *col);

/**
 * @brief What is showing, for the application and the tests.
 *
 * @return the view
 */
const upd_view_t *upd_screen_view(void);

/**
 * @brief The requests since the last call, as UPD_REQ_* bits; cleared.
 *
 * @return the requests
 */
unsigned upd_screen_take(void);

/**
 * @brief Whether a job runs: joining to checking.
 *
 * @param v the view
 * @return true when one does
 */
bool upd_busy(const upd_view_t *v);

/**
 * @brief The line that says how the last job ended, or what it does now,
 *        and the line under it.
 *
 * Both screens and the download's progress draw these.  Nothing is
 * written when @p out or @p second is NULL or has no room.  A job stopped
 * for WI-FI (UPD_WHY_FILES) gives two empty lines once the view's
 * radio_free is set: its line says WI-FI is using Wi-Fi, which then no
 * longer holds.
 *
 * @param v      the view; NULL gives two empty lines
 * @param out    the first line, empty for none
 * @param n      bytes of @p out
 * @param second the line under it, or empty
 * @param n2     bytes of @p second
 */
void upd_result_text(const upd_view_t *v, char *out, size_t n,
                     char *second, size_t n2);

/**
 * @brief Whether the result card leaves out upd_result_text()'s lines
 *        because the status lines above already say them: a check that
 *        ended for want of a home network while the card shows "No home
 *        network saved." (Wi-Fi set up, no network kept).
 * @param v the view; NULL is false
 * @return true when the result is not drawn
 */
bool upd_result_said_above(const upd_view_t *v);

/**
 * @brief Whether an update run stands after a restart (fw_ota_run_active()
 *        on the panel): a step whose target comes up by itself after a
 *        start waits for it.  False until set.
 * @param run the flag
 */
void upd_screen_set_run(bool run);

/**
 * @brief A step's last attempt since the panel's start that ended without
 *        an install: the band's line, shown on the step's card in the
 *        warning colour, the step's hold the retry.  Copied, cut to
 *        UI_ALERT_MAX - 1 bytes.
 * @param step the step, an upd_wiz_id_t; another value does nothing
 * @param text the line; NULL or "" clears it
 */
void upd_screen_set_result(unsigned step, const char *text);

/**
 * @brief Whether SKIP THIS STEP was tapped on the IOmcu's step, once:
 *        coproc_update_drive() hands it over as the decline of the offer
 *        UPDATES showed.
 * @return true once after the tap
 */
bool upd_screen_take_skip_coproc(void);

/**
 * @brief Whether the home tag left UPDATES since the last call, once: no
 *        list, SINGLE UPDATES or devices' page covered it.  A screen the
 *        application opens over UPDATES does not count.  The update run
 *        ends on it (upd_run.h).
 * @return true once after the home tag left UPDATES
 */
bool upd_screen_take_left(void);

/**
 * @brief The same leave of UPDATES by the home tag, once, for the IOmcu's
 *        offer: coproc_update_drive() hands it over as the decline of the
 *        offer UPDATES showed.
 * @return true once after the home tag left UPDATES
 */
bool upd_screen_take_left_cu(void);

/** @brief Repaint on the next frame. */
void upd_screen_invalidate(void);

struct ui_setlist;
/**
 * @brief UPDATES' SETTINGS list, for the tests and the renderer: Reminder
 *        at start and Releases (upd_settings.c).
 * @return The list, open or closed.
 */
const struct ui_setlist *upd_screen_settings_list(void);

/**
 * @brief Gives the UPDATES screen's table.
 *
 * @return the table
 */
const ui_screen_t *upd_screen(void);
/**
 * @brief Gives the reminder screen's table.
 *
 * @return the table
 */
const ui_screen_t *upd_remind_screen(void);

/* ------------------------------------------------------ the driver */

/**
 * @brief How long the start-up check waits for a moment the bench allows it,
 *        ms: 10min from the first call of upd_startup_due().  Past it there is
 *        no check until the next start.
 */
#define UPD_START_WAIT_MS (10u * 60u * 1000u)

/**
 * @brief What the application knows, handed to the start-up check and the
 *        reminder once a frame.
 */
typedef struct {
    uint32_t now_ms;  /**< the panel's clock, ms */
    bool     remind;       /**< SET_UPD_REMIND                             */
    bool     available;    /**< Wi-Fi was set up at start                  */
    bool     have_net;  /**< a home network is kept */
    bool     gate_open;    /**< SAFE, supply off, no log run, nothing else */
    bool     files_open;   /**< FILES & UPDATE is open                     */
    bool     coproc;       /**< the IOmcu's update is offered or runs */
    bool     unsafe;       /**< ARMED, an arm waiting, the supply on        */
    bool     newer;        /**< the start-up check found a newer release   */
    bool     run;          /**< an update run stands, or the start's run
                                note is not read yet: no start-up check   */
} upd_feed_t;

/** @brief What the reminder driver keeps between frames. */
typedef struct {
    bool     started;      /**< start_ms is set                             */
    uint32_t start_ms;     /**< the first drive                             */
    bool     check_done;   /**< the start-up check started or gave up       */
    bool     dismissed;    /**< answered at this start                      */
} upd_driver_t;

/**
 * @brief Whether the start-up check starts now: once per start, with the reminder
 * on, a home network kept, Wi-Fi available, the gate open, FILES & UPDATE
 * closed, the IOmcu's update neither offered nor running, no update run
 * (it would switch the radio on and hold the IOmcu's step), the router
 * past the splash, and within UPD_START_WAIT_MS of the first drive.  True
 * once; the caller starts the check.
 *
 * @param d the driver
 * @param f what the application knows
 * @return true once
 */
bool upd_startup_due(upd_driver_t *d, const upd_feed_t *f);

/**
 * @brief The reminder, once a frame, whichever screen is current.  Opens it on
 * OVERVIEW when the start-up check found a newer release, the reminder is
 * on, it was not answered at this start, and the bench is not unsafe and
 * the IOmcu's update not offered or running.  Takes it down again,
 * unanswered, for any of those changing under it.  Drains its answers.
 *
 * @param d the driver
 * @param f what the application knows
 */
void upd_remind_drive(upd_driver_t *d, const upd_feed_t *f);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_UPD_SCREEN_H */
