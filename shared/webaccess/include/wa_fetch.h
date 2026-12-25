/**
 * @file wa_fetch.h
 * @brief The panel asking GitHub for its newest release, and fetching it.
 *
 * Two jobs, each on the home network the panel keeps (wa_session.h,
 * WA_MODE_FETCH: no page, no name), each with the radio on only for its
 * length:
 *
 *   CHECK     join, then one HTTPS (HTTP over TLS, transport layer
 *             security) GET for the newest release of the job's channel.
 *             STABLE: FW_REL_LATEST_URL, whose redirect's Location names
 *             it (fw_release_parse_tag()); when that release is past the
 *             panel's release line and newer than the running build, one
 *             request of FW_REL_API_URL more, whose highest release of the
 *             line is offered in its place when it is newer than the
 *             running build, and which leaves the result as it was when it
 *             fails.  TESTING: FW_REL_API_URL with
 *             GitHub's API headers, whose answer's FW_REL_API_RELEASES
 *             newest releases by date name it, the highest version among
 *             them that is no draft (fw_release_scan_feed()), read up to
 *             the last of them and no further, at most FW_REL_SCAN_MAX
 *             bytes, with a Content-Length or in chunks; 403 and 429,
 *             GitHub's request limit, end as LIMIT.
 *             Where the highest is past the panel's release line, the
 *             highest of the line among them stands in for it when it is
 *             offered.  Either way a release is NEWER only when
 *             fw_release_offered() says so; one newer than the running
 *             build and past the line is PAST_LINE.  Join, address and request
 *             take WA_FETCH_CHECK_MS at most, together.
 *   DOWNLOAD  join within WA_FETCH_JOIN_MS, then SHA256SUMS and the panel
 *             image of one release, each through at most FW_REL_HOPS_MAX
 *             redirects to the hosts fw_release.h allows, the image into
 *             memory; its SHA-256 against its SHA256SUMS line, then every
 *             fw_image_check(); WA_FETCH_DOWNLOAD_MS at most from the start.
 *             Then the image's release signature, the image's name and
 *             ".sig" (fw_release_sig_name()), FW_SIG_MAX bytes at most, and the
 *             verdict on it (wa_run_t.verify) in the staged image's
 *             fw_image_info_t.sig.  A release without one (an HTTP status
 *             other than 200) is FW_SIG_NONE, and an answer that is not
 *             FW_SIG_MIN to FW_SIG_MAX bytes is FW_SIG_FORM; either way the
 *             job goes on and the panel warns (fw_sig.h).  A broken
 *             connection, an abort or the budget ends the job.
 *             What it leaves is an image staged as an upload would leave
 *             it, for the existing installer.  No flash is written here.
 *   DEVICE    as DOWNLOAD, for one file of the release other than the
 *             panel's image: the C6 radio's, the M5Stack Dial's or a
 *             sensor node's application, named by the caller
 *             (wa_run_t.name), at most wa_run_t.slot bytes.  Its SHA-256
 *             against its SHA256SUMS line, then its release signature,
 *             the file's name and ".sig", as DOWNLOAD's, the verdict in
 *             wa_fetch_res_t.sig; the image checks and the signature's
 *             policy are the caller's.  What it leaves is the file in a
 *             buffer of its own (wa_fetch_res_t.buf), handed to the caller.
 *
 * Two halves.  The job (wa_fetch_t) lives with the session under the
 * platform's lock: started and ticked by the UI loop, which holds the
 * budget, the gate and every abort, and told by the radio and by the
 * runner what happened.  The runner (wa_run_check(), wa_run_download())
 * runs on a task of its own against an HTTP client the platform passes in
 * (wa_http_t), so the host suite runs it against a scripted one.  A job
 * ended from outside -- the budget, STOP, ARMED, the supply, a log run,
 * WI-FI, CANCEL -- stays ended: what the runner reports after it is
 * dropped (the job's generation).
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_WA_FETCH_H
#define RCBENCH_WA_FETCH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fw_image.h"
#include "fw_release.h"
#include "fw_upload.h"
#include "wa_session.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief CHECK: join, address and the request, together. */
#define WA_FETCH_CHECK_MS     30000u
/** @brief DOWNLOAD: join and address. */
#define WA_FETCH_JOIN_MS      30000u
/** @brief DOWNLOAD: from the start to a checked image. */
#define WA_FETCH_DOWNLOAD_MS  180000u
/** @brief A device file's signature name, "<name>.sig", with its NUL: the
 *         longest file name the caller passes (wa_run_t.name, 48 bytes
 *         with its NUL on the panel) and four more. */
