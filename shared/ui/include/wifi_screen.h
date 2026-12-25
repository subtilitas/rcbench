/**
 * @file
 * @brief WI-FI: the panel's Wi-Fi, for two jobs in a browser -- every file
 * on the card to download, and a panel firmware image to upload -- and the
 * screen that writes an uploaded image (PANEL UPDATE).
 *
 * The screen opens from SETUP's WI-FI tile, LOGS' WI-FI button and UPDATES'
 * button, its home tag returns to the one that opened it, and it runs the
 * radio only while it is open.  It
 * offers the panel's own access point always, and the home network when one
 * is kept: chosen from a scan, or typed for a hidden one, the password typed
 * on the Wi-Fi keyboard (ui_textkey_open_wifi()).  It shows what a browser
 * needs -- network, password, address, name, access code -- and why the
 * radio went off when it did.
 *
 * HOTSPOT PASSWORD and ACCESS CODE, two buttons of the radio-off view, each
 * open a view of their own: the value kept and shown as it is, or RANDOM, TYPE
 * A VALUE on the Wi-Fi keyboard (8 to 63 printable characters) and BACK TO
 * RANDOM.  The buttons stand only with the radio off, so a change takes effect
 * at the next start of the radio, which the view says.
 *
 * While the page is served a line says what a browser needs to write to
 * the card (SETUP > SD CARD > Browser writes) and how many writes it made
 * this radio session.  With the setting HOLD, a 2s hold here (UI_HOLD_S)
 * allows writes until the radio goes off or BROWSER WRITES OFF is tapped.
 *
 * An uploaded image waits on the panel as a question naming both versions.
 * The browser cannot start the write: INSTALL is a 2s hold here (UI_HOLD_S),
 * and the hold ends unfired when the image goes away under it -- a STOP, an
 * ARM, CANCEL -- or the install gate closes.
 *
 * The screen commands nothing itself.  The application hands it what to show
 * (wifi_screen_set()) and drains what it asks for (wifi_screen_take()), as it
 * does STOP: the UI (user interface) never calls into hardware.  The enums
 * here mirror the Wi-Fi session's and the installer's, which live in other
 * components; the application maps one to the other in one place.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_WIFI_SCREEN_H
#define RCBENCH_WIFI_SCREEN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fw_image.h"
#include "ui_screen.h"
#include "ui_textkey.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The longest network name, in bytes. */
#define WIFI_SSID_MAX   32
/** @brief The longest password, in characters. */
#define WIFI_PASS_MAX   63
/** @brief The most networks a scan lists. */
#define WIFI_SCAN_ROWS  16
/** @brief The longest version string an image or a release carries. */
#define WIFI_VER_MAX    32

/** @brief The radio, as the session has it (wa_state_t). */
typedef enum {
    WIFI_RADIO_OFF = 0,  /**< no session: wifi_view_t.off says why the last
                              one ended */
    WIFI_RADIO_STARTING, /**< the access point or the scan is coming up */
    WIFI_RADIO_AP,       /**< the access point is up */
    WIFI_RADIO_SCANNING, /**< a scan runs, its list not read yet */
    WIFI_RADIO_JOINING,  /**< looking for the home network */
    WIFI_RADIO_ADDRESS,  /**< on the home network, waiting for an address */
    WIFI_RADIO_JOINED,   /**< on the home network with an address */
} wifi_radio_t;

/** @brief Why the radio is off, or may not start (wa_off_t). */
typedef enum {
    WIFI_WHY_NONE = 0, /**< off: never started, or a scan finished; block:
                            it may start */
    WIFI_WHY_ARMED,    /**< the bench is ARMED, or an arm waits */
    WIFI_WHY_SUPPLY,   /**< the supply's output is on or an ON is queued */
    WIFI_WHY_RUN,      /**< a log run is open */
    WIFI_WHY_STOP,     /**< STOP was pressed */
    WIFI_WHY_IDLE,     /**< no request came for WA_IDLE_MS */
    WIFI_WHY_GUESSES,  /**< WA_GUESS_MAX wrong access codes */
    WIFI_WHY_ASKED,    /**< the operator switched it off */
    WIFI_WHY_INSTALL,  /**< an install is about to write the flash */
    WIFI_WHY_FAILED,   /**< the radio did not come up */
    WIFI_WHY_JOIN,     /**< a join failed: wifi_view_t.join says how */
    WIFI_WHY_UPDATE,   /**< the update of the IOmcu or of the C6 radio runs */
    /**
     * @brief The panel's own, with no wa_off_t twin: Wi-Fi could not be set up
     *        at start, and nothing on the screen can start it.
     */
    WIFI_WHY_UNAVAILABLE,
} wifi_why_t;