#define WA_DEV_SIG_NAME_MAX   64u
/**
 * @brief One connection or one read waits this long at most, and never past
 *        the job's budget.
 */
#define WA_FETCH_OP_MS        10000u

/** @brief The two jobs. */
typedef enum {
    WA_JOB_CHECK = 0,  /**< looks for a newer release */
    WA_JOB_DOWNLOAD,   /**< fetches the panel's image, checked */
    WA_JOB_DEVICE,     /**< another file of the release: a device's image */
} wa_job_t;

/** @brief Which releases a CHECK looks at: SETUP > UPDATES' RELEASES. */
typedef enum {
    WA_CH_STABLE = 0,  /**< GitHub's latest release: never a pre-release */
    WA_CH_TESTING,     /**< the newest release, testing or stable        */
} wa_channel_t;

/** @brief Where a job stands. */
typedef enum {
    WA_PH_IDLE = 0,    /**< no job since the start                      */
    WA_PH_JOINING,     /**< the radio joins and takes an address        */
    WA_PH_ASKING,      /**< CHECK: the request to GitHub                */
    WA_PH_SUMS,        /**< DOWNLOAD: SHA256SUMS                         */
    WA_PH_IMAGE,       /**< DOWNLOAD: the image                         */
    WA_PH_CHECKING,    /**< DOWNLOAD: SHA-256 and the image checks       */
    WA_PH_ENDED,       /**< see wa_fetch_t.got                           */
} wa_phase_t;

/** @brief How a job ended. */
typedef enum {
    WA_GOT_NONE = 0,   /**< under way, or none ran                      */
    WA_GOT_NEWER,      /**< CHECK: a newer release, wa_fetch_t.found    */
    WA_GOT_CURRENT,    /**< CHECK: none newer than the running build    */
    WA_GOT_STAGED,     /**< DOWNLOAD: the image waits, checked; DEVICE:
                            the file is in wa_fetch_res_t.buf, its
                            SHA-256 SHA256SUMS'                         */
    WA_GOT_NO_NET,     /**< no home network kept: nothing started       */
    WA_GOT_BLOCKED,    /**< the gate: nothing started; see why          */
    WA_GOT_ABORTED,    /**< ended from outside; see why                 */
    WA_GOT_JOIN,       /**< the join failed; see join                   */
    WA_GOT_RADIO,      /**< the radio did not come up                   */
    WA_GOT_TIMEOUT,    /**< the budget ran out                          */
    WA_GOT_CONNECT,    /**< no connection: name, TCP or TLS failed      */
    WA_GOT_REFUSED,    /**< an HTTP status the step does not take       */
    WA_GOT_UNEXPECTED, /**< an answer out of form; see rel              */
    WA_GOT_SUMS,       /**< SHA256SUMS missing, out of form or without
                            the image's line; see rel                   */
    WA_GOT_HASH,       /**< the image's SHA-256 is not SHA256SUMS'      */
    WA_GOT_IMAGE,      /**< the image checks refused it; see img        */
    WA_GOT_MEMORY,     /**< no memory for the image                     */
    WA_GOT_LIMIT,      /**< CHECK on TESTING: 403 or 429, GitHub's limit
                            of requests without an account; see status  */
    WA_GOT_UNVERSIONED,/**< CHECK: the running version did not parse, so
                            nothing is offered; wa_fetch_t.found        */
    WA_GOT_PAST_LINE,  /**< CHECK: the newest release is newer than the
                            running build and past the panel's release
                            line (fw_release_in_line()): not offered;
                            wa_fetch_t.found                            */
    WA_GOT_INSTALL,    /**< DOWNLOAD: the image was staged and the install
                            after it ended without new firmware
                            (wa_fetch_install_failed())                 */
} wa_got_t;

/** @brief Why a job did not start, or was ended from outside. */
typedef enum {
    WA_WHY_NONE = 0,   /**< no reason to name */
    WA_WHY_ARMED,      /**< ARMED, or an arm waiting                    */
    WA_WHY_SUPPLY,     /**< the supply's output on or coming on         */
    WA_WHY_RUN,        /**< a log run open                              */
    WA_WHY_STOP,       /**< STOP pressed */
    WA_WHY_FILES,      /**< WI-FI opened: it takes the radio   */
    WA_WHY_COPROC,     /**< the IOmcu's update runs               */
    WA_WHY_INSTALL,    /**< a panel install runs                        */
    WA_WHY_CANCEL,     /**< the operator cancelled                      */
    WA_WHY_BUSY,       /**< a job runs already                          */
    WA_WHY_DRAWING,    /**< a board drawing is fetched or kept: no flash
                            write, so no download either                */
} wa_why_t;

/** @brief The state of the current job, ended or not. */
typedef struct {
    wa_job_t      job;       /**< which job */
    wa_channel_t  channel;  /**< CHECK: the releases it looked at         */
    wa_phase_t    phase;    /**< where it stands */
    wa_got_t      got;      /**< how it ended, once phase is ENDED */
    wa_why_t      why;      /**< BLOCKED, ABORTED                         */
    wa_join_err_t join;     /**< JOIN                                     */
    fw_rel_err_t  rel;      /**< UNEXPECTED, SUMS, and IMAGE by length    */
    fw_err_t      img;      /**< IMAGE                                    */
    int           status;   /**< REFUSED, LIMIT: the HTTP status          */
    uint32_t      gen;      /**< jobs started                             */
    uint32_t      start_ms; /**< when it started, ms */
    fw_version_t  running;  /**< the build that runs */
    fw_version_t  found;    /**< NEWER, CURRENT, UNVERSIONED, PAST_LINE;
                                 the release
                                 a DOWNLOAD fetches                       */
    uint32_t      done;     /**< IMAGE: bytes received                    */
    uint32_t      total;    /**< IMAGE: bytes announced                   */
    uint32_t      budget_ms;/**< TIMEOUT: the budget that ran out         */
    uint8_t       asset;    /**< DEVICE: the caller's number of the file  */
    bool          owe_off;  /**< ended: the radio goes off                */
    bool          owe_run;  /**< joined: the runner starts                */
} wa_fetch_t;

/**
 * @brief No job; @p running is the build that runs.
 *
 * @param f The job state to clear.
 * @param running The version of the running build.
 */
void wa_fetch_init(wa_fetch_t *f, fw_version_t running);

/**
 * @brief The gate as wa_gate() takes it, plus the panel's own two.
 *
 * @param armed The bench is ARMED, or an arm waits.
 * @param supply The supply's output is on or coming on.
 * @param run A log run is open.
 * @param coproc The IOmcu's update runs.
 * @param installing A panel install runs.
 * @return WA_WHY_ARMED, else WA_WHY_SUPPLY, WA_WHY_RUN, WA_WHY_INSTALL or
 *         WA_WHY_COPROC, the first that holds; WA_WHY_NONE when none does.
 */
wa_why_t wa_fetch_gate(bool armed, bool supply, bool run, bool coproc,
                       bool installing);