/** @brief How a join failed (wa_join_err_t). */
typedef enum {
    WIFI_JOIN_OK = 0,
    WIFI_JOIN_PASSWORD,   /**< the network refused the password */
    WIFI_JOIN_NOT_FOUND,  /**< no such network in reach */
    WIFI_JOIN_NO_ADDRESS, /**< no address came within WA_ADDRESS_MS */
    WIFI_JOIN_LOST,       /**< joined, then the network went away */
} wifi_join_t;

/** @brief The upload, as the receiver has it (fw_up_state_t). */
typedef enum {
    WIFI_UP_IDLE = 0,  /**< nothing received and nothing waiting */
    WIFI_UP_RECEIVING, /**< bytes are arriving: received of total */
    WIFI_UP_STAGED,    /**< a whole image passed the checks and waits for
                            the install */
    WIFI_UP_FAILED,    /**< the last upload was refused */
} wifi_up_t;

/** @brief What a staged image is to the running one (fw_offer_t). */
typedef enum {
    WIFI_OFFER_NEWER = 0,   /**< a higher version */
    WIFI_OFFER_OLDER,       /**< a lower version: allowed, and the question
                                 says so */
    WIFI_OFFER_REBUILD,     /**< same version, another build             */
    WIFI_OFFER_INSTALLED,   /**< the build that runs: nothing to install */
} wifi_offer_t;

/** @brief Whether flash may be written now (fw_gate_t). */
typedef enum {
    WIFI_GATE_OPEN = 0,     /**< it may */
    WIFI_GATE_ARMED,        /**< the bench is ARMED, or an arm waits */
    WIFI_GATE_SUPPLY,       /**< the supply's output is on or an ON is
                                 queued */
    WIFI_GATE_RUN,          /**< the log of a run or of a servo test is
                                 still open */
    WIFI_GATE_DRAWING,      /**< a board drawing is fetched or kept      */
    WIFI_GATE_COPROC,       /**< the IOmcu's update runs           */
} wifi_gate_t;

/** @brief What a browser write needs, SETUP's Browser writes (wa_writes_t). */
typedef enum {
    WIFI_WRITES_OPEN = 0,   /**< nothing beyond reaching the page        */
    WIFI_WRITES_CODE,       /**< the access code, its switch off too     */
    WIFI_WRITES_HOLD,       /**< the 2s hold on this screen              */
    WIFI_WRITES_OFF,        /**< no write                                */
} wifi_writes_t;

/** @brief The two values the operator can keep (wa_kept_t). */
typedef enum {
    WIFI_KEPT_PASS = 0,     /**< HOTSPOT PASSWORD                        */
    WIFI_KEPT_CODE,         /**< ACCESS CODE                             */
} wifi_kept_t;

/**
 * @brief What the WI-FI screen shows: the gate, what is kept, the radio, the
 *         last scan and the upload.
 */