/**
 * @brief The gate a job's start takes, past the bench's own.
 *
 * The radio goes off without waiting for the last job's task: a name
 * lookup under way when the radio goes ends only when lwIP gives up on it,
 * up to about 7s per DNS (Domain Name System) server.  Until that task has
 * ended no job starts, so it never runs beside the next job's; a session
 * (WI-FI) starts without waiting for it.
 *
 * @param gate       the bench's gate (wa_fetch_gate()), or WA_WHY_NONE
 * @param taken      an image is taken for the install
 * @param task_alive the last job's task has not ended
 * @param other      a session other than WA_MODE_FETCH asks for the radio
 * @return @p gate when it is set; WA_WHY_BUSY for any of the other three;
 *         WA_WHY_NONE otherwise
 */
wa_why_t wa_fetch_start_gate(wa_why_t gate, bool taken, bool task_alive,
                             bool other);

/**
 * @brief Start @p job at @p now_ms for release @p want (DOWNLOAD; ignored by
 *        CHECK) on channel @p ch (CHECK; kept by DOWNLOAD too).
 *
 * WA_GOT_NONE and JOINING: the platform starts the radio in WA_MODE_FETCH.
 * Otherwise the job has ended at once: NO_NET without @p have_net, BLOCKED
 * for @p gate or for a job already running (why).
 *
 * @param f The job state.
 * @param job The job to start.
 * @param want The release a DOWNLOAD fetches.
 * @param ch The channel a CHECK looks at.
 * @param have_net A home network is kept.
 * @param gate The gate, WA_WHY_NONE for none.
 * @param now_ms The current time, in ms.
 * @return WA_GOT_NONE when the job started, else how it ended at once.
 */
wa_got_t wa_fetch_start(wa_fetch_t *f, wa_job_t job, fw_version_t want,
                        wa_channel_t ch, bool have_net, wa_why_t gate,
                        uint32_t now_ms);

/** @brief Bytes of a DEVICE file's name, the terminator included. */
#define WA_DEV_NAME_MAX 56u

/** @brief What a DEVICE job fetches: the file and its most bytes. */
typedef struct {
    char     name[WA_DEV_NAME_MAX]; /**< the file's name in the release */
    uint32_t cap;                   /**< its most bytes */
} wa_dev_req_t;

/**
 * @brief Start a job as wa_fetch_start(), and take its asset number and,
 *        for DEVICE, its file into @p held, only when no job runs: a start
 *        refused for a running job leaves that job's asset and file as they
 *        are.
 * @param f The job state.
 * @param held The file the next DEVICE job runs with.
 * @param job The job to start.
 * @param want The release.
 * @param ch The channel a CHECK looks at.
 * @param req DEVICE: the file asked for; NULL for the other jobs.
 * @param asset The caller's number of the file.
 * @param have_net A home network is kept.
 * @param gate The gate, WA_WHY_NONE for none.
 * @param now_ms The current time, in ms.
 * @return as wa_fetch_start()
 */
wa_got_t wa_fetch_start_req(wa_fetch_t *f, wa_dev_req_t *held, wa_job_t job,
                            fw_version_t want, wa_channel_t ch,
                            const wa_dev_req_t *req, uint8_t asset,
                            bool have_net, wa_why_t gate, uint32_t now_ms);

/**
 * @brief Whether the last job is a CHECK that found a release to offer on
 *        channel @p now: ended NEWER, and run on @p now.
 *
 * A check on the other channel offers nothing: RELEASES changed after it.
 *
 * @param f The job state.
 * @param now The channel SETUP > UPDATES names now.
 * @return true when a release is offered.
 */
bool wa_fetch_offers(const wa_fetch_t *f, wa_channel_t now);

/**
 * @brief Whether the last job is a CHECK that ended on another channel than
 *        @p now: its result is not shown, as if no check had run.
 *
 * @param f The job state.
 * @param now The channel SETUP > UPDATES names now.
 * @return true when the result is not shown.
 */
bool wa_fetch_stale(const wa_fetch_t *f, wa_channel_t now);

/**
 * @brief Before a job starts on @p f: a DEVICE job keeps the panel's own
 *        job, CHECK or DOWNLOAD, that ended on @p f in @p keep, so its end
 *        stays readable (wa_fetch_own()) however late its reader comes.
 *        Call it in the same lock as wa_fetch_start().
 *
 * @param f    The job state before the start.
 * @param next The job about to start.
 * @param keep Takes @p f when @p next is DEVICE and @p f is the panel's
 *             own job, not running; unchanged otherwise.
 */
void wa_fetch_keep(const wa_fetch_t *f, wa_job_t next, wa_fetch_t *keep);

/**
 * @brief The panel's own last job: @p f unless it is a DEVICE job, else
 *        the one wa_fetch_keep() kept.
 *
 * @param f    The job state.
 * @param keep What wa_fetch_keep() kept.
 * @param out  Takes the panel's job.
 */
void wa_fetch_own(const wa_fetch_t *f, const wa_fetch_t *keep,
                  wa_fetch_t *out);

/**
 * @brief Whether a job runs: joining to checking.
 *
 * @param f The job state.
 * @return true while a job runs.
 */
bool wa_fetch_busy(const wa_fetch_t *f);

/**
 * @brief The install of a staged download ended without new firmware: a
 *        DOWNLOAD that ended STAGED ends INSTALL.
 *
 * STAGED says the install runs and the panel restarts.  After an install
 * that returned, the image is discarded and the job says so, as a failed
 * download does: the next CHECK offers the release again.  Any other job
 * state stays as it is.
 *
 * @param f the job; NULL does nothing
 */
void wa_fetch_install_failed(wa_fetch_t *f);

/**
 * @brief Whether the last job names a release in wa_fetch_t.found.
 * @param f the job; NULL reads as none
 * @return true for a DOWNLOAD, and for a CHECK that ended NEWER, CURRENT,
 *         UNVERSIONED or PAST_LINE; false otherwise
 */
bool wa_fetch_has_found(const wa_fetch_t *f);

/**
 * @brief Once a frame, after wa_tick(): end the job for an abort, for the
 *        session going off under it and for the budget; move JOINING on once
 *        the session has its address.
 *
 * The platform reads owe_off and owe_run after it.
 *
 * @param f The job state.
 * @param now_ms The current time, in ms.
 * @param abort The abort as the UI loop sees it now, WA_WHY_NONE for none.
 * @param w The session.
 */
void wa_fetch_tick(wa_fetch_t *f, uint32_t now_ms, wa_why_t abort,
                   const wa_t *w);

/**
 * @brief End the job now for @p why; nothing when none runs.
 *
 * @param f The job state.
 * @param why The reason.
 */
void wa_fetch_abort(wa_fetch_t *f, wa_why_t why);

/**
 * @brief The budget left at @p now_ms for the phase under way.
 *
 * @param f The job state.
 * @param now_ms The current time, in ms.
 * @return The budget left, in ms; 0 when it is spent or no job runs.
 */
uint32_t wa_fetch_left(const wa_fetch_t *f, uint32_t now_ms);

/**
 * @brief True once after the job ended: the radio goes off.
 *
 * @param f The job state.
 * @return true once, after the job ended.
 */
bool wa_fetch_take_off(wa_fetch_t *f);
/**
 * @brief True once after the join: the runner starts.
 *
 * @param f The job state.
 * @return true once, after the join.
 */
bool wa_fetch_take_run(wa_fetch_t *f);

/** @brief What the runner ends with. */
typedef struct {
    wa_got_t     got;     /**< how the job ended */
    wa_why_t     why;     /**< BLOCKED, ABORTED */
    fw_rel_err_t rel;     /**< UNEXPECTED, SUMS, and IMAGE by length */
    fw_err_t     img;     /**< IMAGE */
    int          status;  /**< REFUSED, LIMIT: the HTTP status */
    fw_version_t found;   /**< the release found or fetched */
    /** @brief DEVICE: the buffer wa_run_t.alloc gave, NULL for none.
     *  Whoever runs the runner frees it, unless it keeps a STAGED file. */
    uint8_t     *buf;
    uint32_t     bytes;   /**< DEVICE, STAGED: the file's length */
    fw_sig_t     sig;     /**< DEVICE, STAGED: the verdict on its .sig */
} wa_fetch_res_t;