typedef struct {
    /** @brief The radio's gate: why it may not start now, or WIFI_WHY_NONE. */
    wifi_why_t   block;

    /* What is kept. */
    bool         have_net;  /**< a home network is kept */
    char         net[WIFI_SSID_MAX + 1];  /**< its name */
    bool         code_on;  /**< the page's access code is on */
    char         kept_pass[WIFI_PASS_MAX + 1]; /**< HOTSPOT PASSWORD; ""
                                                    is RANDOM              */
    char         kept_code[WIFI_PASS_MAX + 1]; /**< ACCESS CODE; "" RANDOM */
    bool         save_failed;  /**< the last write of the above failed    */

    /* The radio. */
    wifi_radio_t radio;  /**< the radio's state */
    wifi_why_t   off;          /**< why it last went off                 */
    wifi_join_t  join;         /**< with WIFI_WHY_JOIN                    */
    char         name[16];     /**< "rcbench-1A2B"                        */
    char         pass[WIFI_PASS_MAX + 1];  /**< the access point's        */
    char         code[WIFI_PASS_MAX + 1];  /**< the page's access code    */
    uint8_t      ip[4];  /**< the radio's address, one byte each */
    uint8_t      channel;  /**< the access point's or the network's channel */
    uint32_t     idle_left_s;  /**< until the radio goes off unused       */

    /* The last scan, strongest first. */
    bool         scanned;  /**< a scan ran */
    int          scan_n;  /**< how many networks the scan found */
    char         scan[WIFI_SCAN_ROWS][WIFI_SSID_MAX + 1];  /**< their names, strongest first */
    int8_t       rssi[WIFI_SCAN_ROWS];  /**< their signal strengths, dBm */

    /* The upload, and the image that waits. */
    wifi_up_t    up;  /**< the upload's state */
    uint32_t     received;  /**< bytes of the image received */
    uint32_t     total;  /**< bytes of the whole image */
    wifi_offer_t offer;  /**< what the staged image is to the running one */
    wifi_gate_t  gate;  /**< whether flash may be written now */
    char         new_ver[WIFI_VER_MAX + 1];  /**< the version of the staged image */
    /** @brief What the release key says about the staged image (fw_sig.h):
     *  the question says it is signed, or warns that it is not. */
    fw_sig_t     sig;
    char         run_ver[WIFI_VER_MAX + 1];  /**< the version that runs */

    /* Browser writes to the card, this radio session. */
    wifi_writes_t writes;      /**< what a write needs                    */
    bool          writes_open; /**< WIFI_WRITES_HOLD: the hold allowed it */
    uint32_t      written;     /**< writes the page made                  */
} wifi_view_t;

/** @brief What the screen asks for: bits of wifi_screen_take(). */
#define WIFI_REQ_AP        0x001u   /**< start the access point          */
#define WIFI_REQ_JOIN      0x002u   /**< join the kept home network      */
#define WIFI_REQ_OFF       0x004u   /**< radio off                        */
#define WIFI_REQ_SCAN      0x008u   /**< scan for networks              */
#define WIFI_REQ_SAVE_NET  0x010u   /**< keep wifi_screen_net()'s network */
#define WIFI_REQ_FORGET    0x020u   /**< forget the kept home network    */
#define WIFI_REQ_CODE_ON   0x040u   /**< the page asks for the access code */
#define WIFI_REQ_CODE_OFF  0x080u   /**< the page asks for no access code  */
#define WIFI_REQ_DISCARD   0x100u   /**< drop the staged image           */
#define WIFI_REQ_INSTALL   0x200u   /**< the 2s hold completed           */
#define WIFI_REQ_WRITES_ON 0x400u   /**< the 2s hold allowed browser writes */
#define WIFI_REQ_WRITES_OFF 0x800u  /**< BROWSER WRITES OFF was tapped    */
#define WIFI_REQ_KEPT_PASS 0x1000u  /**< wifi_screen_kept() is HOTSPOT PASSWORD */
#define WIFI_REQ_KEPT_CODE 0x2000u  /**< wifi_screen_kept() is ACCESS CODE */

/**
 * @brief Hand the screen what to show.
 *
 * @param v what to show
 */
void wifi_screen_set(const wifi_view_t *v);

/**
 * @brief Wi-Fi could not be set up at start: show WIFI_WHY_UNAVAILABLE with
 *        every control off.  Needs no view from the caller, so it holds when
 *        the memory for one is what ran out.
 */
void wifi_screen_set_unavailable(void);

/**
 * @brief What is showing, for the application and the tests.
 *
 * @return the view
 */
const wifi_view_t *wifi_screen_view(void);

/**
 * @brief The requests since the last call, as WIFI_REQ_* bits; cleared.
 *
 * @return the requests
 */
unsigned wifi_screen_take(void);

/**
 * @brief The network WIFI_REQ_SAVE_NET keeps: its name and its password.
 *
 * @param ssid receives the network's name
 * @param pass receives its password
 */
void wifi_screen_net(char ssid[WIFI_SSID_MAX + 1], char pass[WIFI_PASS_MAX + 1]);

/**
 * @brief The value WIFI_REQ_KEPT_PASS or WIFI_REQ_KEPT_CODE keeps, "" for
 *        RANDOM; the screen's copy is wiped.
 * @param out Takes it.
 */
void wifi_screen_kept(char out[WIFI_PASS_MAX + 1]);

/** @brief Repaint on the next frame. */
void wifi_screen_invalidate(void);

/**
 * @brief Where the keyboard opens: the body less UI_MARGIN at its sides and
 *        top, ending 4px above the alert band, 1008 x 484px.
 * @return The area, in the screen's coordinates.
 */