/**
 * @brief The runner reports a phase begun.  A report for another job, or for
 *        one that has ended, is dropped.
 *
 * @param f The job state.
 * @param gen The job the report is for.
 * @param ph The phase begun.
 */
void wa_fetch_on_phase(wa_fetch_t *f, uint32_t gen, wa_phase_t ph);
/**
 * @brief The runner reports the image's bytes so far.  A report for another
 *        job, or for one that has ended, is dropped.
 *
 * @param f The job state.
 * @param gen The job the report is for.
 * @param done The bytes received.
 * @param total The bytes announced.
 */
void wa_fetch_on_bytes(wa_fetch_t *f, uint32_t gen, uint32_t done,
                       uint32_t total);
/**
 * @brief The runner reports the end of the job.  A report for another job, or
 *        for one that has ended, is dropped.
 *
 * @param f The job state.
 * @param gen The job the report is for.
 * @param r What the runner ends with.
 */
void wa_fetch_on_end(wa_fetch_t *f, uint32_t gen, const wa_fetch_res_t *r);

/**
 * @brief Whether the runner's image goes to where it waits: @p r is STAGED,
 *        its job is the one that runs, and nothing asked it to end since the
 *        runner's last look.
 *
 * A STAGED result whose image does not go there becomes ABORTED in @p r, so
 * wa_fetch_on_end() never reports an image that was freed.  The caller asks
 * this, moves the image and calls wa_fetch_on_end() under one lock, with one
 * reading of its stop flag: a stop after that reading finds the image in its
 * place and STAGED said of it.
 *
 * @param f       The job state.
 * @param gen     The job the result is for.
 * @param stopped The caller's stop flag, as read once under the lock.
 * @param taken   The place is an installer's: nothing goes there, and
 *                @p r says WA_WHY_INSTALL.
 * @param r       What the runner ended with; changed as above.
 * @return true when the caller keeps the image.
 */
bool wa_fetch_keeps_image(const wa_fetch_t *f, uint32_t gen, bool stopped,
                          bool taken, wa_fetch_res_t *r);

/* ---------------------------------------------------------- the runner */

/**
 * @brief A response's head, as the client read it.
 *
 * @c chunked is the header Transfer-Encoding: chunked, not a guess from a
 * missing length: GitHub's API answers a request its cache does not hold in
 * chunks, without a Content-Length (its Cache-Control is max-age=60), and the
 * same request from its cache with one.
 */
typedef struct {
    int     status;     /**< HTTP status; 0 none                        */
    int64_t length;     /**< Content-Length; -1 none                    */
    bool    chunked;    /**< Transfer-Encoding: chunked                 */
    size_t  loc_n;      /**< Location bytes kept; 0 none                */
    bool    loc_cut;    /**< the Location was longer than the buffer    */
} wa_http_head_t;

/** @brief The HTTP client: one request at a time, the platform's. */
typedef struct {
    /**
     * @brief GET @p url, waiting @p timeout_ms at most for each step; with @p
     *        api also the headers Accept: FW_REL_API_ACCEPT and
     *        X-GitHub-Api-Version: FW_REL_API_VERSION.
     *
     * The head in @p head, the Location's bytes (not terminated) in @p loc of
     * @p loc_cap.  No redirect is followed. False: no connection, or no head
     * in time.
     */
    bool    (*open)(void *ctx, const char *url, uint32_t timeout_ms,
                    bool api, wa_http_head_t *head, char *loc,
                    size_t loc_cap);
    /**
     * @brief Up to @p n body bytes: more than 0 read, 0 the end, below 0 broke
     *        off or nothing in @p timeout_ms.
     *
     * On a chunked body 0 is its last chunk only: a body closed before it is
     * below 0.
     */
    int32_t (*read)(void *ctx, uint8_t *dst, uint32_t n,
                    uint32_t timeout_ms);
    void    (*close)(void *ctx);  /**< ends the request */
    void    *ctx;                 /**< passed to each function */
} wa_http_t;

/** @brief What a runner needs: the client, the clock, the budget and scratch. */
typedef struct {
    const wa_http_t *http;   /**< the HTTP client */
    uint32_t (*now)(void *ctx);   /**< the clock, in ms */
    /**
     * @brief Whether the job has been ended from outside; asked between steps.
     */
    bool     (*stopped)(void *ctx);
    /** @brief A phase begun, and the image's bytes so far; may be NULL. */
    void     (*report)(void *ctx, wa_phase_t ph, uint32_t done,
                       uint32_t total);
    /**
     * @brief A buffer of @p bytes for the image, in PSRAM on the panel; NULL
     *        for none.
     *
     * The runner keeps it in @p up; the platform frees it.
     */
    uint8_t *(*alloc)(void *ctx, uint32_t bytes);
    /**
     * @brief The release key's verdict on @p bytes at @p img and the @p sig_n
     * bytes of signature at @p sig (fw_sign.h); NULL leaves every image
     * FW_SIG_NONE.  @p sig is NULL with @p sig_n 0 when the release has
     * none.
     */
    fw_sig_t (*verify)(void *ctx, const uint8_t *img, uint32_t bytes,
                       const uint8_t *sig, uint32_t sig_n);
    void     *ctx;           /**< passed to each function */

    uint32_t  start_ms;      /**< the job's                               */
    uint32_t  budget_ms;     /**< from start_ms                           */
    uint32_t  slot;          /**< the largest image taken, in bytes       */
    fw_version_t running;    /**< the running build */
    bool      running_ok;    /**< running parsed from the build's version */
    wa_channel_t channel;    /**< CHECK                                   */

    /* Scratch the platform owns, in PSRAM on the panel. */
    char     *url;           /**< FW_REL_URL_MAX + 1 bytes                */
    char     *loc;           /**< FW_REL_URL_MAX + 1 bytes                */
    uint8_t  *io;            /**< a read's piece                          */
    uint32_t  io_cap;        /**< the size of io, in bytes */
    char     *sums;          /**< FW_REL_SUMS_MAX bytes                   */
    fw_upload_t *up;         /**< DOWNLOAD: the image, staged on success  */
    const char  *name;       /**< DEVICE: the file's name in the release  */
} wa_run_t;

/**
 * @brief CHECK, from the join on.  NEWER, CURRENT, UNVERSIONED, or why not.
 *
 * @param r The runner.
 * @param out Receives the result.
 */
void wa_run_check(const wa_run_t *r, wa_fetch_res_t *out);

/**
 * @brief DOWNLOAD of release @p v, from the join on.  STAGED with the image in
 *        r->up, or why not with r->up not staged.
 *
 * @param r The runner.
 * @param v The release to fetch.
 * @param out Receives the result.
 */
void wa_run_download(const wa_run_t *r, fw_version_t v, wa_fetch_res_t *out);

/**
 * @brief DEVICE: the file r->name of release @p v, from the join on.
 *
 * SHA256SUMS first, which must name the file on one line; then the file,
 * whose Content-Length is over 0 and at most r->slot bytes, into one
 * buffer of that length from r->alloc; then its SHA-256 against the line.
 * STAGED with the file in out->buf and out->bytes, or why not.  A buffer
 * taken stays in out->buf whatever the result.
 *
 * @param r The runner; r->name and r->slot set.
 * @param v The release the file belongs to.
 * @param out Receives the result.
 */
void wa_run_device(const wa_run_t *r, fw_version_t v, wa_fetch_res_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_WA_FETCH_H */