gfx_rect_t wifi_screen_key_area(void);

/**
 * @brief The screen's keyboard, open or closed; for tests and the
 *        renderer, which check what a tap typed.
 * @return The keyboard.
 */
const ui_textkey_t *wifi_screen_textkey(void);

/**
 * @brief The line under the rows while a browser may write: the writes so
 *        far, in the singular for one.
 * @param out      takes the line
 * @param n        bytes of @p out
 * @param written  the writes this radio session
 */
void wifi_screen_writes_text(char *out, size_t n, unsigned written);

/**
 * @brief The WI-FI screen, for the router.
 * @return The screen.
 */
const ui_screen_t *wifi_screen(void);

/**
 * @brief The lines the card's first sentence takes, WF_JOBS_1 and WF_JOBS_2
 *  joined by a space and wrapped once; for tests.
 *
 * @return the lines
 */
int wifi_screen_jobs_lines(void);

/* ------------------------------------------------------ PANEL UPDATE */

/** @brief Where PANEL UPDATE stands. */
typedef enum {
    UPDATE_WRITING = 0,    /**< the image is being written               */
    UPDATE_RESTARTING,     /**< written and checked                       */
    UPDATE_FAILED,         /**< nothing changed: the running image stays  */
    /**
     * @brief SETUP > UPDATES' download from GitHub, before the write: joining,
     *        SHA256SUMS, the image, its checks.  CANCEL ends it.
     */
    UPDATE_FETCHING,
    UPDATE_FETCH_FAILED,   /**< nothing written: the running image stays  */
    /** @brief A build that enforces the release signature
     *  (RCBENCH_SIGN_ENFORCE): the image checked out, the release key does not vouch for it, and
     *  nothing is written.  The second 2s hold, INSTALL ANYWAY, writes it
     *  (update_screen_take_go()); CANCEL drops it. */
    UPDATE_UNSIGNED,
} update_state_t;

/** @brief What PANEL UPDATE shows: the write or the download and its progress. */
typedef struct {
    update_state_t state;  /**< where the update stands */
    char           version[WIFI_VER_MAX + 1];  /**< the version of the image */
    uint32_t       written;    /**< FETCHING: bytes received              */
    uint32_t       total;  /**< FETCHING: bytes of the whole image */
    /** @brief FETCHING: the step and the time left; FETCH_FAILED: why, in
     *  one line or two.  The application writes them (upd_result_text()).
     *  FAILED: why the write failed, one line (update_fail_text()); empty
     *  shows none. */
    char           what[96];
    char           why[96];  /**< the reason a download failed */
    /** @brief WRITING and UNSIGNED: what the release key says about the
     *  image (fw_sig.h). */
    fw_sig_t       sig;
} update_view_t;

/**
 * @brief Hand PANEL UPDATE what to show.
 * @param v The view, copied.
 */
void update_screen_set(const update_view_t *v);

/**
 * @brief PANEL UPDATE's line under "Writing failed.": the reason the
 *        install's console line names (fw_err_str()), in the operator's
 *        language.
 * @param e why the install failed; FW_OK and an unknown reason give
 *          "Reason not known."
 * @return the line
 */
const char *update_fail_text(fw_err_t e);

/**
 * @brief True once CLOSE was tapped on a failed write or download, or
 *        CANCEL on an UNSIGNED image; cleared when read.
 *
 * @return true once
 */
bool update_screen_take_close(void);

/**
 * @brief The line that says what the release key says about an image:
 *        UPS_SIGNED, or UPS_HEAD and the reason, UPS_NONE or UPS_BAD, in
 *        the operator's language.
 * @param s   the verdict
 * @param out takes the line, terminated
 * @param n   bytes of @p out
 */
void update_sig_text(fw_sig_t s, char *out, size_t n);

/**
 * @brief True once the second hold, INSTALL ANYWAY, completed on an
 *        UNSIGNED image; cleared when read.
 *
 * @return true once
 */
bool update_screen_take_go(void);

/**
 * @brief True once CANCEL was tapped on a download; cleared when read.
 *
 * @return true once
 */
bool update_screen_take_cancel(void);

/** @brief Repaint PANEL UPDATE on the next frame. */
void update_screen_invalidate(void);

/**
 * @brief The PANEL UPDATE screen, for the router.
 * @return The screen.
 */
const ui_screen_t *update_screen(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_WIFI_SCREEN_H */
