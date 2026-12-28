# Where rcbench stands

This page records the implementation, remaining work and design decisions.
`tools/check_docs.py` checks the named suites, the compile table and the links
against the source tree.

The [subsystem status](#state) separates implementation and host tests from
hardware measurements. The [open items](#open-items) identify the evidence or
implementation still needed. See [tests and CI](#tests-and-ci) for the test
coverage and [constraints](#constraints) for the design limits.

[README.md](README.md) is the front page; the
[wiki](https://github.com/subtilitas/rcbench/wiki) is the manual.

## Architecture

The IOmcu (RP2350) handles output timing and measurement. The panel
(ESP32-P4 on the Waveshare ESP32-P4 7B) handles the interface, storage,
network access and its safety heartbeat. Its peripherals are a
1024x600 MIPI DSI (Mobile Industry Processor Interface, Display Serial
Interface) display with an EK79007 controller, GT911 touch, the SD card on
SDMMC (the SD/MMC host) with 4 data lines, Wi-Fi through the board's ESP32-C6
over SDIO (Secure Digital input/output), CAN on TWAI (Two-Wire Automotive
Interface) GPIO22 (TX) and GPIO21 (RX) and the heartbeat on IO28. The
ESP32-S3 panel's last release line is 0.22 ([README](README.md)).

Bit timing, GCR (group-coded recording) decoding, receiver framing and pulse
capture run on the IOmcu. The link carries commands, register values,
measurement results and programming data; it does not time the physical
output signals.

| | Panel | IOmcu |
| --- | :---: | :---: |
| UI, touch, screens, settings, SD card | yes | |
| Stop | drives the heartbeat line; sends the STOP command | honours the line; times out the link |
| Servo outputs, PPM (pulse-position modulation), DShot, bidirectional DShot | | yes |
| Receiver buses: S.BUS, iBUS, SUMD, CRSF, EX Bus, SRXL2 (iBUS and SRXL2: bytes only) | | yes |
| One-wire programming | | yes |
| Current, voltage, rpm (revolutions per minute), temperature | | yes |
| Balancing arithmetic, plots, verdicts | yes | |
| Power path, current limiting, protection | | yes |
| CAN | TWAI, the ESP32-P4's CAN controller | XL2515 over SPI (Serial Peripheral Interface) |

The accelerometer and the index sensor for balancing are on a third board, the
wireless [balance node](docs/Nodes.md#the-balance-node). Its reports reach the
panel over Bluetooth LE.

**Link.** Classic CAN at 1Mbit/s. A 29-bit identifier carries priority, op,
page, offset and count; a frame carries up to four registers; the transport
does no reassembly; the IOmcu transmits only when asked. Worst-case
payload 52kB/s against 12 to 30kB/s of expected traffic. Protocol version
4.61. A request whose answer is lost is sent once more after 50ms.
[Reference](docs/Link.md).

**Safety.** The panel's control task drives GPIO28 (`PANEL_HEARTBEAT_PIN`, IO28 of header P3) from the core that does
not draw. The task runs every 5ms; the line edges every 20ms
(`HEARTBEAT_PERIOD_MS`). The IOmcu's
outputs are to be gated by a retriggerable monostable with a window of about
150ms, and the line is checked in firmware (4 to 150ms between edges, four
good intervals before it is trusted). The IOmcu fails safe after 200ms
of link silence; the panel escalates after 1s. The IOmcu starts with an
arm latch set, sets it again on link silence and on a distrusted heartbeat,
and releases it only on a CLEAR; the panel latches a stop when the link goes
quiet while the bench is ARMED. One touch of STOP
latches it, ARM and every ON are refused while it stands, and a hold of 2s
on one unbroken contact resets it once the IOmcu reports everything off;
the bench stays SAFE. One state machine carries the reset out, host-tested
on its own and over the wire with an IOmcu that confirms and one that never
does ([STOP: stop and reset](docs/Stop.md), `test_arming_owner`, `test_rx_cancel`, `test_stop_latch`,
`test_stop_latch_confirm`, `test_stop_hold`, `test_safety_gate`). The RP2350's watchdog resets an
IOmcu whose core 0 does not pass its main loop for 500ms: the reset releases
every pad, the start after it switches a PD mini left on off, and STATUS
fault bit 7 reports it to the panel, which shows `IOMCU RESTARTED
(WATCHDOG)`. The watchdog is fed at the top of a pass and right before
every flash window, enabled at the first pass, after the BUY on a trial
boot, and never in the bench console build; with the datasheet maxima of
the module's flash (Puya P25Q32SH: 30ms a sector erase, 2.5ms a page) the
longest time between two feeds sums to 108,250us (`loop_watch.h`,
`test_loop_watch`, `test_reset_cause`). [Reference](docs/Safety.md).

**Outputs.** Every output is a channel (0 to 1000 of its own travel) with a
role (throttle or surface) rendered by a driver from a table (PWM (pulse-width
modulation), PPM, DShot, bidirectional DShot, S.BUS). The switch to ARMED, clamping, slew and the
silence timeout are implemented once, in `shared/outputs/`, and used by both
processors. The role is what a screen's command looks for: the MOTOR & ESC
throttle commands every channel bound as a throttle, so an ESC on a bound pin
follows the slider and a servo beside it does not. On the wire: the
`CHANNELS`, `CHAN_CFG` and `OUTPUTS` pages. The
pin is in the slot, not in the firmware: the IOmcu refuses the pins it
must not drive and binds the rest as they arrive. A bank in ARMED drives every
bound pin whether or not anything commands it: a channel nobody has commanded
for 500ms is rendered at its role's rest, which for a surface is the midpoint
of that channel's own endpoints: 1500us across the default 1000 to 2000us,
and 760us across the 660 to 860us of a narrow servo. The timeout moves the
channel to that rest and leaves the pin driving; switching to SAFE is what stops it.
[Reference](docs/DShot.md).

**Measured or modelled.** An IOmcu that answers reports only what it
measures, with a valid bit per quantity and no `SIMULATED` flag. The panel
models the whole bench when nothing answers, and marks that with the
watermark. The two never appear on one screen.

**More than one IOmcu.** The IOmcu reports which board it is in
the identity page's hardware register, and the panel offers that board's pins
and no other. An unknown board exposes no selectable pins: every pin stays reserved to
avoid driving a safety signal through an incorrect pin map.
Changing board clears any selection, because a pin index belongs to one
board's catalogue. A board whose outputs are soldered is shown rather than
offered.

**The output binding lives on the IOmcu.** A binding describes wiring,
and the panel is not the board the wires are in. The IOmcu keeps the
`OUTPUTS` and `CHAN_CFG` pages in its own flash and restores them at boot; the
panel stores none of it and reads the page back when the link comes up.
Restoring configures the outputs and does not drive them: every driver is
gated on the bank being ARMED, which the IOmcu grants only while the ARM
register is set, the link is out of failsafe, the heartbeat is trusted and the
arm latch a start sets has been released by a CLEAR --
and channel commands are not restored, so a bench never comes back holding the
throttle it was last given.
The save waits for the bank to stop driving and then for a gap in the
traffic, because writing flash stops the core answering: two sectors hold sixteen 512-byte record slots, eight per sector. One
sector erase is needed per eight saves and runs in a gap before the save
that needs it (`OUT_STORE_SLOT_BYTES` in `out_store_rec.h`).

## State

### Rasteriser, fonts, touch mapping, theme, widgets, icons, router

Built and tested; text is UTF-8, one cell a code point, and the six text faces carry °, Ä Ö
Ü ß ä ö ü and Ω.

### Interface language

Built and tested on the host: English and German, chosen by SETUP's Language and applied on
the next frame without a restart. Every translated string is an entry in
`shared/text/include/ui_text.def` with its English and its German side by side, and a German
entry of `NULL` shows the English. `render_ui.py --fit` draws every view in both languages
and fails on a German string that overflows; `test_text` holds the rest.
[Reference](docs/Language.md).

### Settings model and screen

Built and tested on the host. The panel loads and saves the values in NVS (non-volatile
storage) through `firmware/panel/components/settings_nvs/`. The home tag that leaves SETUP
with values unsaved opens a warning listing each change against the stored copy, with SAVE,
DISCARD (refused while ARMED) and STAY; no route the panel takes by itself is held
(`test_settings`). A tap on a number's value opens the keypad, on SETUP's lists, ESC STICK's
TIMING, BALANCE's blade count and SERVO's TRIM (signed, with a `+/-` key) as on SUPPLY,
SERVO, MOTOR & ESC and the servo programmer; its OK sets the value through `settings_set()`,
the call the `-` and `+` keys end in, and refuses a value outside the range, naming the
range, or one the keys never reach, naming the reason in place of the range until the next
key (`shared/ui/controls/ui_setting_keypad.c`, `test_settings_keypad`, `test_esc_stick_panel_keypad`,
`test_servo_trim_keypad`, `test_keypad_sign`, `test_balance`; `test_setting_keypad_eq` types
every one of the 149,555 values `-` and `+` reach and finds each stored bit for bit as
stepped).

Every keypad row is held to one check: its title, unit, range and digits as it opens, a
value past the range refused with the row unchanged, CANCEL leaving it unchanged, and OK
setting it; on SETUP the rows are read from the schema (38: PANEL 4, SENSORS 34), on TIMING
(14), MOTOR & ESC's settings list (8), SUPPLY (2 set points, 7 list rows), SERVO (20) and the servo
programmer (11 fields, 3 MORE entries), and each suite checks that every number of its
schema category has a row (`test_keypad_rows_setup`, `test_keypad_rows_stick`,
`test_keypad_rows_motor`, `test_keypad_rows_supply`, `test_keypad_rows_servo`,
`test_keypad_rows_kst`, over `test/host/keypad_rows_rig.h`). MOTOR & ESC's throttle `-1` and
`+1` keys open no keypad: they act while ARMED only, and a typed throttle is a jump.

The settings backup is built and tested on the host and linked into the panel build. SETUP > SD CARD's Save settings writes the stored settings as
`BENCH/SETUP/SETTINGS.TXT`; each save to NVS with a card mounted writes `AUTO1.TXT` and moves
the older copies to `AUTO2.TXT` and `AUTO3.TXT`, on the logger task (`firmware/panel/main/panel_sbk.c`).
Load settings opens BACKUP: the files with date and panel version, HOLD 2s TO LOAD, refused
lines listed with line number, key and code. The file is text format 1, every schema setting and every string
(the IMU, Dial and node bindings among them), without the Wi-Fi secrets
(`shared/settings/settings_file.c`, `settings_backup.c`, `shared/ui/setup/sbk_ctl.c`;
`test_settings_file`, `test_settings_backup`, `test_sbk_screen`: every setting and string
round trip, format versions, refused lines, rotation, the offer's conditions, no card, a full
card, the hold at 1999 and 2000ms). [Reference](docs/Screens-setup.md#sd-card-the-settings-backup).

### CSV (comma-separated values) and number parsing, log viewer

Built and tested against the fixture corpus; every report, `ATESTnnn.TXT` beside its CSV or
without it, `LIMITnnn.TXT` and the `SERVOnnn.TXT` of 0.21.0 and older, is listed by its
number after its run's CSV and opens in the text viewer FILES hosts, by the rule FILES
labels a report by (`log_select_lists()` in `shared/ui/logs/log_select.c`,
`test_logview_report`); FILES' OPEN on each in ROOT, USER and BENCH opens it in the same
viewer, a CSV file there on LOGS' tab (`test_files_open`); the viewer
(`shared/ui/files/text_view.c`) shows a file of up to 1MiB with the bench's words in colour,
SMALL, the page keys, the drag and the scroll bar at their ends, and refuses a file over
1MiB, with a NUL byte in its first 4KiB or over 65,536 line ends (`test_files_view`); a row
shows the name, cut at 60 characters, the date as FILES INFO writes it in the zone in force,
empty for a 1980 stamp or none, and the size, each in its box in English and German
(`test_logview_row`); the card's walk hands on each entry's FAT stamp, read as
`storage_stat()` reads it (`test_storage`); the panel's walk of a folder (`panel_card.c`) is
not host-tested.

### Logger

Built: a run is written while ARMED, or while the supply's output is on with the bench SAFE,
in the format the viewer reads. The log of a bench in ARMED has one row per sample the
control task takes (an answered BENCH read with the link up, a 50ms model step with it down)
and its time column is the wall time since the switch to ARMED; a MOTOR file writes
`throttle (%)` after `rpm` to 0.1%: the THROTTLE in force at the IOmcu when the sample was
read, the last one it acknowledged and 0 under an ARM of 0 or of the surfaces alone, or with
the link down the throttle the model runs at (`bench_throttle_t`, `bench_state_set_throttle()`
in `shared/bench/bench_state.c`; host-tested in `test_log_throttle`, with a file without the
column read as before; the panel's calls in `panel_poll.c` and `panel_link.c` are not
host-tested); a run armed from SERVO takes
`voltage`, `current`, `power`, `charge` and `energy` from the servo rail's meter (the
INA3221 channel's newest window while it is the meter, the supply's last reading otherwise)
and the panel's count of it since the arm, has no `throttle` column, and writes `pulse (us)`
and `angle (deg)` before `source`: the pulse shown in COMMANDED and the angle from the selected AS5600 or IMU shown in MEASURED, handed from the
render side in one atomic word; a figure whose source is not the row's is an empty cell
(`log_writer_servo_row()`, `log_rail_take()`, `log_rail_take_ina()`, `log_rail_count()`,
`log_servo_pack()` in `shared/bench/log_writer.c`, `servo_screen_log_pulse()`,
`servo_screen_log_angle()`; host-tested in `test_servo_runlog`, `test_servo_runlog_cols` and
`test_servo_log_figures`; the panel's calls in `panel_poll.c` and `panel_frame.c` are not
host-tested); LOGS reads up to 26 columns and opens a SERVO file with `pulse`, `angle`,
`current` and `voltage` chosen (`log_fields_picks()`, `test_servo_runlog_cols`); a poll that
brings more than one INA3221 window writes one row for each, the sample in the last; the
rule is `shared/bench/log_cadence.c`, host-tested in `test_log_cadence` against a model of
the control task's pass grid and in `test_logwriter` against the modelled INA3221 through
the IOmcu's pages.

A file goes to one of two folders and is named by what started it: `BENCH/LOGS` holds
`SERVOnnn` for an arm from SERVO, `MOTORnnn` for an arm from MOTOR & ESC or ESC STICK and
`SUPPLnnn` for a supply run; `USER/LOGS` holds `ATESTnnn` for the automatic test and
`LIMITnnn` for the limit run; the `BENCHnnn`, `ESCnnn` and `SERVOnnn` runs of firmware
0.21.0 and older stay in the root and stay readable. Each folder is made one level at a time
on its first write, and its numbers are one series across every name in it, read by one walk
and probed name by name before each take (`shared/logfile/log_name.c`,
`shared/logfile/log_take.c`, host-tested in `test_log_name` and `test_log_take`).
A name may carry a label behind its number, `MOTOR042_kv1200.CSV` (`log_name_label()`, up to
46 bytes behind a five-letter prefix); every prefix reads it as the same run, so its kind,
its rank in LOGS and its number in the series hold (`test_log_name`, `test_log_take`,
`test_fm_tree`).

SETUP > SD CARD switches each folder's writing off (Auto logs, User logs;
`test_log_cadence`, `test_servo_test_panel`, `test_servo_limit_panel`) and sets each folder
(Auto log folder, User log folder: 1 or 2 folders of up to 8 characters,
`card_folder_check()` in `shared/logfile/card_tree.c`; `test_card_tree`, `test_keypad`,
`test_settings_folders`); a changed folder takes the next file and numbers from what it
holds (`log_series_follow()`, `test_log_take`), and LOGS lists the folders set
(`test_logview_tabs`). The logger's copy of the folders and the open markers' folders, under
a spinlock in `panel_log.c`, are not host-tested. The bench's own files are under `BENCH`
too: the fault log `BENCH/RCBENCH.LOG`, written whatever SETUP > SD CARD says and held to
1MiB with the full file kept as `BENCH/RCBENCH.OLD` (`shared/logfile/fault_log.c`,
`test_fault_log`), the ESC profiles read from `BENCH/ESC/CONF` and the servo files and the
write record in `BENCH/KST/CONF`; each folder is made one level at a time
(`shared/logfile/card_tree.c`, `test_card_tree`).

The folders `ESC` and `KST` and the root's `RCBENCH.LOG` of 0.21.0 and older are not read.
An automatic servo test's CSV and report take the next number of `USER/LOGS`, and the bench
log writes no row while the test runs (`log_cadence_bench_run()`): its time column steps
over the test. The card is written by the `runlog` task, not by the control task that beats
the safety line, and the file is committed every 20 rows or 1000ms of run, so a power cut
mid-run costs that much of it plus whatever the queue to that task holds: under 1.0s while
the card keeps up, 84 rows and 4.20s at 20Hz with the queue full.

A row the cut stops part way through has no line feed; the reader leaves it out and reports
it (`log_analysis_t.cut_row`), host-tested at every cut position of a row in
`test_logwriter`.

RENAME LOG on MOTOR & ESC gives the MOTOR log closed since power-on a label behind its
number, a FILES rename (`fm_logname_run()` in `shared/files/fm_logname.c`, `test_fm_logname`:
a taken name, a log renamed elsewhere, the card pulled or swapped, ARMED, a log open, a full
or write-protected card, a label too long or with a mark FAT refuses). The button and its
keyboard (`shared/ui/motor/motor_logname.c`, `test_motor_logname`): dimmed with its reason, the
keyboard over ARM, closed by the home tag and by the bench leaving SAFE, one request per OK.
The panel's record of the log and the rename on the logger task under the card's job lock
(`firmware/panel/main/panel_log.c`, `panel_log_rename.c`) are not host-tested; not run on a
panel.

### File manager: FILES

Built and tested on the host (`shared/ui/files/files_screen.c`, `files_draw.c`, `files_events.c`,
`shared/files/fm_req.c`; `test_fm_req`, `test_files_screen`, `test_files_ops`,
`test_files_open`, `test_files_layout`, `test_files_rescan`): two panes over the SD card,
COPY, MOVE, RENAME, DELETE (a run's CSV with its report), NEW folder and empty text file,
INFO, paging of 48 entries, entries not listed counted; writes only while SAFE with no log
file open (`fm_gate()`), the bench's folders, the servo programmer's record and the files
the logger writes refused by `fm_rules.c`; a copy stops before its next 16KiB chunk on
CANCEL, ARMED or a run that starts logging. Opens from LOGS and from SETUP; OPEN hands a CSV
file in LOGS' three folders to LOGS and opens a text file, a report among them, in the
read-only text viewer. The name keyboard of RENAME, NEW and the screenshot popup edits at a
cursor (`shared/ui/controls/ui_textkey_cursor.c`; `test_textkey_cursor`, `test_files_ops`): `<-` and
`->`, a tap in the field, typing and DEL at the cursor, a window of 48 characters that
follows it, RENAME of a file starting before the last full stop.

A labelled servo's folders (`test_fm_servo`, `test_files_open`, `test_wa_api`,
`test_wa_api_write`): `Servos` and each id folder in it are the place SERVO, with no RENAME,
MOVE or DELETE, DELETE also when empty; a folder that is no id and every file inside stay
free; `limit run_000.csv` to `servo run_999.csv` and their reports are runs and reports in an
id folder only; OPEN on a CSV there opens LOGS, read from that folder, in the import view
(LOGS' presets follow main's names). A file the
logger has open in an id folder is busy as `log_marks_busy()` reads the marks; the marks of a
servo folder's runs come with the filing slice.

The requests run on the panel's task `cardjob` (`firmware/panel/main/panel_files.c`), not
host-tested; after each job the logger forgets its folders' numbering
(`log_series_forget_all()` in `shared/logfile/log_take.c`, `test_log_take`), so its next
take walks the folder; not run on a panel: the copy rate (logged on the console after each
copy), the stack left on `cardjob` and the times of files the panel writes are not measured.
The text editor (`shared/ui/files/text_view_keys.c`, the keyboard's editor mode in `ui_textkey.c`;
`test_files_edit`, `test_files_save`, `test_textkey_editor`, `test_textkey_see`) types into
a file of up to 1MiB and 65,536 line ends and saves it through `<name>.NEW`
(`fm_job_save()`), SAVE shut while ARMED or a run is logged; a changed KST file loses its
checksum line on SAVE and loads in the servo programmer as edited (`test_files_save`,
through `kst_file_parse()` and `kst_file_load()`); SAVE compares the file's CRC-32 with the
file as opened or last saved and writes nothing over a file the Wi-Fi page changed since,
asking STAY, READ AGAIN or OVERWRITE behind a 2s hold, which compares with the file the
refusal found (`test_files_changed`, `test_fm_match`); REVERT and the home tag ask before
unsaved text goes; its keyboard has no digit row and leaves 8 rows of the text over it, and
SETUP's Keyboard see-through lets the text show through it at 25% or 50%; the typing rate on
the panel is not measured.

[Files](docs/Screens-bench.md#files).

### Board, display, GT911, SD card

Built; the panel boots and reports each step on the splash. SETUP > PANEL's Screen rotation
180° turns the picture in the flush: the screens draw into one of two logical buffers (2 x
1,228,800 bytes of PSRAM), and each flip copies what the frame drew, at most 8 rectangles of
16-row bands, into the frame buffer turned, through the ESP32-P4's PPA (pixel-processing
accelerator), with the DIG-734 workaround on for every copy
(`firmware/panel/ppa_dig734.cmake`). The glass's touch map turns by the flag the flip sets
once the turned frame is on the glass, x' = 1023 - x, y' = 599 - y; the touch injector's
contacts keep logical pixels.

A flip whose copies take longer than 50ms or fail sends its frame unturned, and picture and
touch stay NORMAL until the next start, with an alert on the band. The row is held while
ARMED. The EK79007's scan direction (DCS command 0x36) is held by its PINCTL strap on this
board and turns nothing (`test_gfx_damage`, `test_gfx_turn`, `test_touch_map`,
`test_settings`, `test_settings_screen`).

### Panel firmware update and card files over Wi-Fi

Built and host-tested (`shared/fwupdate/`, `shared/webaccess/`, `test_wifi_screen`,
`test_wifi_kept`, `test_wifi_layout`); the panel side is
`firmware/panel/components/wifi_access/` and `fw_ota/`. A panel install and the IOmcu's
update exclude each other (`fw_gate()`, `fw_coproc_may_start()`, `test_fw_install`): the
install waits while the IOmcu's update or BUY runs, and an IOmcu offer opens UPDATES and its
START is taken only with the radio wholly off and no install under way. A new build's first
start is kept once every task has run a pass and a frame is on the display, or 30s after the
start with the screen loop running (`fw_trial.h`, `test_fw_trial`); a reset before that goes
back to the build before it, which reports it from the restart note the install keeps in NVS
(`fw_note_write()`, `fw_boot_settle()`, `test_fw_install`; the NVS calls in `fw_ota.c` are
not host-tested). Beside it the run note keeps an update run across a restart: written after a
complete install and after a C6 update, read once per start, 2 openings at most, erased on a
version mismatch or a corrupt entry (`fw_run.h`, `test_fw_run`). While a run stands UPDATES
opens by itself once per start under the conditions an IOmcu offer opens it under, once when
both are due, the band names what holds it back with one line per frame, the start-up check waits, and the run ends on the home tag or with no step left, not
while the C6's restart is due (`upd_run.h`, `test_upd_run`: both restarts over a store in
memory, a power cut before step 2, a rollback; `panel_updrun.c` feeds it on the panel).

The release signature of the panel's own image (ECDSA P-256 over SHA-256, `<image>.sig`) is
verified with Mbed TLS 4.1.0 (`fw_sign.c`, `test_fw_sign`: 48 signatures made by openssl,
another key, every flipped image bit position tried, cut and padded signatures, DER forms out
of shape, a P-384 key, the committed release key). The Wi-Fi page sends an optional `.sig`
with the upload (`test_wa_page`), a download fetches it after the image (`test_wa_fetch_sig`:
404, sizes 7, 8, 72 and 73 bytes, a broken connection, STOP and the budget during the
signature), and the question and PANEL UPDATE show the verdict (`test_update_sig`). An image
without a valid signature installs with the one hold and a warning; `RCBENCH_SIGN_ENFORCE=1`
adds the second hold INSTALL ANYWAY (`test_fw_sig`, built a second time with the switch at
1). The release workflow
signs every image and verifies every signature against the committed key
(`tools/sign_images.sh`, `test/tools/test_sign_images.py`).

On the ESP32-P4 the radio is the board's ESP32-C6 on SDIO through `esp_wifi_remote` and
`esp_hosted` (`components/c6_link`, [Wi-Fi through the
ESP32-C6](docs/C6.md#wi-fi-through-the-esp32-c6)). Measured on a home network on
2026-10-23, panel build 408c43bd: a download of a 16MiB file at 688-757kB/s, the card read
and the radio together, not separated; an upload of a 2.56MB image to `/update` at
556-599kB/s; a ping average of 14.6ms; no SDIO error and 60fps during the downloads. The
page, 18.9kB with its card listing, took 4.54s to arrive, about 4.2kB/s: a current
limitation whose cause is not measured. The file API (`/api/status`, `/api/list`,
`/api/info`, `/api/file` reads, `shared/webaccess/wa_api.c`, `wifi_files.c`; PUT
`/api/file`, `/api/mkdir`, `/api/rename`, `/api/delete` writes through FILES' jobs,
`wa_api_write.c`, `wifi_write.c`) is host-tested over a card in memory (`test_wa_api`,
`test_wa_api_file`, `test_wa_api_write`, `test_fm_match` for the `If-Match` compare;
`test_wa_send` for the body of a refused request); SETUP > SD CARD > Browser writes (OPEN,
ACCESS CODE, HOLD, OFF) and the hold on WI-FI are host-tested in `test_wa_api` and
`test_wifi_screen`.

The depth of the server's stack with a card read or a 1MiB write on it, the internal RAM a
write takes and the rate of `/api/file` are not measured. The page's file manager
(`shared/webaccess/web/`, `wa_app.c`) shows the card in two panes through it and a text file
read-only, coloured by FILES' rules, and edits a text file in the browser (`edit.js`): SAVE
with `If-Match`, the file's line ends and BOM kept, a KST file's checksum lines taken out;
`test_wa_page` holds its texts and data, `test_wa_hl` with `check_wa_hl.py` holds its
JavaScript highlighter to `text_hl_line()` under node, and `test_wa_edit` with
`check_wa_edit.py` holds the editor's line ends, BOM, limits and checksum rule to the
panel's and runs its save (If-Match, 412, the limits), OVERWRITE's 2s hold and refusals, and
its unsaved question under node; `check_wa_write.py` runs `write.js` under node over a
stand-in for the document and the panel: a write sent again after the access code, its late
answer, REPLACE's ETag from `/api/info`. `test/web/files.spec.ts` runs the page in Chromium, the
editor's text box and the hold on OVERWRITE among it; the browser's leave question is not run
by any test.

The page is 67,601 bytes in English and 68,185 in German on an empty card; its load time on a
panel is not measured. Not measured: the range, the time of
an erase and a write, what the glass shows during an erase, the free internal heap with the
radio and the display up, a scan and the C6's firmware version.
[Wi-Fi](docs/Screens-setup.md#wi-fi), [migration](docs/FirstRun.md#1-flash-both-boards).

### Release check, reminder and download from GitHub

Built and host-tested: the strict reading of the release tag, the redirects and `SHA256SUMS`
(`shared/fwupdate/fw_release.c`, `test_fw_release`), the scan of GitHub's API answer for the
highest of its 5 newest releases and the rule that offers only a newer release
(`test_fw_release_scan`), release candidates (`vMAJOR.MINOR.PATCH-rcN`): their tags, their
order below the final release and their names (`shared/fwupdate/fw_version.c`,
`test_fw_version_rc`), answers of GitHub's shape up to the bound of 1,310,720
bytes and past it (`test_wa_fetch_size`), the check and the download with their budgets, aborts and a
scripted HTTP client (`shared/webaccess/wa_fetch.c`, `test_wa_fetch`), RELEASES' two
channels and GitHub's request limit (`test_wa_fetch_channel`), a job's task that outlives
the radio in a name lookup (`test_wa_fetch_task`), UPDATES, the reminder and the
download's screen (`shared/ui/update/upd_screen.c`, `shared/ui/update/upd_remind.c`, `test_upd_screen`),
and SINGLE UPDATES, opened from OPTIONS: BACK, the home tag, leaving, one press at a time
and the rows' rectangles (`shared/ui/update/upd_single.c`, `test_upd_single`). The panel side is
`wifi_access_fetch_*()` over esp_http_client in `firmware/panel/components/wifi_access/`.
Not run on a panel or against GitHub: the API request of RELEASES on TESTING, the TLS
(transport layer security) handshakes, the durations of the check and the download, and the
free internal heap while a TLS connection runs are not measured.

[Updates](docs/Screens-setup.md#updates).

### Wall clock and time zone

Built and host-tested (`shared/clock/wall_clock.c`, `test_wall_clock`): the panel board has
no RTC (real-time clock) chip, so the clock starts unset at each power-on and a software
restart keeps it. Each join of the home network asks `pool.ntp.org` once, for at most
30000ms (`firmware/panel/components/wifi_access/wifi_ntp.c`); a join that ends for OFF, its
release check's own end or the idle time-out while the request asks keeps the radio up for
it, 30000ms from the request at most, and every other end takes the radio down at once
(`wa_lingers()`, `wall_ntp_holds()`). FAT stamps are local time at the write and do not move
with a later zone change.

SETUP > PANEL's Time zone (10 zones, BERLIN by default) applies to FatFs's stamps, FILES
INFO, the Wi-Fi page and the ZIP file; a 1980 stamp reads `not known` on INFO and empty on
the page ([Building](docs/Building.md#the-panels-clock)).

### Shell: band, router, splash, menu, simulation watermark

Built; the router repaints the band in a framebuffer only when what it shows changes there,
and every frame over a simulated bench (`ui_band_key()`, `test_frame_work`).

### Screen guide

Built and tested on the host (`shared/ui/frame/ui_help.c`, the router's guide in `ui_router.c`;
`test_help_router`, `test_help_pages`): "?" in the band opens numbered marks and a dock with
up to 5 controls a page, 3 rows each. The menu has 4 pages. SERVO has 12 pages over its
tasks and OPTIONS' pages with 47 items (`shared/ui/servo/servo_guide.c`), SUPPLY 3 with 12 items
on LIVE and the settings list's 2 with 7 (`shared/ui/supply/supply_guide.c`, `ui_setlist.c`);
`test_help_guides` holds them. KST and HITEC add their session's pages before the READY
card's: the SERVO tab's two with 5 items each and a tab of values' one with 2 to 4
(`servo_guide.c`; `test_help_guides`, `test_kst_panel_screen`, `test_hitec_panel_move`).
A page whose dock would cover OUTPUT OFF, STOP TEST or STOP
RUN is not offered while that control shows; SUPPLY's OUTPUT OFF, in the footer's middle
slot, lies under either dock, so SUPPLY offers no page while its output is on. OUTPUTS, SETUP,
LOGS and FILES have 20 pages over 11 states (`help_outputs.c`, `help_setup.c`, `help_logs.c`,
`help_files.c`; `test_help_outputs`, `test_help_setup`, `test_help_logs`, `test_help_files`).
WI-FI has 3 pages with the radio off and 1 or 2 with it on, UPDATES 2, its OPTIONS
list's 2, SINGLE UPDATES 2 and the wireless devices' page 1 (`help_wifi.c`, `help_upd.c`; `test_help_net`). MOTOR & ESC has 2 pages on LIVE
and 2 on PROGRAM's list with 9 items each, and the OPTIONS
list's 2 (`shared/ui/motor/motor_guide.c`; `test_help_motor`); none unless the bench is SAFE, as
either dock covers part of DISARM. ESC STICK has 2 pages on its list and 2 on a profile, the
note that says why RUN does not start among them (`shared/ui/prog_esc/esc_stick_guide.c`;
`test_help_stick`); none while a run is under way or its result shows. RECEIVER has 2
pages over each of its tabs, SERVO NODE 2 over each of its 7 tabs and the channel view and 3 on
TEST after a run (`shared/ui/receiver/help_receiver.c`, `shared/ui/servo_node/help_srvn.c`;
`test_help_receiver`, `test_help_srvn`); POWER has them only while the rail and every port are
off, as ALL PORTS OFF lies under either dock. The other screens have none yet.

### Screenshot

Built and tested on the host (`shared/ui/frame/ui_shot.c`, `shot_gate.c`, `shot_hold.c`,
`shared/files/png_enc.c`, `shot_file.c`; `test_shot`, `test_shot_popup`, `test_shot_file`,
`test_png_enc`, `png_enc_check` decodes with Python's zlib);
`firmware/panel/main/panel_shot.c` not host-tested. A 1000ms hold on the band's empty part
takes the frame at once in any bench state; the popup waits for `shot_gate()`. Run on a
panel: the copy (25.8 to 31.6ms), a save (5.3 to 6.3s alone) and its size (38,388 to
77,840B), 30 shots in a row. A second contact during a hold passed 6 of 6 checks on a panel.
Not run on a panel: no card in the slot, pixel equality with a rendered frame, a glass
contact together with an injector contact.

[Screenshot](docs/Screens.md#screenshot).

### Videos from storyboards

The storyboard renderer, its storyboards and the other video tools are in
the private Videos repository. They draw the panel's screens with this
tree's host renderers (`tools/render_ui.py`, `tools/render_dial.py`,
`test/host/render_screen.c`), which read the `RCBENCH_VIDEO_*`
environment variables, and build their RUDDER AUTO frames against
`test/host/` and `test/host/servo_rauto_kst_rig.h`. A render is not run
in CI.

### Dim after

Built and tested on the host (`shared/ui/frame/screen_dim.c`; `test_screen_dim`):
SETUP > PANEL's Dim after drops the backlight's PWM duty from 100% to 20% after 5 to
60min without a touch event, only while the screenshot gate finds the bench idle; a
frame that does not finds it lit at once. A line on its way to the card's fault log, which
the link report writes every 60s, does not count (`screen_dim_idle()`), nor does FAULT 01
(LINK_SILENT) alone, the IOmcu's report after a restart of the panel until the next ARM
(`shot_facts_t::no_lit_fault`); every other FAULT bit does. The console
prints `dim: after <min>min <dim|awake>, <s>s since <cause>, PWM <pct>%` every 300
frames (`screen_dim_line()`, `backlight_line()`). The press that wakes a dim screen reaches no
screen, except a press on STOP. The M5Stack Dial's input wakes it too
(`screen_dim_wake()`); on an idle bench the waking input does nothing else, while a HOLD on
a bench screen and every input on a busy bench act (`dial_dim_filter()`, `test_dial_nav`).
`firmware/panel/main/panel_render.c` sets the duty with
`board_backlight_percent()`; not host-tested. Not run on a panel: the dim, the wake,
the light 20% duty gives. [PANEL: Dim after](docs/Screens-setup.md#panel-dim-after).

### Motor & ESC (electronic speed controller) screen

Built; reads `bench_state` from the link or the simulator. ARM, DISARM, STOP and the
throttle are written to the IOmcu's control page at every 50ms poll while the link is up;
switching to ARMED writes CLEAR on its own, then ARM, THROTTLE and MOTOR_POLES in one frame,
and a NACK to either leaves the panel SAFE. The throttle changes only while ARMED: while
SAFE, the slider, its `-1` and `+1` steps and the rotary knob are refused and the value is
0%, which every switch to SAFE returns it to; both bench screens read the value's state
(OFF, ARMING, LIVE, LEAVING) from `ui_value_gate.h` (`test_motor_arm`, `test_value_state`;
host suite only).

MOTOR & ESC and SUPPLY end in the common footer (`shared/ui/controls/ui_footer.c`): the screen's name
with what it drives, the 2s hold, and OPTIONS, which opens the settings list
(`shared/ui/controls/ui_setlist.c`, SETUP's category list as a widget) only while the screen drives
nothing; the list closes when its screen goes live. SETUP draws its own list through the same
widget (`test_footer`, `test_setlist`, `test_motor_workbench`, `test_supply_pdmini`; host
suite only).

### Servo screen

Built; writes `CHAN_CFG` and `CHANNELS` over the link, the frame rate on `SERVO` to an IOmcu
speaking protocol 4.1, and a sweep (square, sine or triangle, run by the IOmcu) to one
speaking 4.2, which PAUSE holds (the button then reads PAUSED) and a tap on PAUSED carries
on from the phase it was held at on an IOmcu speaking 4.6 (`LINK_SV_RESUME`), and starts
over from the curve's beginning, with an alert, on an older one or one that refuses; SPEED's
row reads SPEED LIMITS THE SWEEP while SPEED is slower than the curve's fastest change. The
screen is a hub (`servo_hub.c`) of 8 tiles, LIVE, SWEEP, TEST, LIMIT RUN, RUDDER, RUDDER
AUTO, KST and HITEC, each opening a function screen of its own (`servo_fn.c`); the home tag
goes from a function screen to the hub and from the hub to the menu, and the hub drives
nothing (`test_servo_hub`). KST and HITEC are grey with their reason while the IOmcu does
not report the capability or another session holds the port, from one table
(`prog_registry.h`, `test_prog_registry`). Every function screen has the footer name and
port line, ARM and OPTIONS, and a PORT button over the right card that names the target as
`protocol pins` and opens the choice of OUTPUTS and the 4 programming ports, locked while ARMED or ARM
is asked, and while the programmer holds the port (`test_servo_port_button`,
`test_servo_workbench`). While SERVO NODE is ON the list adds the node's NODE S1 to NODE S9,
taken only from a linked board 4 node; a stored node target never falls back to the local
outputs, and the other function screens refuse ARM on it (`test_servo_node_target`).
LIVE, SWEEP and RUDDER drive a node port: ARM through the bench's one state with the node's
card, no CMD before the node's ARMED nor after a DISARM, STOP, error, link end, 300ms stale
stream or the node leaving ARMED, a CMD on change at most every 50ms and none 150ms old, the
pulse on the node channel's range, the card's 1000ms and 11000ms ends across the clock's wrap,
a sweep under 1000ms refused (`test_servo_node_link`); a servo run arming surfaces alone, the
render and Dial watches, sweep stops kept from a full ring, the pulse range of a new command
or session, a node ARM's touch check and the 100ms refresh of a held output
(`test_servo_node_run`); the port's checks in their order, its
readings dashed at 300ms, the READY rows of the node's rail and port and the SOURCE BENCH tap
(`test_servo_node_drive`); LIMIT RUN and RUDDER AUTO on a node port: the port's windows as
the meter, decision 4d's gap rule (149ms on time, 150ms late and riding, a second within
9999ms ending the run, 10000ms riding again, 300ms ending it), the node's stall rule asked for
the port alone and the panel's stop 2 windows past it, a session cut, a STOP, the link, a trip
and the node leaving ARMED each ending the run with SAFE, the port and the rail off, and each
end's report reason (`test_servo_node_steps`); a switch to ARMED taken at 11999ms going on,
one not taken ending the run at 12000ms, the meter's silence at 300ms on a node port and
200ms else (`test_servo_node_limrun`); TEST's hold handed to SERVO NODE > TEST on the port,
the gates' rows for the port, the stream and a rail outside 4.90 to 5.10V, the sequence's
12000ms wait for the node's card, and a node LIMIT RUN ended by a second late gap, a session
cut or the node leaving ARMED, each run started end to end through its hold, sequence and the
node's card, the report's node port, INA3221 channel and shunt (`test_servo_node_runs`); on a node
set up through OUTPUTS' and PROG's own writes, both runs from START to their end on S1 to
S9 through the programming port, a pin given to one owner in either order, the pin quiet after
a STOP, a lost link, a command cut or refused, a port not set up and a servo without a
programmer (`test_servo_node_start`), the run's pulse on the programming port, its set-up, the
command every 100ms, 400ms without one an error and 399ms none (`test_rio_pulse`); a run on a
node slot whose link carries KEEPALIVEs and no command, or lost its bond, ended as an error at
450ms, before the servo leaves its position at 500ms, at 4000ms with the servo at its rest, no
command sent after it; writes of 149ms, of 85ms with another write between, and one disturbance
within the node's 300ms ending nothing (`test_servo_node_gap`); SERVO NODE's TEST through the
controller with 1 to 9 ports on links of 5 to 145ms a write (`test_srvn_test_link`); one
hold per run: a second ARM inside the run taking no card, an ARM after the run's end, a STOP,
a latch, the link, the IOmcu, another central or other roles needing the card again, 29999ms
of SAFE keeping the grant and 30000ms ending it (`test_node_srv_grant`); a panel's grant bound
to its run, port, ARM value and set points, kept by its word through 300000ms of SAFE, ended by
30000ms without one, a word that differs, a STOP, the link, the IOmcu, APP MODE off and the bond's
end, a run's number taken once, and the acceptance without the card (`test_node_srv_grant`); the
node's RUN page with STOP on the press (`test_node_srv_view_run`, `test_node_srv_touch`); the first
central keeping the link and the second told (`test_nc_link`, `test_srv_node`); the run's ARMs as
SRV_RUN and its end once (`test_srv_node`); port references and their names at their widths
(`test_port_ref`). No list, page of rows or PORT list opens while a finger holds
another press on the screen or a session holds its port, and a page closes as the bench
goes live (`test_servo_list_guards`, `test_servo_settings_holds`). The lists' rows
read and step their values and name why a row takes no press (`test_servo_lists_rows`).
KST and HITEC put a READY card of PORT, the supply CONNECT switches and the servo read in
the output card's place, HITEC with SERIES under PORT, picked there and refused while the
session holds the port (`test_hitec_series_row`), and the session's WRITE n VALUES in the footer's middle slot in
place of ARM; their sessions have no CLOSE, the home tag is the way back
(`servo_prog_ready.c`, `test_kst_panel_frame`, `test_hitec_panel_frame`).
`test_kst_panel_gate` and `test_hitec_panel_gate` run the write gate around WRITE n VALUES'
2s hold: the gate opens for the one operation a hold sends and shuts when the operation is
refused or ends, a finger leaving, the home tag or dropped edits end the hold, and a press on
a tab outlives the session leaving its state until the next tick ends it.

The hub's OPTIONS list sets the type (STANDARD PWM, NARROW 760, WIDE, HELI CYCLIC, HELI
TAIL 760), the frame rate, the pulse widths, trim, travel and reverse for the session under
OUTPUT, and the device under test in NVS; SWEEP's list sets its curve; each run's settings
open from its card on TEST and LIMIT RUN, and SUPPLY's caps show there read-only; a heli type or a rate above 60Hz is applied
only through a warning held for 2s, and every restart is STANDARD PWM at 50Hz. The right
card shows the servo rail as its meter reads it (`servo_source.h`), in the CURRENT row, on
the line over the plot and in the plot: CH1's 50ms windows under the name `INA3221 CH1`
while the INA3221 is the meter, the supply's samples under `PD MINI` otherwise.

The PD mini's samples show when SETUP enables it, `supply_sim_t`'s with a SIMULATED pill if
not. A current is signed and shown in hundredths of an amp, a window with a sample at an end
of the range in the warning colour, a reading that did not arrive as dashes; the row's value
is repainted by itself when its digits or colour change (`test_servo_meter`; host suite
only). HOLD 2s: ARM + START in TEST's footer arms the bench and runs the automatic test
(`shared/servo/servo_test.c`, the sequence `servo_test_ready.c` and `servo_start_seq.c`), the
READY card naming each part that refuses it, every end of a run SAFE (`test_servo_test_ready`):
the supply stepped through 4.8 and 6.0V, and 7.4 and 8.4V with HV SERVO on (session only,
through the HV warning's 2s hold), idle, moving and holding current and the travel time at
each, a brown-out walk from 5.0V, or the cap if lower, down by STEP to LOWEST VOLTAGE (0.1
to 1.0V and 2.0 to 4.8V, 0.2V and 3.0V by default, up to 31 voltages; set under BROWN-OUT
on TEST's 21-row OPTIONS list and kept in NVS; `test_servo_brownout` at the ranges' ends, a
floor off the grid, at or above the start and under the supply's lowest set point, a cap
under 5.0V; `test_servo_brownout_page` for the list's rows, their keypads and the heading's
walk line, the settings over a restart and a run started from the screen; `test_servo_test_list`
for the three live heading lines, NO STEP CHOSEN and a step outside the supply's caps in the
warning colour, the locked rows and the reason each gives, SAVE and DISCARD), and `ATESTnnn.CSV`
and `ATESTnnn.TXT` written to `USER/LOGS` by the `runlog` task.

A run reads one meter from its start to its end, the servo rail's at that start: the PD
mini's readings, or, while the INA3221 is the meter and the supply is the PD mini, CH1's
50ms windows (mean current, the highest and lowest 1ms sample, the bus voltage at the load
side of the shunt and its lowest sample), with the supply read for its state only
(`test_servo_test_win` and `test_servo_test_win_read` with windows given by hand,
`test_servo_test_win_chain` through the modelled INA3221, the IOmcu's schedule and pages,
`sense_link` and `servo_source`). A run on the INA3221 ends ABORTED when the INA3221 stops
being the meter or no window arrives for 200ms (`SERVO_TEST_WIN_STALE_MS`, 199, 200 and
201ms and the millis wrap in `test_servo_test_win`), and never goes on with the PD mini.

Currents are compared by magnitude in whole mA; the supply in constant current for 1000ms
ends a run whatever Stall threshold is, and a Stall threshold at or above the current limit or the
INA3221's range is said on the automatic test's card and in the report. Movement is a
reading max(0.020A, 3 x the idle readings' standard deviation) from the level before the
command; a move with none is unseen, neither timed nor late, and a run with unseen moves and
nothing failed reads NOT MEASURABLE. On the PD mini, whose readings lag about 0.3s and
repeat, and on the INA3221's windows, from which the panel times a move to 50ms, every
travel time is an upper bound and TRAVEL TIME is reported, not checked.

STOP, a switch to SAFE, link loss, the supply and the operator end a run with the output off
and a report marked ABORTED. A position is taken only while ARMED: while SAFE, the dial, the
rotary knob, CENTER and SWEEP are refused and the value shown is the one last driven, and at
every switch to ARMED the commanded value is the surface's rest, the midpoint of the
channel's endpoints; RELEASE while ARMED sets it to that rest as well (`test_servo_arm`;
host suite only). A drag on the dial goes through a one-pole filter of 20ms
(`SV_DRAG_TAU_MS`), reckoned from each frame's length, which the horn and the pulse sent
both follow; DISARM, STOP and SAFE end it at once and an ARM starts from the rest
(`test_servo_drag`; host suite only).

The horn is drawn in fractions of a pixel (`gfx_subpixel.h`, `test_gfx_subpixel`), and a
horn that moves repaints the boxes around it and the numerals that follow it, not the two
cards (`test_servo_repaint`: both buffers pixel for pixel the same as frames drawn whole). A
repaint clipped to a box walks what lies in the box: the rasteriser skips a glyph, a digit
or a stretch of arc outside the clip and walks the antialiased shapes row by row over their
own pixels (`test_gfx_clip`). ARMED at rest draws what SAFE at rest draws plus the band's
run clock once a second, a held position draws the grip's box, and a moving arm stays under
140,000 pixel visits a frame (`test_frame_work`; host suite only).
SETUP > WIRELESS > IMU repaints the value box of each live row a new reading changes and
the list whole for a change of the link, SUPPLY repaints neither the PLOT and TABLE tabs nor its heading row for a
sample, and WI-FI repaints nothing for an idle second inside the minute it shows; the KST
and Hitec sessions count a PD mini reading as their state line writes it
(`test_repaint_parts`: both buffers pixel for pixel the same as frames drawn whole).

RUDDER (`shared/ui/servo_run/servo_rudder_panel.c`, `shared/servo/servo_rudder.c`) shows the angle
source's angle, the AS5600's or the IMU's, as a control surface's deflection from ZERO in
0.1°, with LENGTH (0 or 10 to 500mm, `rud_len_mm`) the trailing edge's travel L x sin in
0.1mm, the largest deflection each side until ZERO or RESET MAX, and drives 1000us, CENTER
and 2000us and takes the knob only while ARMED, its PORT button over the READY rows
(`test_servo_rudder`, `test_servo_rudder_panel`, `test_servo_rudder_zero`, `test_rudder_layout`; host suite only).
Without a knob that answers (Rotary knob OFF, or the MT6701's last poll unanswered) -10us
and +10us step the pulse 10us while ARMED, repeating while held at the programmers' rate,
held to TRAVEL and the pulse range (`test_servo_rudder_steps`; host suite only). Its
side view draws the surface at the deflection shown, -90 to +90° with a fixed flap of 62px,
beyond that at ±90°, dim on the neutral line without a reading, with the MAX and, in AUTO's
box, the targets dashed (`shared/ui/servo_run/servo_rudder_flap.c`; `test_servo_rudder_flap`,
`test_rudder_flap_view`; host suite only).

ANGLE SOURCE sets where the servo test, the LIMIT RUN and the run log take the angle from,
the AS5600, or the IMU or the angle node in AS5600 counts from count 0
(`shared/servo/servo_angle.c`, `test_servo_angle`, `test_servo_source_angle`,
`test_servo_source_node`). RUDDER AUTO
(`shared/servo/servo_rudder_auto.c`, `shared/ui/servo_run/servo_rudder_auto_run.c`) programs a KST
or Chaservo servo's LEFT ANGLE and RIGHT ANGLE on the programming port until 1000us and
2000us reach the target deflection within TOLERANCE on the angle source: the pulse range
written to MARGIN's in the read session, 1000us - 5us x MARGIN to 2000us + 5us x MARGIN on the
KST's 0.8us step (950.4 to 2049.6us at 10%), the bench's PULSE MIN and PULSE MAX widened to
it where narrower, MARGIN 0% on a Hitec servo (`test_servo_rauto_margin`), LIMIT RUN's search first
in every run out to MARGIN's range from the read NEUTRAL, its 1000us and 2000us angles the first measures, its LOW END and
HIGH END a cap on every later pulse, an end inside 1000us or 2000us a FAIL `STOP AT 1225us BEFORE
TARGET` with no write where the surface there is short of TARGET - TOLERANCE, else that side measured at
the end, scaled to the end pulse by the linear map (`shared/servo/servo_rudder_auto_search.c`, `test_servo_rauto_search`), at most 8 writes a side, each in
a session with a power cycle of the PD mini or the carrier programming port's fixed 5V
supply, the backup file before the first write, the limit run's current guard and a 300ms
angle gap allowance throughout, SURFACE BINDS AT for a stall short of the goal, every end
SAFE with the supply's output off, a STOP through the screen's own path, and `RUDDRnnn.TXT`
and `RUDDRnnn.CSV`. The register of each side is known from the read on a Hitec D series
servo set to CW and found by the first write on every other; two writes in a row that do
not move their side end the run as `writes do not move the 2000us side`
(`test_servo_rauto`, `test_servo_rauto_guard`, `test_servo_rauto_effect` on the core with a
linear servo model, `test_servo_rauto_kst` through the screen and the programmer on the modelled
KST servo, `test_servo_rauto_panel`; host suite only). On the IMU a measure also waits until
the readings over IMU settling time (default 3.0s) span IMU precision (default 0.10°) or
less (`shared/servo/servo_settle.c`, `test_servo_settle`); the creep curves the BWT901CL
showed after servo steps on 2026-11-17 and 2026-11-18, fed at 100Hz, are taken within 0.07°
of their final value 6.5s to 10.4s after the surface arrives, where the 500ms still test
alone took them 0.8° to 2.7° off (`test_servo_rauto_settle`). Every end is approached from
PULSE CENTER, the verify pass's center from 2000us. A run that wrote verifies 1000us, 2000us and PULSE
CENTER once more and fails on one outside the tolerance (`test_servo_rauto_verify`).
Its READY card (`shared/ui/servo_run/servo_rudder_auto_ready.c`, `shared/ui/servo_run/servo_ready.c`) gives
each check of the start gate one row, and the footer's HOLD 2s: ARM + START runs
`shared/servo/servo_start_seq.c`: PORT PWM, PROG 5V or the PD mini, the read-back within
1000ms, ARM, ARMED within 500ms, the run; a failed step names itself in the alert band
and switches every output off (`test_servo_start_seq`, `test_servo_ready`,
`test_servo_rauto_seq`, `test_prog5v_servo`; host suite only).
LIMIT RUN has the same READY card from `shared/ui/servo_run/servo_limit_ready.c`, ten rows, nine from
`lim_blocked()`'s checks and ANGLE, which names the angle source and refuses nothing, and the same hold; the run ends SAFE, the PROG 5V kept
(`test_servo_limrun_ready`, `test_servo_limrun_seq`; host suite only).
LIVE, SWEEP and RUDDER show READY rows in the output card's place (PORT, SUPPLY, ARM; ZERO
on LIVE, ANGLE and ZERO on RUDDER), and their ARM runs the same steps where PORT PWM, PROG 5V or the PD
mini reads off: never the PD mini past 6.0V or beside a rail an INA3221 reads at 3.0V or
more, DISARM and a failed step all off, PROG 5V kept between SERVO screens
(`shared/ui/servo_run/servo_drive_ready.c`, `test_servo_drive_ready`; host suite only).
LIVE's ZERO sets the zero MEASURED reads from, ARMED or SAFE with a reading on show: ENC
CENTER from the AS5600's count, saved, or the IMU's own ZERO; LIVE's OPTIONS list holds ENC
CENTER under the profile (`test_servo_live_zero`, `test_servo_lists_rows`; host suite only).
Under their rows a SET row holds SET V and SET A, which open SUPPLY's keypad inside its
OUTPUT LIMITS through SUPPLY's question and the HV warning, refused while a programming
port holds the PD mini, and the supply's plot; on the rbmod carrier's programming port the
row reads `5V FIXED` and the plot and the rail line read the PROG 5V
(`test_servo_drive_supply`; host suite only).
Every function screen shows the same plot of what feeds the servo under a V, A and W
legend: KST and HITEC under their READY rows, TEST under SUPPLY's caps, LIMIT RUN under its
state lines, RUDDER AUTO right of ZERO and RESET MAX; a new reading repaints the plot and
the rail line alone; on the carrier's programming port without a PROG 5V window the line
reads `PROG 5V NO READING` and `--V  --A`, never the PD mini's values. The PROG 5V box on
SUPPLY adds the watts and a plot of its windows, the SERVO hub's footer the PROG 5V's
reading (`test_servo_power_view`, `test_prog5v_box`, `test_prog5v_servo`; host suite
only).
Each function screen sets its settings on itself: the type pill of LIVE, SWEEP and RUDDER,
LIVE's OPTIONS, LIMIT RUN's and RUDDER AUTO's RANGE rows and TEST's OUTPUT row open the
servo profile in place on a SAFE bench; TEST's RANGE row opens TEST's list on Range, which
SWEEP shares, as Dwell time; TEST's list holds DUT name and Report, LIMIT RUN's and RUDDER
AUTO's DUT name and User logs; TEST's READY card switches User logs on its LOG row, refused
under a run (`shared/ui/servo/servo_lists.c`, `test_servo_settings_rows`; host suite only).
A bench that goes live under the profile a function opened closes it with its keypad,
choice list and warning, nothing in them taken, and an OK, pick or hold completed in that
frame is refused; LIMIT RUN's CURRENT keypad closes with its list; the hub's profile takes
an OK on an armed bench (`test_servo_profile_live`; host suite only).
RUDDER's and RUDDER AUTO's ANGLE rows open the ANGLE SOURCE list on a SAFE bench: the
AS5600, the IMUs of the last scan, NO IMU FOUND and SEARCH FOR IMU, which switches the IMU
on and scans once Bluetooth LE runs; a pick sets the source and binds an IMU
(`shared/ui/servo_run/servo_angle_pick.c`, `test_servo_angle_pick`; host suite only).

AUTO and the LIMIT RUN program a Hitec servo through the Hitec programmer's run seam when
the screen's own SERVO reads HITEC D SERIES or HITEC CLASSIC (KST/CHASERVO goes to the KST
programmer), LEFT END and RIGHT END in
counts from 0xC2 on a D series servo and the raw cells 0x14 and 0x13 on a classic one. Each
screen's SERVO is a saved setting of its own, picked on its READY card or list and written
by nothing else (`shared/ui/servo/servo_pick.c`, `test_servo_family_pick`;
`shared/ui/servo_run/servo_limit_seam.c`, `shared/servo/servo_limrun_family.c`;
`test_servo_limrun_hitec` on the core, `test_servo_limit_hitec`, `test_servo_limit_hitec_stop` and
`test_servo_rauto_hitec`
through the screen and the Hitec programmer on the modelled D485HW and HS-5645MG; host suite
only).

### Plane set-up

`shared/plane` and the PLANE screens `shared/ui/plane`, host-tested (`test_plane*` and
`test_servo_node_line`; `./rc test plane` runs them); the panel's logger task serves their card
requests (`panel_plane.c`). `plane.h` holds the 6 types (glider,
aerobatics, motor plane, delta, helicopter, servos in no plane), the counts each one
asks for and the up to 16 positions that follow, in the order of a batch with the
rudders last. A position holds the servo's id, the port (PROG PORT 1 to 4 of the bench
or S1 to S9 of a servo node), the supply, a name of a person's own, and the state in the
plane's batch with the last run's file. An id and a port are in a plane once; a refusal
gives the position that has them. RUDDER AUTO's goals and the surface's length belong to
a group: all ailerons, all flaps, both sides; each servo in no plane is a group of its
own. No count changes them. A count changed there and back keeps what every position
held: `test_plane` walks from each combination of counts to each other one of the type
and back, 67416 pairs.
A batch is one kind of run (RUDDER AUTO, LIMIT RUN, TEST) with its number;
`plane_next_open()` gives the position it goes on at. New goals open the RUDDER AUTO
results of their group.
The angle after NODE AXIS and NODE SIGN is positive for up, on a rudder to the left. A
person says once per position which way is up; `plane_learn()` keeps the sign and what
1000us gives, `plane_rauto_targets()` orders the throws by it, and `plane_move_check()`
refuses a later first move that does not fit, such as with the node clipped on turned by
180°.
`plane_file.h` writes and reads `Planes/<plane>/plane.csv`, format 1, at most 4096
bytes, closed by `end` and a CRC-32 (cyclic redundancy check) line. `test_plane_file`
holds the format to a file per type (`test/host/fixtures/plane/`), brings 6000 random
planes back, flips each bit of a file, cuts it at each byte and changes 60000 files at
random, 7 of 8 without the checksum: each is refused with a line and leaves the plane as
it was, or is a plane that obeys the rules.
`plane_store.h` lists, reads and saves over the card's functions: `plane.new` is written
whole, `plane.csv` removed, the new file renamed; `test_plane_store` takes the card away at
each call and finds one whole plane every time. `test_plane_art` holds the drawing of each
of the 444 type and count combinations, in both languages: no label on a dot or on another
label, no two dots closer than 48px.
`Planes` is no place of the file manager's rules yet: FILES may rename or delete in it,
and a log folder may be named `PLANES`, which is the same folder on the card. A plane
whose name has a German letter is read on the Wi-Fi page and not written there.

`plane_batch.h` is the batch as steps, without a screen, a card or a run: center, look,
plug in, lay on the side, ready, running, result, end. `shared/ui/plane/plane_batch_*.c`
ties it to `servo_run.h` and the card, for the bench's PROG PORTs and a servo node's S1 to S9. `plane_batch_file.h` writes and reads `batch_NNN.csv`, format 3 (formats 1 and 2 are read as well), at most 6144
bytes. `test_plane_batch_run` works whole batches by the screen's own holds and taps on a
simulated rbmod carrier with a servo behind each position.
`test_plane_batch_fault_rauto` and `test_plane_batch_fault_limit` strike each phase of
CENTER, RUDDER AUTO and LIMIT RUN with 9 faults: every output is off, nothing starts by
itself, and the servo is centered again before its next GO. `test_plane_batch_ways` takes
the power away over a whole batch and at each card call of a save.
`test_plane_batch_guard` takes a wrong UP or DOWN, SERVO left on other pulses, a link, a
fault and a meter lost for 100ms to 1000ms between two ports, another card, a result left
unsaved and a servo plugged in elsewhere after a restart. `test_plane_stop_fingers` stops a
run through the router while up to 3 other fingers rest and after a release that never came.
`test_plane_batch_axis` turns the angle node, the hinge and the plane any way round
(`hinge_sim.h`): with the noise of the node a
run reads the surface's true throw to 2% for a node up to 26° off a hinge of up to 55°, or
ends before a write, and a run that failed after one names the values left. `test_plane_batch_hitec` runs a classic Hitec servo with the WIDE pulses. `test_plane_sum` holds
the summary's figures, differences and reasons against batches of every kind, and
`test_plane_batch_sum` and `test_plane_sum_page` its pages after simulated runs, word for word. A batch on the
bench hardware is not measured.

A plane on a servo node(9x) runs its batch on S1 to S9. `servo_node_prep.c` sets SOURCE, a programming
port or a PWM slot, the voltage, the rail and the port after the hold, switches off and reads
off after every end, and gives back what stood before, from a note in the panel's flash also
after a restart (`panel_node_note.c`). A port given back later than at its run's end never
raises the voltage's set point. `test_servo_node_prep` holds the steps against 400 random
orders of faults, `test_servo_node_prep_back` a way back that is late or refused,
`test_servo_node_prep_cut` each step whose answer never comes, `test_servo_run_node_prep` the
runs, `test_servo_run_node_words` the reason of each refusal and end, `test_servo_run_node_row`
a link, a fault or the node lost for 100ms or for good from the hold to the pulse, `test_plane_batch_node` whole batches at 30ms and 140ms
an exchange, and `test_plane_batch_node_fault` 120 faults at random moments, the node's IOmcu
restarted and the card pulled among them, another bound node, a missing ACCEPT and a throttle
on the port. `test_plane_batch_node_halt` runs the panel's modules against the node's own: a STOP
on either side anywhere in a row of three ports and in a batch of two servos (every 10ms within 200ms of a change, every 100ms between), with no ON, no
raise and no ARM after it without a new hold; `test_plane_batch_node_off` does so with an OFF pressed on the node. On a node it is not measured.

### One interface over the servo runs

`shared/ui/include/servo_run/servo_run.h` starts, watches and ends RUDDER AUTO, LIMIT RUN, TEST and
CENTER for a caller with or without a SERVO screen. The SERVO screens' holds and STOP presses go through
it, and so do the batches of PLANE (`shared/ui/plane/plane_batch_run.c`).

- A configuration names the run, the port (PROG PORT 1 to 4, OUTPUTS for LIMIT RUN and TEST,
  or S1 to S9 of a servo node), the servo's id and programmer, RUDDER AUTO's throws, reserve,
  tolerance and surface length, LIMIT RUN's mode, the supply, the angle source with its axis
  and sign, and the pulse profile. It is checked as a whole: one of 20 reasons refuses all of
  it.
- RUDDER AUTO and LIMIT RUN run at 5.0V. TEST takes one step of 4.8V, 6.0V, 7.4V or 8.4V
  without the brown-out walk, or the steps as set. On a servo node port TEST takes MOVE and
  SAG LIMIT, no angle source and no profile, and files in the servo's folder.
- `servo_run_blocked()` gives every reason that keeps the start back with its READY row, up
  to 22, and the warning of a TEST with the angle node as the source, from the same checks as the card and the hold (`shared/ui/servo_run/servo_run_gate.c`).
- A start needs a 2s hold begun by `servo_run_press()` on the configuration in force, the
  finger still on it, once. A step past 6.0V needs it on a control that names HV servos.
- RUDDER AUTO and LIMIT RUN can wait for an answer after a first move of 100us at most, and
  before the first write to a servo that is not the one expected. STOP ends them at once, no
  answer ends them after 30s; both switch every output off, and nothing is written before the
  answer. CENTER ramps one port to PULSE CENTER and switches everything off.
- A person's end is STOPPED, an error's ABORTED, each with a reason code that keeps its number
  ([Reason codes](docs/Servo.md#reason-codes)).
- The run reads the configuration's settings as lent values (`settings_lend()`, up to 16).
  They take no edit and no save. The person's settings, profile, modes, zero and active servo
  come back once the bench is SAFE and the files are written; until then every ARM on SERVO
  is refused.
- A configuration ends by its release, with a SERVO screen entered, and after 12 frames
  without the caller's `servo_run_tick()`.

`test_servo_run_api`, `test_servo_run_faults`, `test_servo_run_pd_off`, `test_servo_run_stop`,
`test_servo_run_carrier`, `test_servo_run_carrier_end`, `test_servo_run_carrier_stop`, `test_servo_run_node`,
`test_servo_run_node_end`, `test_servo_run_node_stop`, `test_servo_run_test`, `test_servo_run_node_test`
and `test_settings_lend` hold it to this on the servo models, `test_servo_run_ask`, `test_servo_run_center`, `test_servo_run_row`,
`test_servo_run_family` and `test_servo_run_code` its questions, CENTER, the family read and the reason codes: STOP, SAFE, an error, a lost
link, a lost angle, the caller's stop, its release and its silence in every phase of each run,
on the bench's port and on a servo node's. Host suite only.

### Supply screen

Built and tested on the host; the control task drives the PD mini through the SUPPLY page
(`shared/bench/supply_link.c`) when SUPPLY's settings list enables it, and runs `supply_sim_t`
otherwise. Set points shown beside their readings, a keypad, a settings list (caps, start
values, current and voltage trips, the confirmation for live changes) kept in NVS, and a
question before a set point changes a live output. A cap lowered under a set point brings
it down at once; DISCARD gives it back, with the output off only, and the band says so
while the output is on (`test_supply_screen_home`). Every stop, a trip, a lost ON and a
supply that stops answering switch the output off; the supply is stepped and logged from
`control_pump()`, so it keeps its 50ms cadence while an exchange waits.

A supply run is logged with its own columns.

### PD mini driver

The codec and driver (`protocols/pdmini/pdmini.c`, `pdmini_codec.c`, `pdmini_jobs.c`) are
built and tested on the host against a modelled module; the IOmcu runs it on a PIO UART on
the pins the SUPPLY page (protocol 4.3) names, and the panel writes and reads that page. The
module's baud rate is 38.4 kbaud, which the automatic baud search finds. A set point above
the module's input voltage sends the module into a fault that only a power cycle clears, so
the panel and the driver cap the set point 0.7V under the input. The module is read every
102 to 106ms, a change of current shows in the readings 0.31s after the command (median),
and a current often repeats over several readings.

The wiring is kept in the IOmcu's flash with the output bindings (record version 4; version
3 records still load) and driven at boot with the output off; the command is not kept. A live output whose input reads under
the set point plus 0.5V on 2 input reads in a row is switched off and the panel names the
input and the set point; the 0.2V between the cap and that line covers 3000mA through 1m of
20 AWG cable out and back, and the rule is chosen, not measured.

The PIO receive FIFO holds 8 bytes, 4.2ms of reply at 19200 baud; the main loop's pass time
is not measured.

### ESC programmer protocols

Built: MOTOR & ESC > PROGRAM reads and writes the settings of ESCs with AM32, Bluejay,
BLHeli_S and ESCape32 firmware over the signal wire ([ESC signal wire](docs/EscWire.md)).
The protocol core is `protocols/escwire/`, the IOmcu drives the pin with an RP2350 pin
driver, the link pages `ESC_WIRE` and `ESC_DATA` carry the session, and the panel draws it
with a backup before a write and a settings file. The core is host-tested against a
simulated ESC. SimonK is not supported. VESC firmware: the screen is table-driven and no
protocol is transmitted. ESCs with BLHeli_32 firmware are not supported:
[details](docs/BLHeli32.md).

### Balancing measurement

The screen and the placement guides are built. The balance node's firmware is built
(`firmware/node`, `node_bal.c`). A beta bench has balanced with it; no figures of the
run are recorded.

Built and host-tested: the panel's side of the balance node. Its client on the Bluetooth
LE hub (`shared/ui/wireless/bal_ctl.c`, `test_bal_ctl`, against a scripted host stack and node):
the scan by the balance role in the manufacturer data, INFO checked, the battery from the
STATUS on STREAM, a scan refused while ARMED and stopped at ARM, the no-index rpm after 2 reports without an edge, CONTROL writes
250ms apart at the least. Its readings, runs and solution (`shared/ui/wireless/nb_core.c`, pure C
with no panel header, and the panel's texts and instance in `shared/ui/wireless/node_balance.c`;
`test_node_balance`, and the ctest `nb_core`, which builds `nb_core.c` alone): the stale rule at 999ms and 1000ms, the quality word's order, a run
of 8 reports and its failures, and both methods end to end through the report's decode
against known imbalances (within 0.01g and 1°). SETUP > WIRELESS's BALANCE NODE entry
(`test_wireless_bal`; `test_bal_bind` from the tap on SCAN FOR NODE and BOUND NODE through
a model of the frame and `blec` glue to the controller and a node: a bind or a scan the
controller refuses says why on the band, a scan tapped while one runs too, and a settings
post read before the frame kept a bind leaves the bind and the address SETUP keeps),
BALANCE's readings and MOTOR & ESC's BALANCE tab
(`test_motor_balance`). The panel firmware runs it in the `blec` task (`panel_bal.c`),
and a beta bench has run it with the node.

Built and host-tested (`shared/vibe/`, `test_vibe`, `test_vibe_frame`, `test_vibe_solve`, `test_vibe_three`,
`test_vibe_clock`, `test_vibe_peak`, `test_vibe_dig`; `shared/sense/adxl345.c`, `test_adxl345`):
the balance node's signal processing and the panel's solvers. The node's ADC
(analogue-to-digital converter) frames split into channels and scaled from the chip's
calibration, the index comparator with the mark's polarity found, the demodulator of the
1x, 2x and blade-pass against the index, the no-index mode at an rpm the panel gives, and
the two-run, four-run and three-run corrections (three runs: a strip on each blade of a
two-blade propeller, magnitudes only). For an ADXL345 without an index: the part's own
clock measured from its FIFO watermarks, the 1x found in a 2,048-point spectrum, the
demodulator at that frequency; on a synthetic ADXL345 with its clock 5% off, 1,000 to
30,000rpm read within 0.014% and the 1x within 0.27%. On synthetic signals at 10kHz a 167Hz sine of 400mg
at 265° reads within 0.1% and 0.1°; the figures for each case are in
[shared/vibe/README.md](shared/vibe/README.md). The balance node's image links the first
three and sends a report every 250ms ([docs/Nodes.md](docs/Nodes.md), "The balance
node"). The ESP32-C6's ADC, the ADXL335 and the TCRT5000 are not measured.

### Link codec, page map, dispatcher, both watchdogs, CAN framing

Built and tested on the host.

### CAN drivers (TWAI on the panel, XL2515 on the IOmcu) and the echo self-test

Built.

### Bring-up diagnosis, both ends' counters compared

Built.

### Heartbeat generator and monitor

Built and driven at both ends; the monostable is not fitted.

### Errors

Built: an error switches every output off and the bench to SAFE ([Safety,
Errors](docs/Safety.md#errors)). The rule is `shared/safety/error_stop.c`, host-tested in
`test_error_stop`; the supply link's errors are `supply_link_ev_error()`, an INA3221 limit
passed `sense_limit_link_take_trip()` (`test_sense_limit_link`); the rbmod carrier's PROG 5V
missing after an ON or collapsed under it, the panel's or a session's, `prog5v_lost_step()`
(`test_prog5v_lost`: 4749mV and 4750mV for missing, 2999mV and 3000mV for lost, 4.5V under
load after 5.0V no trip, 199ms and 200ms, 5.0V reaching and 3.1V staying, a
window read twice, the 500ms settle and an OFF asked under the ON, a session's finding
confirmed by a page read or dropped, one trip an ON, the clock's and the window number's
wrap; `test_prog5v_wire` drives it as `panel_sense.c` does, through `prog_supply_link` and
`sense_win_link` into `error_sites_stop()`, with the operator's OFF, a session's power cycle
and a withheld heartbeat that are no error); the carrier's input supply under 13.5V as the PD
mini reads it refuses PROG 5V ON, CONNECT and ARM + START (`test_prog5v_input`,
`test_prog5v_input_hitec`: 5.1V, 13.499V, 13.5V, 15.0V, 20.0V, no reading, a board without
the switch); a
programming session's faults `kst_link_outcome_fault()` and `hitec_prog_ses_fault()`, and
the OFF written whatever the panel reads (`supply_link_cut()`), in `test_error_stop`; from
link 4.31 the IOmcu holds the OFF of a supply a programming port holds for the port's write,
10000ms at most, and refuses the port's ON after it ([Safety, A programming port's
supply](docs/Safety.md#a-programming-ports-supply); `test_supply_hold`, `test_prog_supply`,
`test_prog_supply_link`, `test_prog5v_box`, `test_kst_port_cut`, `test_hitec_port_cut`); the
automatic test's error ends and every abort and FAIL of the limit run ask SAFE
(`servo_test_abort_error()`, `servo_limrun.c`'s `finish()`; `test_servo_error_safe`,
`test_servo_limrun_error`).

The panel's error sites in `panel_supply.c`, `panel_limit.c`, `panel_sense.c`, `panel_log.c`
and `panel_services.c` apply the rule through `shared/safety/error_sites.c` and
`kst_link_faults()`, host-tested in `test_error_sites` with each finder: DISARM for an ARMED
bench or one on its way, the supply off and the OFF written to an IOmcu of 4.31, a PD mini a
port holds left to the port by an older IOmcu through every error but the panel's trip, the
module's protection and a sagging input (`error_sites_keeps()`; the hold is the SUPPLY
page's `LINK_SP_PORT` as last read and a session with a port, `supply_link_port_holds()`,
also in `test_supply_keep`, with a port that takes or lets go of the supply between two
reads; a session keeps the panel's ON and set points off the PD mini only on a board whose
ports run from it, `supply_link_session_blocks()` in `test_supply_keep` and the SUPPLY
screen's lock in `test_supply_screen_home`; an ON the page refuses under a port's ON through
`supply_link_keep()`, also in `test_supply_keep`), the model switched off whoever holds a
port, a reading fault the port keeps acted on once while it stands, a failed final commit or
close of the run log or the automatic test's CSV counted once a run
(`error_card_close_edge()`), OUTPUT OFF and STOP TEST leaving the bench ARMED. The order
`panel_supply.c` carries an act out in, the STOP latch first and then one step per field, is
`error_act_steps()` in `test_error_steps`; the one-line calls into it in those files are not
host-tested.

The IOmcu switches a PD mini left on off before the rest of its start-up
(`supply_boot_off()`; the rule `supply_page_boot_owed()` and `pdmini_hurry()` host-tested in
`test_supply_boot` against a modelled module at each of the seven rates); the time on
hardware is not measured.

### IOmcu firmware

Answers the identity, status, control, bench and three output pages; fails safe at 200ms.
The decision to switch to ARMED is `shared/safety/safety_gate.c`, called once a pass and at
every CONTROL write and host-tested in `test_safety_gate` against a model of both main
loops: an arm latch set at a start, on link silence, on a distrusted heartbeat and by a
refused ARM, released by CLEAR alone. CHAN_CFG and OUTPUTS refuse a role, a throttle
channel's range and a slot change while ARMED. It publishes what the ESC reports over
extended DShot telemetry: speed, voltage, current, power and the ESC's own temperature.

With an INA228 enabled on the SENSE page and answering, BENCH carries the INA228's voltage,
current, power, peaks, charge and energy instead (see Current monitors). Core 0 runs the
link and the outputs; core 1 runs the current monitors' bus and nothing else.

### IOmcu firmware update over CAN

Built and host-tested. The boot ROM's partition table holds slots A and B of 2036KiB; the
panel writes the slot that is not running through UPDATE_CTL (0xF0) and UPDATE_DATA (0xF1)
in 64-byte blocks with a CRC-16 each and a SHA-256 over the image, the IOmcu restarts into
it on trial (TBYB, try before you buy), and the panel's BUY keeps it; without the BUY the
boot ROM's 16.7s watchdog returns to the old image. The IOmcu refuses ARM for the whole
session and writes flash only behind the store's gate. A session ends after 5s without a
request to either update page, and a panel that finds one at its check ends it with ABORT.

After the BUY the IOmcu erases the old slot's first sector, and owes the erase until it
holds when it fails or the gate is shut. The panel carries the image when built with
`RCBENCH_IOMCU_BIN`, checks the IOmcu's build by SHA-256 at link-up and offers the update on
a question that takes the 2s hold. `test_link_update` runs both ends over the link layer
against a simulated flash and boot ROM. Which slot runs, which one the update writes, the
trial, where a write lands and when a BUY counts are `fw_slots.h` (`test_fw_slots`); the boot
ROM's calls in `firmware/iomcu/src/update_hw.c` are not host-tested.
`test_coproc_update_screen` runs the progress and the offer's driver, with a forced screen over
UPDATES declining nothing; `test_upd_coproc` the offer that opens UPDATES at step 2 once per
offer, SKIP THIS STEP and the home tag as the only declines, and SINGLE UPDATES' IOmcu section,
whose 2s hold starts the same update, also after a declined offer.
`test_board_ask` runs the question `IS THE MODULE ON THE RBMOD CARRIER?` (`board_ask.h`): each
condition that keeps it shut, its answers, the next start and ASK AGAIN on SETUP > IOMCU.
`test_self_goto` runs the screens the panel opens by itself (`ui_router_goto_self()`) against STOP's
2s hold, a latched STOP and a contact on the glass, through the drivers that ask for them. The
changes `panel_frame.c` makes, the bus-fault screen among them, are not in the host suite.
`panel_cu_ask()` in `firmware/panel/main/panel_cu_images.c`, which gathers its facts, is not in
the host suite.
`test_cu_carrier` runs the rule for the generic image on the rbmod carrier (`fw_carrier.h`) at each
boundary (no signal, the INA3221 alone, the PD mini alone, both; each fact one step off; the logic
analyser image; board 2 after the switch) and the rbmod offer on UPDATES: READY on the carried
build, held by ARMED, the radio and an install, its band line and card reason, the 2s hold's START,
and a START held for the generic offer spent unused once the rbmod offer replaced it
(`fw_cu_start_fits()`); every IOmcu hold bound to the offer its press began on
(`upd_cu_view_t.offer_gen`, `upd_screen_coproc_gen()`): a hold under way when the offer changes ends
unfired and a completed one not yet taken is dropped, on UPDATES and on SINGLE UPDATES.
`panel_cu_rbmod_offer()` in `firmware/panel/main/panel_cu_images.c`, which gathers the facts from
the SENSE and SUPPLY pages, is not in the host suite.

The carrier's version, V1 or V2 (`board_rev.h`, page BOARD, protocol 4.61), decides which GPIO each
programming port is on; the choice CARRIER stands on SETUP > LAYOUT (`carrier_rev.h`).
`test_carrier_rev_pins` runs a V1 with PROG PORT 1 chosen through the IOmcu's own page handler,
`outputs_hw.c` and the KST and Hitec ports: pulse and session are on GPIO 15 and on no other pin.
`test_carrier_rev` holds the page's rules, the exchange over the link, the move of the panel's kept
port numbers and the control. `board_rev_service()` in `firmware/panel/main/panel_ports.c` is not in
the host suite.
[Reference](docs/Carrier.md#v1-or-v2).

The transfer time is not measured; the bus time for the 0.18 image is 7.1 to 8.6s. An IOmcu
loaded before the table takes one USB load of `rcbench-iomcu-install.uf2`.
[Reference](docs/Link.md#firmware-update-over-the-link).

### Output drivers (PWM, PPM, DShot, bidirectional DShot)

Built; the frame arithmetic, the group code, the reply sampler and the GPIO-to-PWM-slice
fold are host-tested. `test_out_dshot` runs the DShot pin driver on a fake of the pico-sdk
calls it makes: a pin that sends no frames is driven low in both modes, and a bidirectional
frame never starts from a low line. `test_outputs_hw` holds the 1000µs between an on-time
release of a bidirectional pin and its first frame. `test_dshot_cadence` holds the DShot
due times: a grid 1000µs apart that a late pass does not move, at least 500µs from a frame
to the next due time, one frame after a stall, across the clock's wrap. The binding order and the rendering are
`shared/outputs/out_render.c`; `test_out_render` runs it over a log of the pin calls and
holds the reporting slot (the lowest-numbered bound bidirectional slot), the release of every
moved slot and port before any bind, the DShot ports let go before a slot on PIO
(programmable input/output) binds, the SERVO PWM ports on a PWM slot's slice let go right
before its bind, and the extended-telemetry ask sent in place of stop frames only. No
instrument has been on any output pin.
[Reference](docs/DShot.md).

### S.BUS decoder and encoder

Built and tested on the host: `protocols/sbus` decodes a byte stream into
frames and encodes a frame into its 25 bytes, and maps microseconds to raw
values both ways. The IOmcu receives the line on a programming port with a PIO
(programmable input/output) program ([Receiver buses](docs/Receivers.md)) and
sends one on a servo output ([S.BUS output](docs/Link.md#sbus-output)).

### SUMD decoder and encoder

Built and tested on the host: `protocols/sumd` decodes a byte stream into
frames of 2 to 32 channels with a CRC-16 and a failsafe status, and encodes a
frame into its bytes. It is written from Graupner's "HoTT SUMD Data Protocol",
revision 01. The specification gives no start value for the CRC register; the
decoder starts it at 0. A Graupner GR-16 set to SUMD with 10 channels sends frames that
pass with this value, read on a beta bench on 2026-12-22 ([Receivers on
hardware](#receivers-on-hardware)); a receiver of another make has not been read. The IOmcu receives the bytes at 115200 baud 8N1
([Receiver buses](docs/Receivers.md)).

### CRSF decoder and encoder

Built and tested on the host: `protocols/crsf` decodes a byte stream into
frames (sync 0xC8, CRC-8 with the polynomial 0xD5), unpacks the RC channels
frame (16 channels of 11 bits) and the link statistics frame, and encodes
frames. It is written from the TBS Crossfire protocol specification. The
line is set to 416666 baud; a sender at 420000 baud (ExpressLRS) is read by
the same setting in the host model of the PIO program (0.79% off, 3% held).
An IOmcu of link 4.59 decodes the RC channels frame itself; the host suite
counts 150 to 1000 frames a second whole, and RATE reads them within 2Hz.
From link 4.60 RX>PWM drives the outputs from its channels; the host suite holds
frames of 5Hz to 1000Hz to the pulse and the silence of 250ms (`test_rx_pass_crsf`).
No receiver has been connected (not measured). CRSF has no failsafe flag.

### EX Bus decoder and encoder

Built and tested on the host: `protocols/exbus` decodes a byte stream into
JETI EX Bus master packets (header, length, packet id, data blocks, CRC-16),
unpacks the channel block and encodes packets. It is written from the JETI
document "EX Bus communication protocol" 1.21, and its CRC matches the five
packets the document prints. The bench only receives at 125000 and at 250000
baud, and builds no answer for the slave side. No JETI receiver has been
connected (not measured); a receiver that sends channel packets only after a
slave answers would read NO SIGNAL.

### Receivers on hardware

Read on a beta bench on 2026-12-22 with images of main 0e3e9444b on the rbmod carrier. RX>PWM drove an 1102HB servo on J2-2 from its
channel 3: quiet, the widths on RAW DATA agreeing with the stick, the direction right; with
the transmitter off the receiver sends its failsafe values on and the state stays LIVE, as
PPM has no failsafe flag. On S.BUS the GR-16 at 100Hz and a RadioLink R8XM at 124Hz read
DROPPED, PARITY and LOST 0, the R8XM FRAMING 1. The pulse timing on a pin and the latency
are not measured. [Reference](docs/Receivers.md#receivers-on-the-bench).

Read again the same day with images of main ee4484c49: the GR-16 set to SUMD with 10
channels, 10 channels received with values agreeing with the transmitter, RATE 100Hz, BAD CRC
0, which confirms the CRC start value 0. With RX>PWM on SUMD driving a servo, the transmitter
off gave FAILSAFE on RECEIVER and ended the pulse; with it on again the servo followed again
without a new ARM (3 good frames). The servo supply switch on RECEIVER, with PROG 5V and the
PD mini at 5V: the two switch independently, leaving RECEIVER switches both off, and a servo
on J2 with its own cable ran from the PD mini. On S.BUS the GR-16 and the R8XM read DROPPED
0. The pulse timing on a pin, the latency and a SUMD frame of 32 channels are not measured.

### RECEIVER's servo supply

RECEIVER switches the PD mini's output for the servos the pass-through drives: a 2s hold at
SUPPLY's set points, OFF on the press, off when RECEIVER is left (`SUPPLY_BY_RECEIVER`).
`test_analyser_supply` runs the real screen under the router with a PD mini that answers 0
to 4 frames late or not at all and a leave in each of 9 frames round the ON, and one run
from the supply over ARM to the driven pulse and the leave. `test_analyser_supply_disarm`
presses DISARM on the same bench, 1 to 114 frames of 20ms into the hold on either ON.
[Reference](docs/Receivers.md#the-servo-supply).

### Motor pole count over the link

The panel sends `Motor poles` on the CONTROL page when the IOmcu answers, at every edit, and
in the frame that switches to ARMED, so a run starts on the count that was sent or does not
start; with none sent the IOmcu reports no speed rather than one derived from a guess.

### Outputs screen

Built and tested on the host: one screen behind the OUTPUTS tile on SETUP and the TARGET
rows of MOTOR & ESC and SERVO, its home tag returning to the opener. A board with a drawing
or a shape gets the board as the pin control, the PROG PORT rows beside it; a board with
neither, and the rbmod carrier, a pin grid. A visit from SETUP opens on OFF, the overview:
every bound pin named by its protocol, and a tap on a pin edits and writes nothing until a
protocol is picked; OFF stays selected across leaving the screen and read-backs, and a
change of board selects OFF whatever was selected.

Ticking or unticking a pin writes the binding and reads it back; a pick in the list writes
nothing, and OFF shows every bound pin's protocol and edits nothing. A write goes one frame
per exchange, each acknowledged (`shared/link/link_port.c`); on an IOmcu speaking 4.10 both
pages are prepared on BIND_CFG and BIND_OUT and put in force by one BIND commit carrying
their CRC-16, both or neither (`shared/outputs/bind_link.c`, `out_stage.c`), and an IOmcu
older than that is written entry by entry. A read gives a binding, pages not read, pages no
binding describes, or a board with no pin map; in the second and third the screen and PICK A
PIN keep the last binding read, dimmed, and send no write, except UNBIND ALL PINS held 2s
over pages no binding describes.

`test_bind_link` runs the sequences against the IOmcu's page rules and a model of the
XL2515's 2-frame buffer: a 20ms deaf window at every 125us, a frame lost at each of 18
positions, the timeouts across the 2^32ms wrap. Whether one frame per exchange ends the `NO
LINK` a tester's bench shows on 0.14.0 with an INA3221 enabled is not known; why a frame is
lost there is not known. Reserved pins are shown and refused. PICK A PIN has the same
protocol list, the count `N OF 16 SLOTS IN USE` with the refusal reason, a PAD column, and
shows the programming port's pin (GPIO 13 by default) held under `PROG PORT`. A held key
names its holder in a tag of at most 5 cells under its number: `ESC`, `SERVO`, `PPM`, `PORT`
or `PORT1` to `PORT4`, `BUS`, `PD`, `TAP` (`test_picker_screen`, `test_picker_screen_hold`,
`test_picker_screen_table` and `test_picker_tags`, 56 cases). A tap on a key or a cell
another protocol holds asks to move the pin on a card over the board or beside the cell;
MOVE PIN writes the binding `outbind_take_check()` returns once, CANCEL, the home tag, a press
off the card, a binding read that fails or changes, a pick and a view switch write nothing; a
port's, an interface's or OFF's tap gives a reason line, which names the tap made last; for
400ms after MOVE PIN or CANCEL closes the card a press in its former box is spent
(`test_pin_take`, 23 cases, and `test_pin_take_grid`, 10 cases, the grid and the rbmod
carrier). A write the IOmcu refuses reads its cause from BIND's `WHY` register (protocol
4.38) and shows it on the reason line (`test_bind_link`, `test_outputs_screen_draw`).

### Output binding in the IOmcu's flash

Built: the data partition `store` of the partition table, 0x3FC000 to 0x3FDFFF (two 4KiB
sectors), as 16 record slots of two 256-byte pages (32 one-page slots for the records of
version 7 and older), read by storage address through the uncached, untranslated XIP
(execute in place) window; a store with no record reads the store's old place, the last two
sectors of the 4MB, once, so a USB load that installs the table keeps the bindings (on an
RP2350 A2 the load's RP2350-E10 block can erase the second of those sectors); restored at
boot, saved once the bank is idle and the bus quiet.

A save is one program of two pages; a sector erase falls to one per eight saves and is taken
ahead of the save that needs it, or at boot. The placement rules are host-tested in
`test_outstore`. Eight saves of the single-sector store printed an
erase-and-program window of 19,174 to 19,186us. Every erase and program runs through
`flash_safe_execute()`, which parks core 1 in RAM for the window; a window core 1 does not
stop for within 10ms writes nothing, prints `window refused` and is tried again 1000ms on. A
boot whose core 1 does not register for the lock-out within 100ms switches the store off: no
window opens and `flash_safe_execute()` is not called, set-ups run from RAM until a restart,
STATUS fault bit 6 is set and the console says so every 3s.

The offsets are the 4MB module's rather than the 16MB board file's. The record is version 9,
436 bytes: the bindings of 16 slots and channels, the supply's wiring, the current monitors' set-up, the phase tap,
the programming ports and the INA3221 map. Version 3 to 7 records load from the one-page
slots and version 8 records from the two-page ones, with what they lack off, until the first version 9 save, and the sector holding the
newest of them is kept until then; that decode is `shared/outputs/out_store_rec.c`,
host-tested in `test_outstore`. A record of any other version reads as unwritten, so the
first boot on such a store starts from the defaults (no driver and no pin in any slot), and
the binding is gone until an operator sets it again on the OUTPUTS screen.

### Current monitors (INA228, INA3221)

Drivers built and host-tested against a modelled bus in `test_ina228` and `test_ina3221`
(`shared/sense/`). Link pages built and host-tested in `test_sense_page`: SENSE and
SERVO_SENSE (protocol 4.7), the bus's pins, clock, addresses, shunts and channels validated
(the INA228's shunt and maximum by the driver's `ina228_calibrate()`), kept in the IOmcu's
flash, and the pins held from the outputs. The sampling schedule
(`shared/sense/sense_sched.c`) built and host-tested in `test_sense_sched` against the
modelled bus: per 1ms tick on a 400kHz bus up to 4 INA3221 at 0x40 to 0x43, 12 channels with
a shunt each: one channel, FAST (CH1 of the part SENSE names), at 1000Hz, the others in turn
one a tick, each bus voltage every 24ms, the INA228's current and voltage at 500Hz each, its
die temperature and each INA3221's Mask/Enable at 25Hz and the INA228's DIAG_ALRT, ENERGY
and CHARGE at 50Hz, the longest tick 742.5us of bus time (`test_sense_parts`); 50ms windows
with a clipped reading kept out of them; a ring of FAST's last 4 windows, read on the page
SERVO_WIN (0x31, protocol 4.11), in which a clipped sample counts at the end of the range
and is counted; each part's set-up register read back every 40ms, a part found on its
power-on set-up taken offline, counted in SENSE register 31, its open window emptied and set
up again after 1000ms; the run's INA228 peaks and its ENERGY and CHARGE cleared at the
switch to ARMED and not taken as the run's after one failed INA228 read; a move capture on
FAST, in 1ms steps, timed from a PWM edge the caller gives, judged by the servo test's own
rules (`shared/servo/servo_move.c`, `test_servo_move`) with a 4-sample filter, the level
before the command the mean of FAST over the 50ms before the edge.

The IOmcu reads both parts on core 1 (`firmware/iomcu/src/sense_core1.c`, `sense_i2c.c`): a
1ms tick, the I2C block at 400kHz on the SENSE page's pins with the pads' pulls off, each
transaction handed to the I2C transaction queue (`protocols/i2c_txq`,
`shared/sense/sense_txq.c`) and waited for with interrupts on, each read stamped with its
end as the block's interrupt took it, the queue polled once a tick, a 1ms limit on each
transaction, a bus clear of 9 clocks and a STOP when the bus sticks, and an address scan for
PRESENT, repeated every 1s while a part is missing. Core 1's step is
`shared/sense/sense_svc.c`, host-tested in `test_sense_svc`.

Core 0 hands it orders and takes back a snapshot, each a copy under one spin lock; it
publishes the snapshot into SENSE and SERVO_SENSE, fills BENCH from the INA228 at the
existing scales with bits 5 and 6, and stamps the capture's edge from the PWM slice's
counter, good to 1µs. The flash store's windows run through `flash_safe_execute()`, which
parks core 1. Both images compile, and [First run](docs/FirstRun.md) §8 lists what a bench
session measures. The panel sets both parts up from SETUP > SENSORS
(`shared/bench/sense_link.c`, host-tested in `test_sense_link` against the IOmcu's page code
and against a 4.6 IOmcu, which it sends nothing): SENSE read at every link-up, a set-up
written 500ms after its last edit while the bank is SAFE and only where it differs, both
parts off on the page while a part's own frame changes with both enabled (with SENSE_MAP in
force the INA228 alone, `test_sense_i228_setup`), a refused frame not written again until
the next edit, and the identity page read again after a write is taken.

It reads SENSE every 50ms while a part is enabled and SERVO_SENSE every 50ms window while
the INA3221 is, and says on the band, once each, a part not answering 2.5s after its set-up
was taken, another identity at its address, a stuck bus, a clipped reading and STATUS fault
bit 6. MOTOR & ESC's TABLE pane shows the ESC's own telemetry beside the INA228's readings
with the difference, the totals are the INA228's while BENCH bit 6 is set, and a run's CSV
file carries `ina voltage`, `ina current` and `esc current`, and each INA3221 window once.
On a 4.11 IOmcu with CH1 enabled the panel reads SERVO_WIN every poll and takes each CH1
window number once and in order, none lost with reads up to 200ms apart and the lost ones
counted beyond (`test_sense_windows`, the modelled part through the IOmcu's schedule and
pages); a 4.10 IOmcu is sent nothing on that page.

`shared/bench/servo_source.c` names the servo rail's meter once per poll (the INA3221 after
1000ms of a held set-up, a part online, a window with current in the last 200ms and a reset
count that stands, the PD mini otherwise, the model with no link) and is host-tested in
`test_servo_source`; the answer and the windows reach the render task, where the SERVO
screen shows the meter's reading in its CURRENT row, line and plot. The panel arms no
capture; an automatic servo test reads the meter named at its start, the INA3221's windows
or the PD mini (Servo screen, above). Link pages SENSE_MAP, SENSE_WIN_A and SENSE_WIN_B
(protocol 4.25) built and host-tested in `test_sense_map`: up to 4 INA3221 with a shunt and
a watch target per channel and the FAST channel, kept in the IOmcu's flash in store record
version 8 over two 256-byte pages (`test_outstore`: torn writes in either page, the records
of version 3 to 7 read until the first version 8 save); derived from SENSE until first
written, SENSE's INA3221 bit and registers 8 to 10 mirroring a map in force; every channel's
last window on two pages.

SENSE_LIMIT (protocol 4.27) built and host-tested in `test_sense_limit`: a current limit per
channel, kept in the same record, each 50ms window judged once against it on core 1 as it
closes (`sense_window_over()`, `test_sense_svc`), core 0 adding core 1's counts, a sticky
OVER bit per channel cleared by its read and a count; an alert only. The panel writes
SENSE_MAP and SENSE_LIMIT (`shared/bench/sense_limit_link.c`, `test_sense_limit_link`
against the IOmcu's page code: read whole at link-up, the limits written 500ms after their
last edit in any bank state, OVER read every 200ms while a limit is held, a band alert at
most every 5s with the limit the window was judged by (OVER read once before new limits are
written), once in 30s for a channel that keeps passing, channels over at once in turn, all
12 within 12 alerts; bits lost with a reply said as lost after the next link-up from
OVER_COUNT kept across it, an IOmcu restart (count 0) not; nothing to an IOmcu older than
4.27, and BAD_PAGE from a 4.27 one said as refused; the alert line `sensors_rows_alert()` in
EN and DE in `test_settings_sensors`, and there the console line of a trip,
`sensors_rows_trip_line()`, with each channel's highest window read since the last OVER read
(`sense_win_link_take_peaks()`, `test_sense_win_link`) and the limit the trip was judged by
(`sense_limit_link_trip_ma()`, `test_sense_limit_link`); SETUP > SENSORS' LIMIT rows marked
while the IOmcu does not hold them), and reads the window pages on every poll after
SERVO_WIN, at most every 40ms, while a part on the page is fitted
(`shared/bench/sense_win_link.c`, `test_sense_win_link`, the poll at 50 and 53ms modelled:
FAST's group on every row from the ring, the others missing about 1 row in 17 at 53ms): [the
pages](docs/LinkSensors.md).

The run log's INA3221 columns follow the map in force, one group per watching channel named
after its target, FAST's first, at most 3 (`shared/bench/log_cols.c`, `test_log_cols`,
written and read back through the LOGS reader). A SERVO or MOTOR run with a servo node
target adds the node's columns before `source`: `node window` and per node port its mean
current, highest current and mean voltage, one row per node window, the stream at 20 packets
a second during the run so a step of 2 marks a missing window (`shared/bench/log_node.c`,
`shared/ui/node_link/srv_win_log.c`, `test_log_node_cols`; [the columns](docs/Screens-bench.md#servo-node-columns-in-a-run-file)).
SETUP > SENSORS sets up to four INA3221
parts at 0x40 to 0x43: per part FITTED, per channel its shunt (0 off, 5.0 to 1000.0mΩ) and
what it watches (NONE, an output OUT 1 to OUT 8, one of the four programming ports, SUPPLY),
seeded at start-up from the one INA3221 of 0.21 where the store holds no SENSORS key
(`shared/settings/settings_sensors.c`, `test_settings_sensors`). The panel writes the map to
SENSE_MAP (0x35, protocol 4.25) in one frame of 26 registers, read whole first, 500ms after
the last edit and while SAFE, a refused map not again until the next edit, a part with every
channel off or on the INA228's address never written, and reads the parts' IDs and FLAGS
every 500ms; with the map in force SENSE's ENABLE bit 1 and registers 8 to 10 are the
IOmcu's mirror and are never written (`shared/bench/sense_map_link.c`, `test_sense_map_link`
against a model of the page as `link_pages_sense_map.h` states it).

An IOmcu older than 4.25 is sent SENSE's one-part frame: FAST's part, else the lowest
fitted. FAST, the channel read at 1kHz with the window ring, is the lowest channel with a
shunt on a fitted part watching the servo tester's target; with the map in force it is the
servo rail's meter on any channel, named over SERVO's plot (`INA 0x41 CH2`), in the LIMIT
RUN line and in both reports, and OUTPUTS' PROG PORT entry names the channel watching the
port. On the rbmod carrier the INA3221 at 0x40 is the board's: the IOmcu keeps it fitted
with CH1 on servo rail B, CH2 on servo rail A and CH3 on the programming ports' 5V
(SENSE_MAP WATCH 0x31, 0x30, 0x32, protocol 4.33), refuses a map that moves them and starts
a kept map with them in force (`board_fix_map_ok()`, `board_fix_store()`, `test_board_fix`,
`test_sense_map`); the panel holds those rows without keys, names the rails on SENSORS,
SERVO, the limit alert, WATCHED BY and the log columns, and reads at 1kHz the rail of the
lowest GPIO the servo tester drives (`ui_board_tester_rail()`, `test_sensors_carrier`).

### Bench console (`IOMCU_CONSOLE`, `RCBENCH_PANEL_CONSOLE`)

Built and host-tested; debug builds only. The panel's option relays its serial ports to the
IOmcu's console over the CONSOLE page, at most one exchange a control pass. An IOmcu build
option, off by default: a released image holds none of its code, and CI fails when the
default image carries a console symbol. With it on, the IOmcu reads command lines on its USB
serial port and reads and writes every link page through the link's page handlers
(`link_dev_apply()`), which does not feed the link's silence watchdog; `hitec` commands
stage, check and send HITEC transactions and report the capture.

[Reference](docs/BenchConsole.md).

### Trace of CH1's 1ms samples (`SENSE_TRACE`)

Built and host-tested. An IOmcu build option, off by default: a released image holds none of
its code, and CI fails when the default image carries a trace symbol. With it on, core 1
copies each CH1 sample and each CH1 bus voltage out of the schedule's memory into a ring of
4096 records (49,152 bytes), with no bus transaction added to the tick, and core 0 prints
them as text on the USB console: 4s after a changed pulse on a PWM slot or a capture edge,
10s after `t` on the console, 8.35 bytes a sample at 3-digit codes (9.35 above about 0.4A on
the 0.1Ω shunt) in the output of `sense_trace_gen`, not measured on hardware.

Core 0 writes whole lines into the room the console's 64-byte transmit buffer has and
nothing without a terminal; a full ring drops records and the trace counts them, in its end
line every one from before its end, with or without a record kept after it; a change of the
part's set-up or state is a record in the ring, in its place among the samples, with the
start time of the tick it was seen in; a trace whose lines a connected console has not taken
29.8h after its end is dropped; a trace ended early by the console or a changed set-up
writes what the ring held from before its end.

Core 1 publishes the start time of each tick after that tick's records; a trigger line and
the end line wait for a tick that started at or after their time, 100ms at most, and an end
line written without it carries its reason as a capital letter, which the tool reports as a
problem. The rules and the line format are `shared/sense/sense_trace.c` (core 0) and
`shared/sense/sense_trace_feed.c` (core 1), host-tested in `test_sense_trace_feed`,
`test_sense_trace`, `test_sense_trace_next`, `test_sense_trace_setup` and
`test_sense_trace_lines` over `test/host/sense_trace_rig.h`; the firmware side is
`firmware/iomcu/src/sense_trace_hw.c`. `tools/sense_trace.py` reads every line of a captured
console against the format (every field of the line's type, nothing else, each number in its
range) and each trace against its end line, reports a trace with any other line in it as
damaged and replays none of its moves, writes a CSV file per trace and replays every move
through `shared/servo/servo_move.c` (`test/host/sense_trace_replay.c`) with the filter at 1,
4 and 8 samples and the band at 0.02, 0.05 and 0.10A; from the traces alone it names the
settings that see and time every move and how far apart the settings' arrivals lie, and with
a servo test's CSV file recorded with the AS5600 the arrival less the encoder's travel time;
a move is not replayed when a window its levels come from (the samples before the first
command, the 50ms and the 200ms before a move, the move's own samples) has no sample,
missing records or a change of the part's state, or when another command lies within 30ms of
it; `--loaded-channel N` (repeatable) names the output channels with a servo connected, and
the `$C` and `$D` lines of every other channel are then no moves and count for no 30ms,
which the report's second line counts; the format has no check value, so a line cut inside
its last number is read as cut; ctest runs it on the console log
`test/host/sense_trace_gen.c` writes for the servo model (`sense_trace_tool`).

Not measured: the time core 0's pass gains from writing the lines. [First
run](docs/FirstRun.md) §8.9 has the bench procedure: part A without an encoder, part B with
the AS5600.

### Output encoder (AS5600)

Built and host-tested. An AS5600 magnetic angle sensor on the servo's output shaft, at 0x36
on the sensor bus (protocol 4.9). The driver (`shared/sense/as5600.c`, `test_as5600`)
decodes STATUS, RAW ANGLE, AGC and MAGNITUDE and takes differences on the circle; the
schedule reads STATUS and RAW ANGLE at 500Hz on the ticks without a rotation item, each
register in a transaction of its own (STATUS 1 byte, RAW ANGLE 2, AGC 1, MAGNITUDE 2), and
one slot in 25 reads RAW ANGLE, AGC and MAGNITUDE instead of STATUS (20Hz, 337.5us), and
keeps how long the angle has stayed within 12 counts (1.05 degrees) of an anchor, to the 2ms
sample interval.

SENSE gains ENABLE bit 2 and registers 26 to 31 (flags, angle, magnitude, sample count,
still time); the panel gates both on minor 9, says so on the band for an older IOmcu and for
a missing, weak or strong magnet, and reads registers 12 to 31 every 40ms
(`test_sense_page`, `test_sense_link_view`, `test_link_pages`). SETUP SENSORS has AS5600
(default OFF) and its center count; the SERVO screen shows the angle in the MEASURED row and
sets the center from the live count on the DUT page (`test_servo_target`, `test_servo_run`).
With it on, the automatic servo test (`test_servo_test_enc`) adds per step the end angles,
the angle error against the commanded angle and a travel time from the start of the angle's
100ms stillness within 1.05 degrees, beside the current's, with three CSV columns and a
report section; the deadband is not derived, because the moves go end to end.

An angle read with STATUS MD clear (no magnet) is no position: the IOmcu holds no still time
for it and `sense_link_enc()` hands it to no consumer, so MEASURED shows `---`, ENC CENTER
stores nothing and a run judges no angle and reports how often it happened; with ML or MH
beside MD the angle is used and counted in the report. STATUS bits 7, 6, 2, 1 and 0 are
masked off, and the probe refuses only ML and MH both set. Angles are compared and averaged
on the circle; an end more than 180 degrees from the center count is reported 360 degrees
off, and turns are not counted.

An AS5600 in use from a run's start that stops answering is a gap of the run
(`shared/servo/servo_gap.c`): up to 300ms, once in 10s, the automatic test and the limit run
ride through it, no angle judged, the report counting the gaps and the CSV's `angle gap
(ms)` holding each one's length; a longer gap, or a second one within 10s of the first's
start, ends the run as an error (`test_servo_gap` at 300ms and 301ms, 9999ms and 10000ms
apart, at the run's start and end, during a move, and across the clock's wrap;
`test_servo_limrun_gaps` in a search and in a session; `test_servo_run_gaps` through the
SERVO screen, the INA3221 lost during an encoder gap ending the run at once with the
INA3221's reason; the stamp of the "none" reading in `panel_services.c` is not host-tested).

The band's `AS5600 is not responding at 0x36.` is taken back with the first read that finds
the part answering (`sense_link_event_stands()`, `test_sense_link_view`; the take-back in
`panel_services.c` is not host-tested). An aborted automatic test names its reason on its
card on SERVO > TEST (`test_servo_run`). Not measured: what the blank STATUS bits read on a
part, the sensor on the bus, the tolerance against a real servo's jitter, the delay of the
command to the pin.

### Bluetooth IMU

Built and host-tested: a WitMotion BWT901CL over Bluetooth LE (Low Energy, BLE) through the
board's ESP32-C6, NimBLE on the P4 (`firmware/panel/main/panel_ble.c`). The BLE central for
the sensor's ISSC Transparent UART service (`protocols/bleuart`): the advertising data parser
and the scan list (`test_bleuart_adv`), connect, discovery, subscribe, the 6DAA read, the
write path, the retries and every timeout (`test_bleuart`, `test_bleuart_link` against
`test/host/ble_sim.h` and the project's capture of the sensor's notifications). The reading
(`shared/bench/imu.c`, `test_imu`), the sensor's side: its commands, the calibration and the
gaps (`shared/ui/wireless/imu_sensor.c`, `test_imu_sensor` without a radio), the BLE link
(`shared/ui/wireless/imu_ble.c`), the controller that joins the two (`shared/ui/wireless/imu_ctl.c`,
`test_imu_ctl` against `ble_sim.h`), SETUP > WIRELESS > IMU with its scan and bind through
SEARCH, its live rows, ZERO, CLEAR ZERO and CALIBRATE's 2s hold on a hold row of the
settings list (`shared/ui/wireless/imu_view.c`, `shared/ui/wireless/wireless_imu.c`,
`shared/ui/controls/ui_setlist_hold.c`; `test_wireless_imu`, `test_imu_pane`); SETUP has no IMU tile and the IMU's side of the panel's `blec` task
(`firmware/panel/main/panel_imu.c`, `panel_blec.c`), which runs it through the hub of
`protocols/bleuart` (`test_bleuart_hub`). The angle's low-pass, IMU filter, its seed, its wrap
at ±180° and the still time that waits for it, kept per axis (`test_imu`, `test_imu_filter`),
and AUTO on the filtered angle with the settle allowance and on yaw while pitch creeps
(`test_servo_rauto_filter`, `test_servo_rauto_kst`). Another sensor's roll, pitch and yaw
enter the same model through `imu_feed_angles()`: the same filter, still time, rate and stale
time, the same reading as the WitMotion path for the same angles, an angle wrapped to -180 to
180° first and a frame with an angle that is not finite dropped (`test_imu_angles`). No
firmware of this repository calls it. With
ANGLE SOURCE IMU the servo test reads its angle in AS5600 counts; RUDDER, AUTO, the LIMIT
RUN and MEASURED take its degrees as read. The link has run with one BWT901CL on a panel ([The Bluetooth IMU](docs/IMU.md)). `protocols/hc05`
and its suites stay in the host suite; no firmware builds them.

### QR scanner (GM861)

Built and host-tested (`shared/scanner/`), linked into the panel, with its page under SETUP > SENSORS. The line
framer (`scan_line.c`, `test_scan_line`) splits the scanner's UART bytes into code lines of
0x20 to 0x7E, at most 64 bytes, ended by CR, CR LF or LF, and answer frames of 1 to 97 data
bytes with their CRC-CCITT; a line with another byte is dropped as noise, a line of 65 bytes or
more is reported as too long, 100ms without a byte drops an open line or frame. The GM861
protocol (`gm861.c`, `test_gm861` against a simulated module) builds the read, write, save,
heartbeat and factory reset frames, reproduces the CRC of every frame the manual prints, and
runs the start sequence: 300ms start wait, RX low for 200ms as NOT CONNECTED, a probe at 8
rates from 9600 to 1200 baud, a read of zones 0x0000 to 0x0060 and 0x00B0, one write a zone
that differs, a read back and one save frame while any write since the last answered save is
open (a write whose answer was lost counts, also across a retry), then a heartbeat every 10s
and LOST after 3 missed answers. A change of read mode starts a fresh count of 2 write passes;
while the sequence writes, saves, is READY or holds a refused zone, it reads the zones again
before READY. A zone that reads back wrong after 2 passes holds the sequence in NO ANSWER with
the zone named until a recheck, so the module's flash takes no write every 5s. The fuzz case in
`test_scan_line` holds 10,000 random bytes against `servo_id_parse()`: no line it hands out is
a servo id.

The port (`scan_port.c`, `test_scan_port`) moves the bytes between them: answer frames to the
sequencer, code lines to a queue of 4 that drops its oldest when full, and the rate the
sequencer asks for back to the UART. Lost input (a FIFO or buffer overflow) and a UART framing
or parity error drop the open line or frame and every byte until 100ms pass without one, so no
part of a line around a loss is queued; a change of rate drops the open line. The
panel's task `scan` (`panel_scan.c`, core 0, priority 2, every 20ms) runs the port on UART1,
TX IO4 and RX IO5 of header P3 (wiring in [Building](docs/Building.md#qr-scanner-wiring)),
while SETUP's Scanner row (`scan_en`, default OFF) is ON; READ MODE (`scan_mode`) is SENSING
or CONTINUOUS. The console build prints the state, the counts and the zones as read before the
first write on `scan`; `tools/check_panel_console.py` holds it out of released images.

SETUP > SENSORS > SCANNER (`scanner_pane.c`, `scanner_code.c`, `test_scanner_pane`) lists the two
settings, the line that every feature works by typing the servo id, the state and rate, the last
line with its age and what it did, the counts, the active servo with NONE (refused during a run),
TEST (30s in which a line shows on the page and changes nothing), Check again (`gm861_recheck()`),
and SETUP CODE: the "Serial Output" setup code of the GM861 manual at 12px a module, and a 2s hold
that sends the factory reset. `tools/gen_scanner_codes.py` holds the stored 21 x 21 matrix to its
finder and timing patterns, format bits and Reed-Solomon check (`test_scanner_codes` checks the C
table). No state of the scanner raises an alert.

SETUP > PANEL's row About rcbench (`about_screen.c`, `about_draw.c`, `test_about_screen`),
opens ABOUT: the panel firmware's version and the IOmcu's once named, `Design: Julian Wingert`,
`Implemented by Claude and Julian`, `Copyright 2026 Julian Wingert`, `RCBench@doesnt.fly`, the MIT
and CC BY-NC-SA 4.0 licence lines, the repository, the trademark notice, the 25 third-party
components of the panel and the IOmcu firmware with SPDX identifier and copyright lines, 2
references, and the notice texts the licences ask for: rows of 24px, 17 on screen, a drag, a 56px
scroll bar, PAGE UP and PAGE DOWN. The table and the texts are `about_gen.c`, 321,709 bytes of
flash, which `tools/gen_licenses.py` writes from one list together with the table in
`docs/Licenses.md`; its `--check` fails on drift and CI runs it.

The scan flow (`scan_flow.c`, `test_scan_flow`; `servo_scan_decide()` in
`servo_active.c`, `test_servo_scan`) takes a scanned line on the frame task:
an id in upper case exactly as `servo_id_parse()` writes it sets the active
servo outside a run; another id during a run is refused; the last line again
within 3.0s with no change of the servo between is dropped. Each result but a
drop raises its notice in the alert band, and the band shows the active servo
in a chip left of the others (`UI_BAND_CHIP_SERVO`). The panel takes lines
through a mailbox of one line: the debug console's `scan <text>`, and the
scanner's, which the frame task moves from the port's queue into the
mailbox while it is empty (`scan_flow_pull()`, `test_scan_wire`), one a
frame, a cut line as too long. The run check is `servo_screen_run_active()`,
start sequences included, or the bench ARMED on SERVO. The card's look-up
(`servo_look.c`, `test_scan_look`) runs on the logger task
(`panel_servo.c`), which mounts a card put in since the start: the folder
`Servos/<id>` is listed once and each kind's highest-numbered CSV read for
2,048 bytes at most, up to 4 reads. A servo with runs sets DUT NAME when
the kinds' names agree, or, where they differ, from the newest FAT stamp
when every stamp is a date after 1980; otherwise no name. A servo without
folder or runs is new on the card, and the answer reaches the band through
`scan_flow_answer()`, dropped once another id is set or a run starts; a
DUT NAME typed since the scan stays. The
look-up's time is logged in us per scan (`servo look: ... in Nus`); not
measured on the station.

The SERVO LABEL list (`servo_label_rows.c`, `test_servo_label_rows`) opens
from the row SERVO LABEL, its value the active servo's id, of every SERVO list
that carries DUT NAME: ID PREFIX (the name keyboard, 17
characters, a save asked at once), SERVO ID (a choice list of NONE, the
card's 6 newest ids and TYPE ID, 8 rows at 52px) and NEW ID (`NEXT` and the
id it makes). TYPE ID opens the name keyboard on the prefix and its `-`
(`ui_textkey_open_servo_id()`): 23 characters, lower case folded to upper on
OK, nothing trimmed, an id `servo_id_why()` refuses kept on the keyboard with
its rule's line. A taken id runs through `scan_flow_typed()`, the scan's
rules and notices with the source `SERVO_ACTIVE_TYPED` and no repeat window
(`servo_scan_decide_from()`), and the chip's box says typed. SERVO ID and
NEW ID are locked while `servo_screen_run_active()`; NEW ID also with no
card, at `ZZZZZ`, with a prefix that starts with `.` or holds another
character, and from its tap to the card's answer. The rows repaint when
the active servo, the card's ids or NEW ID's request change outside the
list (`servo_label_tick()`); an open SERVO ID list keeps the ids it drew,
and a pick takes the drawn id, refused when the card does not hold it
among its 6 newest at the tap. The card's ids and NEW ID's request reach the rows through
`servo_label_io_t`, which `panel_boot.c` registers with `panel_servo.c`'s
walk and request; the host suite holds the rows against a fake of it.

### M5Stack Dial

Built and host-tested: the knob protocol of the M5Stack Dial v1.1 over BLE
(`protocols/dialknob`): every packet in both directions with its bounds
(`test_dialknob`, with 1,000,000 random packets), the panel's turn tracker
and the link's DEGRADED and LOST timing (`test_dialknob_track`), and the
Dial's model of its face (`test_dialknob_face`). Built and host-tested:
the Dial's faces (`shared/dial`): the list, the value, MOTOR & ESC and
SERVO with their six readings and rings, LINK LOST connected and after
the link ended, waiting, bind, the screens the knob does nothing on, and
the switch-off's warning and choice, in English and German (`test_dial_face`, with a draw of what changed held to
a full draw pixel for pixel; `test_dial_fit`, every string inside radius
100, inside its cell and inside the rows a repaint clears for it, and no
number shown in part), and the antialiased ring from a coverage table
(`test_gfx_ring`, against a reference from the same formula; the Dial's
six tables generated as const data by `tools/gen_dial_rings.py`, held to
`gfx_ring_build()` by `test_dial_face`); `tools/render_dial.py --check`
holds the 62 committed images. The Dial sends no EVENT while it shows LINK
LOST (`dk_link_lost()`, `test_dialknob_face`). The screen button's gestures
(`shared/dial/dial_button.c`): PRESS, HOLD, the switch-off's warning at
5,000ms and its choice OFF / KEEP ON, and the forget at 10,000ms, with no
panel gesture and no turn while the warning or the choice is up
(`test_dial_button`). Built and host-tested for the Guition JC3636K518C
([The Guition K518](docs/Dial.md#the-guition-k518)): the encoder's decode over
the patterns measured on the device (`test_dk518_enc`), its edges' way from the
interrupt through a full ring (`test_dk518_ring`), the still touch as the
screen button and the update's answer (`test_dk518_input`), the watch over the
touch controller (`test_dk518_watch`), the cell with LOW
and EMPTY (`test_dial_batt`), and the panel's choice of its image
(`test_devimg_board`). Built: the M5Stack Dial's
firmware (`firmware/dial`, ESP-IDF v6.1 for the ESP32-S3; CI's `dial.yml`)
with the power latch, the encoder on PCNT, the buttons, the FT3267 touch
glass, the click per detent, the GC9A01 display with the faces and its
dirty-rectangle flush, the NimBLE peripheral with its bound panel, and the
USB console with the test build's hooks ([The M5Stack Dial](docs/Dial.md)).
Built and host-tested, not run with a Dial: the panel's side. The controller
on the panel's Bluetooth LE hub (`shared/ui/wireless/dial_ctl.c`, `test_dial_ctl`
against a scripted host stack and Dial: the link, INFO's protocol, the loss
at 999ms and 1,000ms, no loss without an EVENT or while SAFE, the scan
refused while ARMED, the bind, a reconnect that moves nothing, held buttons
that hand on nothing), the stream of the screen model with its rates and
SCALE (`shared/ui/wireless/dial_stream.c`, `test_dial_stream`), the frame's paths
into MOTOR & ESC and SERVO LIVE (`shared/ui/wireless/dial_panel.c`, `test_dial_motor`,
`test_dial_servo`: a 10s Dial press on ARM's place arms nothing, turns while
SAFE move nothing, PRESS and HOLD; `test_servo_dial_runs`: the HOLD ends
RUDDER AUTO and a limit run in each phase, the phases that hold the bench
SAFE included, and takes back an ARM on its way), SETUP > WIRELESS > DIAL
(`shared/ui/wireless/wireless_pane.c`, `test_wireless_pane`; `test_dial_bind` from
the tap on SCAN FOR DIAL and BOUND DIAL, SEARCH's found list, its bind
question and SCAN AGAIN, through a model of the frame and `blec` glue, the
controller and the hub
to the link UP, with an IMU and a power node bound to absent peers: the
pick's connect at most 5061ms after the tap; `test_wireless_pnode`,
`test_wireless_bal` the nodes' rows alike; SEARCH, the screen the scan
and bound rows of all three open, `shared/ui/wireless/wl_search.c`,
`wl_search_draw.c`, `test_wl_search`: each row opens it and the home tag
returns to the entry, the state line in each state, the found rows and
the bind question drawn where their taps land, BIND and CANCEL, a scan
refused while ARMED and while one runs, a bind refused behind a scan and
after the list changed between the tap and BIND or under the finger, and
40 view updates that keep the question and a held press), and the `blec` task's
and the control task's side (`firmware/panel/main/panel_dial.c`,
`panel_supply.c`). Built and host-tested, not run with a Dial: navigation
and SET (`shared/ui/frame/ui_focus.c`, `ui_focus_list.c`, `ui_focus_screens.c`,
`test_dial_nav`, `test_dial_nav_hold`: the focus moves and wraps on the
menu, SETUP, SERVO's tiles and OUTPUTS' board view; a SELECT opens what a
tap opens; a SELECT on CLEAR ALL completes no hold; a number kept and
cancelled on its keypad, an on/off stepped and restored; SEARCH's devices,
SCAN AGAIN and its bind question; SERVO's SETTINGS list, with no focus
while a row's keyboard is open; no focus while the Dial is off or the bench ARMED; a
ring move writes two rings and leaves the screen as drawn; a list of 70
rows keeps RESET and SAVE; a dimmed panel woken by the Dial), with the
`overview-focus` frame-cost mode. The programmers' screens take no focus. The M5Stack Dial's battery reading pin is unknown.

### The power node on the panel

Built and host-tested, not run with a node: the panel's side of the power
node ([docs/Nodes.md](docs/Nodes.md), "The panel"). The controller on the
panel's Bluetooth LE hub, owner 2 (`shared/ui/wireless/pnode_ctl.c`, the power
role's handler on the rcnode central `shared/ui/wireless/rnode_ctl.c` that the
balance node's controller runs on as well, `test_rnode_ctl` with a third
handler; `test_pnode_ctl` against a scripted host stack and node: the profile's
UUIDs, INFO's protocol, role and INA228 set-up, UP, STALE after 300ms and
LOST, the scan refused while ARMED and stopped at the switch to ARMED,
power nodes listed by the role in the manufacturer data and nameless
balance nodes not, the bind, the RUN marker at the switch to ARMED, after a
drop within the run and after a node restart under another tag; the LANG
write once a link and once a language change, after a RUN write owed, and
a node that refuses it keeping its link). The readings
(`shared/ui/wireless/pnode_meter.c`, `test_pnode_meter`: the mean of the windows
since the last read, stale after 300ms, a clipped window at the full scale
of INFO's range and shunt, the run's peaks with the node's RUN extremes
under its tag, the totals as differences of the 40-bit accumulators with
the restart rule, the scaling against `ina228_calibrate()`, and the
dropout rule of `servo_gap.h` at 299ms, 300ms and 301ms and a second gap
9.9s and 10.1s after the first, for a motor run and not for a servo run,
the totals baseline at 500ms and 501ms, and the ARM refusal with the node
OFF or without a reading in the last 100ms). SETUP > WIRELESS > POWER NODE with
INA228 SOURCE, which keeps its value while ARMED and says so on the band
at a press (`shared/ui/wireless/wireless_pnode.c`, `test_wireless_pnode`;
`test_pnode_bind` from the tap on SCAN FOR NODE and BOUND NODE through
SEARCH and a model of the frame and `blec` glue to the controller and a
node: SEARCH's seconds left counted by the controller, a bind or
a scan the controller refuses says why on the band, a scan tapped while
one runs too, and an INA228 SOURCE change read before the frame kept a
bind leaves the bind and the address SETUP keeps), the
log's `node` source (`test_logwriter`), and the `blec` task's and the
control task's side (`firmware/panel/main/panel_pnode.c`, `panel_poll.c`,
`panel_supply.c`, the ARM refusal in `panel_arm.c`). The latency from a window to the panel's read is not
measured.

The node's INA228 at any address from 0x40 to 0x4F and NODE SHUNT, built
and host-tested, not run with an INA228 board: the node's search and
shunt setting (`firmware/node/main/sensor/node_pwr_sens.c`, `test_node_pwr_sens`
over the modelled bus: the INA228 at 0x40, at 0x4F and none, at most two
transactions a 1130µs tick, the NACKs not counted as errors, the display
board's 0x38 and 0x18 never asked, another maker and another TI die
skipped and never written, a part found reset searched again 1000ms on
at its new address, a stuck bus holding the search; CURRENT and POWER on
50µΩ, 200µΩ, 500µΩ, 1000µΩ and 10,000µΩ against the datasheet's equations 2, 4 and 5, a
live shunt change, the range 50 to 10,000µΩ, a fixed address asked alone; the MATEK on the
default shunt byte for byte the fixed 0x45 set-up's windows and INFO);
the SHUNT write (`test_rcnode`); the panel's write once a link and once a
change when INFO names another shunt, held while ARMED, INFO read again
(`bleu_reread()`) once SAFE and the meter's run not live, a refusal
(ATT error 0x13) counted, a timeout read back and written again, a write
lost with the link left to the next INFO (`test_pnode_shunt`); the sleep's
shutdown written only to an INA228; NODE INA228
and NODE SHUNT on the entry (`test_wireless_pnode`). The current against
a known load on a board other than the MATEK is not measured.

The display node's splash and SETUP and the nodes' own settings, built
and host-tested, not run on an ES3C28P: the splash's 10s, its SETUP
button offered for the whole 10s whether a panel links or not, an open
SETUP staying open on a link, the 60s idle end, SETUP's 3 pages, each
row's edits, BACK as the bottom left button of every screen, every control
48px high or more, no two controls overlapping, SAVE's changes and the
drawing of each screen (`test_node_setup`); the I2C SCAN over fake
parts at every address 0x08 to 0x77, INA228s by maker and die, the ID
reads only at 0x40 to 0x4F, each data write a 1-byte register pointer
there (`test_node_scan`); the names, addresses and shunts stored and read
back, a bad stored value read as its default, the agreed shunt and the
change's age, CONFIG sent only after a central asked and on its own seq
(`test_node_store`); CONFIG, NAME and I228 encoded and
decoded, the name rule and the sync rule both ways with the last change
winning, ages past 65,534s equal (`test_rcnode_cfg`); the panel's CONFIG
asked twice, held SHUNT, ADOPT and ACK, the same node value taken again
after a panel change, a late CONFIG decided again, no lost packet counted
for a CONFIG, NAME and I228 writes held while ARMED, refused requests and
writes a drop ended counted, a node built before CONFIG (`test_pnode_cfg`,
`test_bal_cfg`); the WIRELESS rows, the name keyboard, address steps from
the value asked, the band's notices and the name on Bound node
(`test_wireless_pnode_cfg`, `test_wireless_bal`). The splash, the
SETUP screens and the panel rows are rendered (`render_node.py`,
`render_ui.py`); the touch on a delivered board is not measured
([The nodes' own settings](docs/Nodes-setup.md)).

### The display node

Built and host-tested, not run on a board: the power node on the LCDWIKI
ES3C28P 2.8" ESP32-S3 display board ([docs/Nodes.md](docs/Nodes.md), "The
display node"; `firmware/node`, `sdkconfig.s3_es3c28p`, 817,568 bytes at
0.24.1-rc8, 52.0% of a slot). The screen's logic and drawing (`node_view.c`,
`test_node_view`: the formats at their limits, 0.00V to 99.99V, -999.9A to
999.9A, 18000W and the decimal under 100W, no `-0.0`; the highest and lowest
of single windows and their resets; the RESET button's tap and no hold; the
texts English without a link; the fit of the widest values and texts; a
frame that redraws only what changed) and its 6 screenshots
(`tools/render_node.py --check`).
The values the `disp`, `pwr` and `strip` tasks of the ES3C28P, the 1.85
and the 1.69 share stand in `node_vals.c` (`test_node_vals`: every call takes
the lock once; RESET, SAVE, the hottest tile). The touch controller's reset,
bus, set-up and turn of these boards stand in `nc_touch.c` with the figures in
`nc_board_*.h` (`test_nc_touch_es3c28p`, `test_nc_touch_ws185`,
`test_nc_touch_ws169`: the calls in their order with pins, waits and address,
the glass's corners on the frame). The ILI9341V set-up, the touch's
orientation, the SPI clock of 20MHz on this board, the I2C socket's pin
order and the RAM left for Bluetooth LE at run time are not measured. The
panel sends the display node's image `rcbench-node-display-<version>.bin`
from the power node's row once the node's INFO names the ES3C28P: the
image the row picks for each board, the check of the board, chip and kind
before the first byte at every mismatch, the asset's name and card path
at the widest version, a release without its `SHA256SUMS` line, and the
version, size and signature checks (`test_devimg_board`); the row's and
the step's DISPLAY NODE, 1.85 NODE and 1.69 NODE names and the band's
names in both languages, each in its field (`test_upd_dev`); the
board kept over the update's hold, a reconnect with INFO unread and a bind
of the same address, with the owed display update kept, and cleared with
the owed update dropped on another address and an unbind
(`test_pnode_ctl`).

The display node's LED strip light core is built and host-tested
(`shared/ledstrip/`, `test_ledstrip`, `test_ledstrip_cap`); `node_strip.c` sends
it (below). It covers 28 WS2812B LEDs at 160 LED/m. A mode turns its input into
a share of 0 to 255. TEMPERATURE runs from 24C to 70C on the hottest sensor
and is dark without one. The ramp is a 768B table written by
`tools/gen_ledstrip_ramp.py`. The top bar chip takes the ramp colour before brightness.

The 0.80A cap works on the final G, R, B bytes, integer only, with 20mA a
channel at 255 and 2.1mA idle a LED. It allows a byte sum of 9,450 on 28
LEDs; a larger sum scales every byte by 9,450 / sum, floored. A re-check
from the bytes turns a frame above 800,000µA all off. Full white comes out
at 28 x (112, 112, 112), 796,683µA. The suite runs every uniform colour
(2^24), 10^6 random frames, every byte sum from 0 to 21,420, strips of 1 to
400 LEDs and every mode through the cap. The channel and idle currents are
the project's figures; the strip's real draw is not measured.

The graph screen (SETUP page 2, SCREEN GRAPH; `node_gview.c`,
`test_node_gview`: the cards' formats at their limits, Wh and Ah without a
space, every text in its box, a render that draws nothing twice and a
change that draws its own part; `test_node_setup`: page 2's rows, choice
lists, SAVE, BACK and the 60s end, INA228 RANGE's AUTO, FINE and COARSE;
`test_node_store`: SCREEN and LIGHT, their defaults and out-of-range
bytes, INA228 RANGE saved under the panel's `range` key, refused out of
range and kept AUTO without a shunt; 7 screenshots per language). The
TMP1075s (`tmp1075.c`, `test_tmp1075`: the codes of the datasheet's
Table 7-1 from 127.9375C to -128C, DIEID 7500h only, no write, no read on
a stuck bus; `node_temp.c`, `test_node_temp`: the tile order, DIEID before
TEMP, a reading kept through 2 failed reads and lost at the 3rd, found
again, a stuck bus that sends nothing and ages the readings to lost; `test_node_pwr_sens`: TMP1075s at 0x48 to 0x4F answering any
register with 5 values never bind the INA228 search and are never
written, an INA228 at 0x40 or 0x47 beside them found; `test_node_scan`:
TMP1075s marked by DIEID in 0x40 to 0x5F). The LED strip on IO44
(`node_light.c`, `test_node_light`: LIGHT values onto the modes, POWER
from the newest window and the run's peak, TEMPERATURE from the hottest
tile with a reading and dark without one, the chip's colour and its text
by WCAG contrast over all 256 ramp colours, every chip text in 60px;
`node_strip.c`, `test_node_strip` over a recording fake of the RMT: one
all-off frame at the start, a crafted full-white frame, 200,000 random
frames, a frame longer than the strip, every mode and `strip white`, none
on the wire above 800,000µA; LIGHT OFF sends one all-off frame and lets
IO44 go only after it went out, a failed one tried again every tick; going down (CONTROL OFF, the console's
`off`, a restart) sends all off, waits for it up to 3 tries and lets IO44
go, also when every try fails; `strip white` ends after 10s across the ms wrap;
`test/tools/test_strip_seam.py`: only `node_strip.c` calls the send, after
`ls_limit()` and `ls_check()`; 2 more graph screenshots per language). Its
model (`node_graph.c`, `test_node_graph`): the F5B replay with its PEAK of 195.7A at 0.402s
in the column of the highest fill and -24.9A at the cut on the axis; the
ring at 249 to 600 windows; gaps for a window without a sample or a
current; a single 196A window in each of the 250 places on 186 columns;
the run at 5 windows above 5A; the clock at 59.9s, 60.0s and across the
2^32µs wrap of t_node; the totals across CHARGE's 40-bit wrap and a
restart; the hold; the current axis at each ladder step of 50, 100, 200,
300 and 500A.

### The servo node

Built and host-tested: the servo role on the ES3C28P for the servo
node ([docs/Nodes.md](docs/Nodes.md), "The servo node"; `firmware/node`,
`sdkconfig.servo`, 778,368 bytes at 0.24.1-rc8, 49.5% of a slot). Its safety decisions
(`node_srv_policy.c`, `test_node_srv_policy`: the KEEPALIVE age at 299ms
and 300ms, the THROTTLE age at 149ms and 150ms, the Core2350B lost at
999ms and 1000ms, the RUN pulse at 2,999ms and 3,000ms and once a silence,
STOP by op and by flag, a Bluetooth LE disconnect, each ARM precondition,
the switch to ARMED at the 100ms settle and given up at 300ms, a STOP
during the arming frame, SAFE, the STOP flag, a Bluetooth LE disconnect
and the KEEPALIVE timeout during CLEAR and during the settle arming
nothing, SAFE and a throttle's 150ms during each read giving it up for ARM 0 or
THROTTLE 0, STANDALONE driving nothing for 60s, each timeout
across the 32-bit ms clock's wrap) and its poll (`node_srv_poll.c`,
`test_node_srv_poll`: each period at its last and first millisecond,
STATUS at 50ms while fast, one exchange a row after a stall, the wrap; the
receiver taking the first answer after the start and dropping and counting
noise before it; the screen's rows switched on per board and for a bound
throttle).
The order in which the pump takes the panel's operations (`node_srv_pump.c`,
`test_node_srv_pump`, over the real queue of `node_srv_evq.c`): nothing posted
before a STOP or a SAFE arms or switches on after it, on a node stopped
already, with the STOP between the pump's look and its queue or between an
operation's stamp and the queue, with the queue full, and over 200,000 random
rounds of posts and pumps.
The UART link, the heartbeat on IO21 and the RUN pulse on IO14 build for
the ES3C28P; the link host and the framing under them are the suites of
`link_host.c` and `link_uart.c`. The panel's client is
`shared/ui/node_link/srv_node.c` (`test_srv_node`).
The node's screen ([The servo node's screen](docs/Nodes-servo.md)) is
pure C under the host suite: `test_node_srv_view` (the graph and tile
geometry for 0 to 9 active outputs, active by the IOmcu's rule from its
start state with every SOURCE BENCH, programming ports, nothing drawn
until every page is read after an IDENTITY, `PWR OFF` beside every
throttle protocol up to BD1200, skipped sense windows, the traces' ring
and peaks, the rail strip, buttons and refusals, every string inside its
part in English and German, a render drawing only what changed),
`test_node_srv_touch` (the hold at 1999ms and 2000ms, a release at 1999ms
as a tap, the 60ms gap, the bar from 300ms, the wrap, the taps on tiles
and band, RAIL ON only at 2000ms on its button, RAIL OFF and PORT OFF on
the press, the buttons' zones, a hold acting on what its press captured
when the model changes, a press ended by a link change, the link key),
`test_node_srv_power` (the ON gate:
STANDALONE, PANEL LOST, the KEEPALIVE at 299ms and 300ms, STOP, the
IOmcu lost or another board, the all-off writes owed, the wrap; an ON on
its way dropped by a STOP, a loss or an OFF; the screen's OFF giving way
to the all-off writes and CONTROL; an OFF before every read; the rail's
state on boards 3 and 4, every REASON with its port, the refusals in
English and German), `test_node_srv_pw` (the switch against a fake
IOmcu: board 3's RAIL ON through the PD mini, its set points, the wait in
band and its 2500ms, RAIL 1 refused or unanswered switching the PD mini
off, a PD mini the panel switched on left on, PORT_WANT read before each
write, POWER read again after a refusal, the OFF giving way, drops by a
STOP, a loss or an OFF, the reads and writes through the real policy's
keep(), PORT_WANT writes sent once, the PD mini off when RAIL is cleared) and `test_link_pw_names` (every REASON 0 to 26 and
an unknown value, the TRIPPED words, a small buffer).

### The round node's faces

The screens of both roles on the Waveshare ESP32-S3-Touch-LCD-1.85
(`firmware/node/main/screen/node_bui*.c`, `node_rdisp.c`, the parts in
`shared/dial/nui*.c`, [docs/Nodes-round.md](docs/Nodes-round.md)) are
the panel's menu style: the band with the tag and the link and battery,
the boot screen, the POWER home's three reading cards with MAX/MIN and
RESET, the ANGLE home with DEFLECTION and TRAILING EDGE cards and
ZERO as a tap, the boot screen's SETUP button as the only way into SETUP,
the SETUP hub of 4 tiles per role with lists, popup lists,
the keypad and a 3-page keyboard, UNSAVED CHANGES, CALIBRATE's step
screens with BACK and NEXT, the update and the latch's messages as popups
with OFF and KEEP ON taps. `test_nui` holds the parts on every board's
frame (targets of 7.2mm or more, the safe shape, the gesture: tap on
release, 10px drag, repeat); `test_node_bui` holds every screen in English
and German inside radius 174, every target 56px or more, no overlap, no
cut text, BACK as the bottom left target of every screen with a way back,
the boot screen's content; `test_node_bui_nav` every path through the
screens, SETUP offered for the 10s and opened from the boot button alone,
an open SETUP surviving a link, no hidden zone, hold or swipe, the taps on
ZERO and RESET, the keypad's ranges, the keyboard, SAVE, CALIBRATE's
steps and the power popup's answers. The Waveshare ESP32-S3-Touch-LCD-1.69
shows the same screens on its 280 x 240 frame with rounded corners
([docs/Nodes-ws169.md](docs/Nodes-ws169.md)): targets of 62px (7.2mm), `-`
and `+` for SHUNT and LENGTH, `<` `>` `-` `+` for NAME, and SETUP's BATTERY
with the cell in mV. `test_nc_board_ws169` holds its pins, its display
window, its touch map and its axes; the picture's and the touch's direction
are not measured on a board. `render_rnode.py --check` holds 52 committed
screens of the 1.85 and 51 of the 1.69 per language. The images
build. One mutex serializes drawing with the boot face drawn
before it, touches reach the latch as activity, and the strip gets its
all-off frame before the latch is released.

### The angle node

Built and host-tested, in the images of the 1.85 and the 1.69 node: the angle maths of the ANGLE role for
the QMI8658 IMU of these boards (inertial
measurement unit), accelerometer only. The QMI8658's register codec and
FIFO parse (`shared/sense/qmi8658.c`, `test_qmi8658`: the addresses of
the datasheet's Table 22, CTRL2, CTRL5 and FIFO_CTRL field by field, the
set-up of ±2g, 250Hz, 9.1Hz low-pass and a 16-sample stream FIFO with the
FIFO written last, FIFO_STATUS's flags and 10-bit byte count with the
reserved bits ignored, 6-byte samples low byte first with a part sample
left out, the rails as clipped, 256 LSB/°C). The deflection about a
hinge (`shared/bench/hinge.c`, `test_hinge`: turns about X and Y at
hinge elevations 0° to 80° in 5° steps of deflection within 0.002°/cos e,
q = cos e, refused under 0.50g (over 60°) and amber under 0.87g, a hinge 5° off its axis at
30° deflection 0.096° low when level and 0.54° low at 30° elevation after
a ZERO, the wrap at ±180° and the 0.01° and 0.0001g steps, the 5-sample
frame from FIFO bytes through the calibration). The 6-position
calibration (`shared/bench/acc_cal.c`, `test_acc_cal`: the datasheet's
worst offsets of ±100mg and scales of ±6% solved back within 1µg, a face
with a calibrated |g| of 1.0188g accepted and 1.0212g refused on each of
the 6 faces, a face on the wrong side or under 0.70g refused by its
index, an offset over 0.25g or a scale outside 0.85 to 1.15 refused by
its axis, no calibration left in use after a refusal, a face's mean and
its 5mg spread over 2s at 250Hz). The angle node's faces
(`test_node_ang_policy`): 800 simulated still faces of QMI8658 noise
(1.68 to 3.0mg rms raw, the 9.1Hz filter in or out, FIFO batches every
20ms) each taken 2027 to 2047ms after the begin, their 40ms means within
6.0mg against the node's 8mg; with the filter on, 200 faces each, white
noise before it of 2.24 and 3mg rms taken at the first try every time,
5mg 199, 6mg 182, 8mg 25, where the old raw 5mg rule took 149 at 2.24mg
and none from 3mg; hand tremor of 20mg at 4 to 12Hz and a 10mg sway at
0.7Hz never taken in 10s; one sample 40mg off taken, 200mg off begun
again; knocks of 0.1 to 1.0g on either of the last 2 batches begun
again; a last block under half a block's samples waits for the next
batch; a 100ms gap begun again, its reason shown 1s.

Built and host-tested, has not run on hardware: ANGLE SOURCE NODE. Each
frame of the bound angle node goes into an IMU model of the node's own
(`shared/ui/wireless/ang_node.c`, `test_ang_source`: X as roll and Y as pitch,
yaw 0.0; the reading, still time and rate equal to a model fed the same
angles through `imu_feed_angles()`; stale at 300ms with the gap timed at
the stale point; the zero the frame's angles, across the ±180° wrap, its
generation raised by ZERO, CLEAR ZERO, a bind, an unbind and OFF; no
angle handed out while the frame flags NODE AXIS too steep, and the first
level frame after a steep stretch seeding NODE FILTER; NODE
FILTER held to 1 to 50 and seeded on each link, on the 1.85 and the 1.69). The servo runs read it as the IMU's (`test_servo_node_source`:
RUDDER AUTO passes on the node's settle rule, NODE SETTLING TIME 1.0s and
NODE PRECISION 0.20° in place of the IMU's, the node's filter settle in
the wait and the IMU's not, the report naming `NODE Y-`; RUDDER's zero
never saved and dropped by a new node zero, NODE AXIS or NODE SIGN and
not by the IMU's zero; LIVE's ZERO asking the node's ZERO;
`test_servo_source_node`: the CSV's `NODE Y-` on every row, the reports'
`Angle source:   NODE X+`, `NODE not answering` and
`NODE dropped out twice in 10s` ending the test and the LIMIT RUN as
errors with every output off, in English and German). The ANGLE SOURCE
list and the READY rows ANGLE on the node (`test_servo_angle_pick_node`:
no node entry with ANGLE NODE OFF; the nodes found with their RSSI after
SEARCH FOR IMU, the bound one first and kept past the third found, a
pick binding the node of its address and setting NODE,
the bound one lit, a pick refused while a scan runs; SEARCH FOR NODE
scanning, refused with the scan's and Bluetooth's state; 8 IMUs and 8
nodes in 10 entries with both searches kept, a bound sensor past the
fourth kept in the last IMU place; RUDDER AUTO red on not
linked, the steep flag of NODE AXIS and not calibrated, not on the other
axis' flag, amber on the cell low; TEST and LIMIT RUN red on the steep
hinge alone; RUDDER amber on each; every tag within 20 cells in English
and German).

### Firmware update over Bluetooth LE

Built and host-tested: the update protocol (`protocols/bleota`): every
control write and notification at its limits and 200,000 random writes
through the decoders and a device side (`test_bleota`); the device side's
refusals by code, the confirmation window in both modes at 30,000ms and the
1,000ms hold at their limits, a key already down, the HASH and idle
timeouts, a skipped chunk answered once with the gap mark, the 512-byte
credit step, the image head checked before the first write, the SHA-256
compare, a second BEGIN, HASH or END from the compare to the restart, an ABORT and
a lost link during the install, and a lost link
(`test_bleota_dev`). The panel's engine (`shared/devupd`, `test_devupd`)
against that device side: an image sent whole, a lossless link with 0ms,
20ms and 40ms of latency sent once with no rewind, a lost chunk and a lost
tail found by POLL, a credit stall that ends
after 3 polls, each refusal code, a SHA-256 that differs, no confirmation,
a disconnect mid-transfer followed by a new transfer from byte 0, and a
link lost after END left unknown and settled by the device's version; its
client on the Bluetooth LE hub (`test_devupd_client`) against a scripted
host stack; the start's gate and the busy flag that refuses ARM, read busy
at every point from the ask to the end; the node's sleep policy during an
update (`test_node_policy`); SINGLE UPDATES' WIRELESS DEVICES entry and its
page with the DIAL FIRMWARE, POWER NODE FIRMWARE and BALANCE NODE FIRMWARE
rows: the entry opening the page, BACK and the home tag closing it, each
row's hold at 1,999ms and 2,000ms, its reasons, its hints and its
progress, the node rows' HOLD BOOT 1s ON THE NODE, one press at a time
(`shared/ui/update/upd_dev.c`, `test_upd_dev`, the page's guide in
`test_help_net`); the gate naming the device it started
(`test_devupd`), the 30s progress limit at 29.9s and 30.1s against a
device that answers the gap mark at one offset, an abort in every phase
that waits through the install from END on, and the settle of an unknown
install read from its own device and reported before a second device's
start (`test_devupd`); CANCEL UPDATE as a tap before END and grey from
END on (`test_upd_dev`); UPDATES' step model:
every IOmcu section state, C6 row and reason, and device row with
not bound, bound and not connected, and connected mapped to one step
state, the current step as the lowest that blocks or the one whose update
runs, a newer panel release making PANEL current again, ABSENT waiting
only in a run, a bound device OFF on WIRELESS or ON while Bluetooth LE
cannot link it never waiting, SKIP and a failed attempt
(`shared/ui/update/upd_wizard.c`, `test_upd_wizard`, `test_upd_wizard_map`), fed
`bound` apart from connected and Bluetooth LE's state by `panel_devupd.c`;
the refusal of the supply's ON, PROG 5V's ON and a programmer's start under
each update and the alert that names it (`fw_upd_refuses()`,
`upd_refusal_line()`, `test_fw_c6`, `test_fw_cu`, `test_upd_c6`); UPDATES' steps drawn: on a 16px grid over
the body only the current step's control, SKIP, CHECK and OPTIONS take a
press in each step, the rows none; each step's hold fires its own latch
at 2.00s and not at 1.99s; a grey hold names its reason on the band for
each step and gate; a hold slid off, lost, or whose step changes under it
(link lost, ARMED, a newer release) ends unfired; SKIP and SHOW SKIPPED
STEPS, SKIP on the IOmcu's step declining the standing offer; CANCEL
UPDATE only during a device's transfer, grey from END; a device's phases
on the hold's face; a failed attempt on the card with the hold live; a
failed or stopped download blocking nothing; the last card naming the
steps not connected, without firmware and skipped; STOP and ARMED during
each step; a second finger; every state inside its canvas in both
languages (`shared/ui/update/upd_wiz_view.c`, `shared/ui/update/upd_wiz_card.c`,
`test_upd_wiz_view`); and each node client's hand-over and take-back: the
update's hold ends the link with no STALE or LOST at any ms, keeps it
ended through SETUP's values for 30s, takes no packet, and the take-back
reconnects and reads the node's version from its first STATUS
(`pnode_ctl_hold()`, `pnode_ctl_target()`, `test_pnode_ctl`;
`bal_ctl_hold()`, `bal_ctl_target()`, `test_bal_ctl`). Built, not run on
a device: the device side on NimBLE with ESP-IDF's OTA (over-the-air)
calls and the rollback mark (`firmware/devota`) in the Dial's image and
those of the nodes but the servo node, and the panel's side
(`firmware/panel/main/panel_devupd.c`, the hooks in `panel_dial.c`,
`panel_pnode.c` and `panel_bal.c`) with the images downloaded from the release
or read from the card. The
rate and a rollback are not measured.

### Phase tap (ESC tones)

The detector (`protocols/phase_tap/tone.c`, `test_tone`) turns edge times into beeps and
their pitch. The capture is built and host-tested: the PIO program
(`protocols/phase_tap/rp2350/tone_cap.pio`, 22 of a block's 32 instructions) assembled from
its source and run in a cycle-counting model against `tone_holdoff_edge()` in
`test_tone_pio` (every decrement of the counter 4 cycles after the one before; a low of 1200
cycles, 8µs, always kept and one of 1196 never); the word decode, the 31-to-64-bit extension
and the lap detection in `test_edge_ring`; the pass core 1 runs in `test_tone_svc`; the TONE
page (protocol 4.8) with its pin checks, the 64-beep ring and the set-up kept in flash
(store record version 6) in `test_tone_page`, `test_link_pages` and `test_outstore`.

Core 1 reads the ring on its 1ms tick (`tone_core1.c`) and core 0 owns the state machine and
the DMA channel (`tone_cap.c`). Not measured: the PIO program's timing against the system
timer, the 2-cycle input delay the model assumes, the DMA ring at 96,000 edges/s and the
load on core 1. The panel's side is not part of this row.

### Pass-through (servo node)

Board 3's IOmcu passes up to 9 receiver signals through to its 9 servo
outputs (`protocols/passthru`, protocol 4.41 pages PASS and PASS_STAT).
MIRROR (1 instruction) copies each input to its output in PIO0 every
cycle; CAPTURE (5 instructions) pushes the 18 pins' state on every change
into a 64KiB ring of 8192 events through two chained DMA channels, and the
main loop decodes it each pass: pulse width, frame period, missed frames,
glitches under 400µs or over 2600µs, a signal lost after 3 periods or
100ms. Both programs run in a cycle-counting model in `test_pass_pio`,
end to end into the decoder at 560Hz and 40Hz; the decoder's rules in
`test_pass_decode`, the ring and its lap in `test_pass_ring`, the pages in
`test_pass_page`, the refusal on a chip before A4 in `test_chip_gate`,
PASS-THROUGH beside a programming session on the common rail (CONNECT
refused at `FITTED` 0, a dropped port's `SOURCE` OFF at `FITTED` 0x1FF,
`FLAGS` bits 0 and 1 in one window) in `test_prog_rail_pass`. At
`FITTED` 0 an open session refuses with BUSY every write that activates
another channel (an OUTPUTS slot, a PROG function, PASS-THROUGH), and a
write that makes a powered port's output a throttle switches the port off
in that write: `test_rail_bind`, before, during and after a session at
both `FITTED` values.

Not measured: the delay input to output on the Core2350B, the 2-cycle
input delay the model assumes, the stamp's lag behind the push, and the
load of the decode on core 0. The panel's side is not part of this row.

### Servo rail controller of the servo node(9x)

`shared/rsn9` starts, tests, watches and stops the servo node(9x)'s servo
rail by the rules F1, F6 to F9, F11 and F13 of the servo node(9x) integration notes,
section 10.1. Every pin and bus goes through `rsn9_hw_t`; the servo node(9x)'s
image steps it once a millisecond behind the POWER page (link protocol
4.44: `RAIL_MV`, `STATE`, `REASON`, VIN, RAIL, `HB_PAUSE`, `CHECK`), and a
failure while the rail is asked for trips POWER and makes the bench SAFE.
A start reads the HUSB238 contract at 0x08,
sets the three INA3221 Critical limits (4.0A a port) and clears their
latched alerts, checks that 0x75 is silent with RAIL_EN low (F7 step 0),
sets RAIL_EN with VIN at 8.0V or more, the heartbeat running and CRIT_N
high, polls 0x75 for 10ms and writes IOUT_LIMIT, VOUT_FS, REF, VOUT_SR,
CDC and MODE (OE 0, then OE 1), each read back. At 5.0V with every port
off it runs F7 step 1 at every start, and F8 (300ms heartbeat pause),
F9a (OE 0, DISCHG 0 for 50ms), F9b and the port-switch check at the first
start after init. The port check reads each port's INA3221 bus voltage:
under 0.5V with every PORT_EN low, over 80% of RAIL 4ms after its EN goes
high, under 0.5V or still falling 4ms after it goes low; only the ports
found are switched on, a difference from SW_FITTED is reported, none found
refuses the rail. The servo node carries F8's pause request from POWER's
`HB_PAUSE` to IO21. `rsn9_rail_test()` runs a chosen test at 5.0V and
stops the rail after it, with the fall times measured: the servo node(9x) console
image's `rsn9 test`.
F9b sets port 1's Critical limit to 0008h (2mA); a port with no reading
over 2mA never alerts, so F9b is then skipped and reported, not failed (a
negative limit, `RSN9_F9B_NEGATIVE`, is a build option, default off); after each gate block it writes the converter
again from the acknowledge poll. In RUN it switches a port only with the
rail at 2.7V or more, selects FPWM only with no USB-C source attached and
VIN from 8.0V to 21.0V (HUSB238 read every 500ms), reads 00h to 06h back
every 100ms and before every converter write, rewrites IOUT_LIMIT when
the polled contract changes, and stops on VIN under 8.0V, RAIL over 9.0V, CRIT_N low, the
heartbeat lost, or STATUS SCP, OVP or TSD. A converter that stops
answering or reads back reset while RAIL_EN is commanded high (the
firmware drops RAIL_EN before a flash write and on a latched F1 or F13
cut) puts the machine in HOLD: every port off, a new enable every 100ms
while the rail stays requested on, F7 step 1 again before any port. REF never
exceeds 063Fh (8.40V); both bytes go in one I2C write, so the converter
never takes a new low byte beside the old high byte. IOUT_LIMIT is 6.35A from a pack and
(contract − 3.9W) × 0.90 / 8.40V from a USB-C source. A board without port
switches (SW_FITTED high) never starts the rail: every request is refused
with NO_SWITCHES before any bus access or gate test. Every failure sets
RAIL_EN and every PORT_EN low with a reason code; a gate-test failure holds
until init. A refused RAIL_EN high is EN REFUSED at a first start and a
new attempt from HOLD. `test_rsn9_parts` holds the drivers,
`test_rsn9_power` the POWER registers and the trip, `test_rsn9_rail` the
machine against a model of the board with the single-part faults of the
safety chain (gate stuck high, Q402 gate-drain short, discharge open or
shorted, monostable stuck high, CRIT_N input ignored). `test_rsn9_crit` holds each port's critical limit: its range
and default, its write in RUN and at a start, and the cut it makes.

Not measured on hardware: every threshold and time of the machine, the
converter's time from enable to its first acknowledge (reported as
`ack_ms`), and whether the INA3221 compares a negative Critical limit as a
signed value (SBOS576C does not state it).

A KST, Hitec, ESC wire or YGE session on board 4 runs from the converter
through its output's switch (`shared/rsn9/rsn9_prog.c` over
`prog_rail.c`): its voltage is `RAIL_MV`, clamped to 800mV .. 8400mV; an
ON from `RAIL` 0 starts the rail with the start-up tests before any port;
the output comes on after fresh RAIL readings in RUN within 300mV under
to 150mV over the voltage (one reading, or 100ms of them when the set
point moved); the ON is refused while the controller cannot start, with
its reason in `REASON`. Board 3's other rules hold as they are. The
session's current limit is not applied: IOUT_LIMIT and the port's 4.0A
critical limit stand. In the F8 of a start the session's own ON began, its
page is stepped with the heartbeat taken as live (the failsafe stops it at
once; a STOP in that F8 reaches it when F8 ends, at most 800ms, with the
rail under 1.0V meanwhile); an ESC wire or YGE target the session holds is no
throttle to its rules; the panel's `RAIL` 0 during a session's write
reaches the controller when the write hold ends. The controller's BEC
check reads each port off for 20ms every 50ms; a port is switched on only
with a reading under 500mV taken since its EN last went low (a start
clears every reading; a silent INA3221 keeps its ports off and stops a
running rail after 10 rounds with `REASON` INA LOST), and CONNECT,
OPEN, a session's ON and the panel's ON of a port at 500mV or more are
refused. After a session's own OFF of its output, the session's next ON
waits for such a reading, 3000ms after the OFF at most, and is then
refused with `REASON` PORT STILL LIVE.
After the port check, a port it found no switch on is refused for
CONNECT, OPEN, a session's ON and the panel's ON, with `REASON` PORT NOT
FOUND. The board-4 decisions are in
`shared/rsn9/rsn9_glue.c` (`test_rsn9_glue`); `iomcu_rsn9.c` only reads
and drives. POWER's `PORT_SET` and `PORT_CLR` (4.45) are held to their
rules on board 3 by `test_prog_rail_bits` (each rule of a new bit, all or
nothing, the claimed bit, a clear during a session's write, `RAIL` 0) and
on board 4 by `test_rsn9_portbits` (a port without a switch, a throttle,
the heartbeat, a BEC, the claimed bit, the write hold, `RAIL` 0). `test_rsn9_prog`, `test_rsn9_prog_off` holds the rules on the controller
and the board model, `test_rsn9_prog_esc` and `test_rsn9_prog_yge` run an
ESC wire and a YGE session on them. Not measured on hardware: the time
from a session's ON to its output on (616ms for a first start on the
model, 128ms for a later one), and how fast RAIL falls when a session
lowers the set point with no load.

On the servo node(9x) I2C0 (SDA GPIO 4, SCL GPIO 1) is the rail controller's
bus and SENSE's at once. Core 1's I2C queue owns the block; the
controller's transactions on bus 0 go through it ahead of SENSE's,
waited for at most 2,500us, and a wait without a result is a NACK
(`firmware/iomcu/src/sense_i2c.h`). SENSE reads the three INA3221s'
shunt and bus registers only and writes nothing to them; the J826
module's INA228 is SENSE's. The SENSE pages show the 9 port currents and
the J826 module as on board 3. The I2C pin pair rule takes any SDA and
SCL of one I2C block (`link_sn_pins_pair()`). `test_sense_ro`,
`test_sense_i2c_share` and `test_i2c_pair` hold these rules. Not
measured on hardware: core 1's time to reach its next serve point, and
the shared bus's waits.

### Other receiver buses

iBUS and SRXL2: the IOmcu receives their bytes and RECEIVER shows them; the panel has no
decoder for them.

### Servo limit search

Built; HOLD 2s: ARM + START on the SERVO LIMIT RUN screen switches PORT PWM and the
supply on, reads them back, arms and runs it (`shared/servo/servo_limrun.c`) in 10us steps on INA3221 CH1's 50ms windows, bound
above 1.8 x the free current and +0.15A: on a SERVO PWM pin from PULSE CENTER to PULSE MIN
and PULSE MAX; on the programming port after a read session, from the servo's NEUTRAL to its
own PULSE LOWER and PULSE UPPER, refused before any drive when those lie outside PULSE MIN
to PULSE MAX.

LIMIT RUN and RUDDER AUTO command every move as a ramp, the larger half of PULSE MIN to MAX
in 1.0s and at most 500us in 1.0s
(`shared/servo/servo_ramp.c`, `test_servo_ramp`, `test_servo_limrun_ramp`,
`test_servo_rauto_ramp`; on the pin of a servo node's port in `test_servo_node_start`, on
the programming port of the panel in `test_servo_rauto_kst`), with the times that wait for
the servo counted from the ramp's end; a STOP, a FAIL and every error end the pulse where it
stands. The servo's own move to PULSE CENTER at an ARM is not ramped. TEST commands steps
with every angle source.

It reads the INA3221 and nothing else: with the PD mini or the model as the servo rail's
meter it is refused before anything is driven, as it is on a rail under 3.0V in the last
window that the hold's supply does not feed, on the programming port without a PD mini on a rail under 4.8V or with a PD mini
whose output is off, and, on the bench's outputs, with no output bound as SERVO PWM; a run
whose meter changes or that gets no window for 200ms ends ABORTED with the output off. The
search and the protections read the current's magnitude. A sample at 3.0A, a clipped one, a
search's window without the rail voltage or under 3.0V, window means above 1.0A for 400ms,
40s a search, 3s for the bench to switch, 150s a programmer step and a supply changed
outside the programmer's sessions, an output off at the start or a supply that answers only
after the start included, end it too; a run that ends while it waits for ARMED asks SAFE.

KST, Chaservo and classic Hitec writes require a supply the run can power-cycle: a PD mini
or the carrier programming port's fixed 5V supply. A Hitec D series servo saves
and restarts during the write and does not require that power cycle (`lim_write_why()`). For
KST and Chaservo servos, SEARCH + PROGRAM lowers the servo's LEFT ANGLE and RIGHT ANGLE
(unit not known) in sessions of the programmer (center, SAFE, CONNECT, one write, LEAVE,
ARMED, the side searched again): the travel taken as linear in the pulse, the register for
each side found from the first write, 2 writes a bound side (an overset 3% above the share
at the first bound pulse, then the final value from the share the overset's search found
free), both ends searched again; at most 8 values a run, a later session reading another
type, REVERSION, pulses or range ending it, RESTORE offering the values before the run, a
session after the run saving its own backup.

`LIMITnnn.CSV`, one row a judged position, at most 600 (`shared/servo/servo_limrun_rows.c`),
then the report `LIMITnnn.TXT` in `USER/LOGS` (`shared/servo/servo_limrun_report.c`); the CSV is
read back by LOGS' reader in `test_servo_limrun_rows` (6 cases: the cap, a run aborted in the
first search, a run ended at the read) and in a Hitec case of `test_servo_limrun_hitec`. Host-tested
against `servo_sim` behind a modelled KST servo (`test_servo_limrun`,
`test_servo_limrun_abort` and `test_servo_limrun_report` over `servo_limrun_rig.h`, 30 + 16
+ 4 cases, among them the low stop from 920 to 1440us in 3us steps with both pulse settings;
`test_kst_panel_limrun` and `test_servo_limit_panel` through the screen and the programmer).
The ends found are not applied to the bench's PULSE MIN and MAX. Which register limits which
pulse side on a real servo, and whether its travel is linear in the pulse, is not known.

### Servo synchronisation

Built and tested against a modelled servo.

### OpenYGE codec

Built and tested on the host; the IOmcu runs the session behind the link pages YGE_PROG and
YGE_DATA (protocol 4.42, [docs/LinkYge.md](docs/LinkYge.md), `shared/outputs/yge_port.c`).
The panel's half (`shared/bench/yge_link.c`, `yge_prog.c`, `yge_prog_file.c`, over `page_req.c`
and `prog_slot.c`, which the ESC wire's half uses too) follows the page
on every panel: CLOSE at the first read after a restart, ARM refused and the band's SAFE chip
while a pin is held, the page's errors followed to all outputs off. The screens are YGE under MOTOR & ESC > PROGRAM
([YGE ESC programming](docs/YgeProgramming.md)).
`protocols/openyge/` holds the frame codec, the
status decoder, the parameter cache, the field map of
[docs/OpenYGE.md](docs/OpenYGE.md#53-parameter-table) section 5.3, the guard every outgoing
frame passes, and the session state machine of programming for YGE ESCs (boot wait, listen,
takeover, table read, writes with a read before and after). The session suites run it against
a simulated ESC (`test/host/oy_sim.h`). The pin driver `rp2350/oy_line.c` (one PIO state
machine, 2 DMA channels, 115200 baud 8N1) runs under YGE_PROG and in the IOMCU_CONSOLE build's
`oyline` test; its program runs in a model in `test_openyge_pio`. The page's rules run on the
host in `test_yge_port`, `test_yge_port_stop`, `test_yge_port_gate` and `test_yge_console`.

### ESC programming profiles

74 families, 462 models, from 155 manuals; compiled in from `shared/esc/profiles/*.json` and
replaced or extended by `/BENCH/ESC/CONF/*.json` on the card at start-up. The reader and the
registry are tested on the host. Every profile follows its manual; 2 give beep
lengths, measured on one FlyDragon Lite 40A. The nine profiles for YGE ESCs name where the stick rests while the menu sounds
(`scheme.listen`). [Reference](docs/EscProfiles.md).

### Stick programming

Built and tested on the host against a simulated ESC (`shared/esc/esc_stick.c`,
`esc_stick_rules.c`, `esc_det.c`, `esc_stick_read.c`, `esc_sim.c`): ESC STICK on MOTOR & ESC
> PROGRAM runs 26 of the 74 profiles (15 two-stage, 11 one-stage; at 20V the list opens 25,
one needing 22.8V, and refuses 4 more model rows of families that open, each needing 22.8V;
4 model rows that state no voltage rating open with a warning from a warning held for 2s
(PROPELLER REMOVED? MOTOR SECURED?: a resistor load or a motor mounted solid without
propeller), switching to ARMED and moving the throttle through the MOTOR screen's commands
and switching the supply through SUPPLY's.

Beeps are counted from the phase tap or from an INA3221 channel in the ESC's supply line
([beep timing](#stick-programmings-beep-timing)), with hysteresis from a quiet line, lengths judged
in readings, and a group acted on only when it and the one before it are in the menu's
order; a sweep of lost beeps against entry times stores no wrong value in the simulation. The list shows the makers, then
one maker's models by current, voltage and name, each opening its family's profile at the
model's own cell count; a search over maker and family or maker and model filters both
levels, case-insensitive with `*` as a wildcard, filtered with every key on a keyboard
docked beside it.

A stack light on the run and the result shows green while the detector holds a beep (at
least 150ms) and red on an end caused by something not as expected, a stop the bench raised
itself (BENCH STOPPED, told from a pressed STOP by the arming policy's count of presses)
included. Profiles list the steps a person does at the ESC (`manual`: a jumper, a button)
with when each is due; 24 carry them, and the 10 Kontronik profiles that run ask for each
with a prompt (DONE, ABORT, 60s), powered only with the stick at motor-off; each value is
powered up from the stick position the manual programs it from (`entry_throttle`: the
Kontronik car modes at MID), the starting stick position set only with the supply off.

Selection gestures then move the stick while the ESC is powered. The modelled
supply can reproduce the simulated ESC's current, but RUN refuses a simulated supply
(`sp_bench_why()`). Every beep timing is a default in the settings, not a measurement.
[Reference](docs/StickProgramming.md).

### Measurement front end

Parts chosen, nothing fitted: the INA228 as motor monitor and three TPS55285 servo
converters with a fourth as the adjustable supply (project, 2026-09-30); 7 INA3221 port
monitors, both motor shunts and the BQ25713 pack charger from round 1 of the component
research: [hardware](hardware/STATUS.md).

### rpbb converter firmware

`firmware/rpbb` runs two 4-switch buck-boost converters on an RP2354B (RP2350B die)
and answers on one I2C (Inter-Integrated Circuit) bus as two TI TPS55285 (SLVSI72A):
converter 1 at 75h on I2C0, converter 2 at 74h on I2C1. Both I2C target interrupts run
on core 0 at one priority. Every board fact comes from the rpbb schematic; nothing of it
is measured on a board yet.

| Part | Where | What it does |
| --- | --- | --- |
| Register model | `protocols/tps55285` | registers 00h to 07h, multi-byte access, STATUS clear on read, EN reset |
| Register map | `core/rpbb_map.c` | VREF, INTFB, FB to the output voltage (capped at 15.0V), SR, CDC, IOUT_LIMIT, OCP_DELAY, OE, FPWM, DISCHG |
| Supervision, core 0 | `core/rpbb_sup.c`, `src/rpbb_app.c` | EN low: block off the bus, registers reset; OE 0 to 1: start request, sent once the target is gated; each host OE 0 write: stop request, also when a later OE 1 hides it; start refused by EN, open NTC or latch: OE cleared, an output above the target refuses nothing; braking stop: VLIM pulls the output down; STATUS flags and NINTk; output voltage and CDC held back until the VLIM level read back covers the set value plus CDC at 6.35A; 3 failed DAC read-backs in a row while running latch that converter |
| Control tick, core 1 | `core/rpbb_ctl.c`, `src/rpbb_core1.c` | every 9.973us: requests, fault policy, output disconnect sequence, both converters' control steps, discharge line |
| Control step | `core/rpbb_conv.c` | setpoint generator, mode selection, current and voltage loops, modulator (the plant simulator's rig runs the same step) |
| Limit DAC | `src/rpbb_dac.c` | MCP4728 trip levels, per-converter arming from the read-back; each PIO bus wait at most 300us |
| GPIO map and PWM | `include/rpbb_pins.h`, `src/rpbb_pwm.c`, `src/rpbb_adc.c` | layout pin swap: console RX on GPIO3 (UART0 RX, aux function), TX on GPIO32; converter 1 on slice 0 (GPIO0/1), converter 2 buck leg on slice 1 channel A (GPIO2) and boost leg on slice 5 channel B (GPIO11), all started in phase from one enable mask, slices 1 and 5 each fed by their own DMA channel from the same compare ring; TRIP_V2 on GPIO42, DCON2 on GPIO33; ADC0 VIN, ADC1 VOUT1, ADC3 ISNS1, ADC4 ISNS2, ADC5 VOUT2, ADC6 NTC1, ADC7 NTC2, ADC2 unused |
| Discharge | `core/rpbb_dis.c` | VLIM down from VOUT_PRE in 10mV to 0.1V steps, each waiting for its clamp time x VOUT x 8.8A / 1.8W, then DISCHk below 1.0V; a clamp run past 52.8mJ, 45J in one discharge or CLAMPk high for 10s opens DCON |

Behaviour per converter:

- Start: host OE = 1 with ENk high, no fault cause and the trip levels read back. DCONk
  closes 18ms before the legs may switch; the 3.9ms soft start begins at the measured
  output.
- Host OE = 0 stops switching and keeps the output connected, so a restart needs no
  new 18ms wait. With MODE.DISCHG = 1 the stopped output discharges through the clamp:
  VLIM steps down from VOUT_PRE, at most every 1ms, never while CLAMPk is high (the
  clamp carries more than 0.08A, 0.036A to 0.124A with the comparator offset). Steps
  are 0.1V where the clamp cannot conduct yet, then start at 10mV and adapt to the
  clamp energy of the last step (upper bound 8.8A x VOUT x CLAMPk high time t_h), so
  each pulse stays under the AOD4184A single-pulse limit (8.8A at 20.5V for about
  0.3ms: 52.8mJ). Each step waits for the longest t_h seen x VOUT x 8.8A / 1.8W (73 x
  t_h at 15V; twice after the first pulse). The clamp is linear, so its loss is C x
  VOUT x dV/dt; on the clamp model (`test_rpbb_dis`) 254uF to 47mF from 15V stay at or
  below 1.86W per step interval with pulses up to 13.4mJ; 254uF takes 171ms, 47mF
  3.2s. Below 1.0V DISCHk goes high. Aborts (DCON open, legs off): one CLAMPk run past
  52.8mJ, counted by core 1 every tick; 45J of clamp energy in one discharge (4.5W for
  10s); CLAMPk high for 10s without a break. While the discharge runs, CLAMPk is no
  over-voltage event. The discharge current flows backwards
  through the output shunt and reads 0 on the TP181A1. A start waits until VLIM is
  back above the target; DISCHk is low one tick before the legs switch again.
- ENk low stops the converter and opens DCONk within one tick; core 0 resets the
  registers and takes the block off the bus at its next step.
- The precision VOUT (ADS131M08) trims the target by up to +-0.5V while its frames are
  at most 1.99ms old; without fresh frames the trim returns to 0 and the converter
  regulates on the RP2354B reading of VOUT_PRE (1% divider). This is not a fault.
- A host start with MODE.DISCHG still 1 ends the discharge at once.
- A start with the output above the new target is taken at once, and OE never falls
  back to 0 on its own for it (project decision 2026-12-05, as a TPS55285): the soft
  start ramps down from the measured output. With FPWM 1 the boost leg returns the
  charge to VIN within the -1.0A clamp (12V to 5V without load on the plant); with
  FPWM 0, or more than that clamp takes, a braking stop follows and the discharge's
  VLIM steps pull the output down through the clamp, under the same interval and
  energy rules, until the stop ends below 112.7% of the target. From the first step
  until the VLIM level read back covers the target again, TRIP_Vk does not count
  (TRIP_Ik does), CLAMPk is no over-voltage event, and no start is sent.
- Faults latch both converters (D4) and clear both OE bits; a DAC read-back latch
  stops both too (project decision 2026-12-05). Three failed read-backs in a row take
  about 11ms at 100kHz (3.6ms per write and read-back; accepted by the project), and
  they block the core 0 main loop for that long while the I2C interrupts and the 1ms
  heartbeat watch run on; a host OE = 1 releases the
  latch once no cause is present. A braking overvoltage and a clamp event (CLAMPk) stop
  only their own output and resume. An NTC reading below -30.0C counts as open: that
  converter does not start, and a running one latches. The DAC levels stay as they are
  on a latch.

Host suites: `test_rpbb_map`, `test_rpbb_ctl`, `test_rpbb_sup`, `test_rpbb_dis` and `test_rpbb_e2e`, which
drives both register models over their I2C adapters into two plant simulators: soft start
to 5.0V and 12.0V, a change to 9.0V, OE off and on, an EN reset, an overtemperature latch
and its release, and the DAC read-back count.

Current limitations:

- The control tick's run time for both converters on core 1 is not measured; the plan
  budgets 900 cycles (6us).
- FB_OVP, HICCUP, SPREADSPECTRUM, FSW and DISCHG_2 are stored and read back, not acted
  on: the 115% OVP stays on, a short circuit latches, the frequency stays 401.07kHz,
  DISCHG_2 changes nothing.
- A clamp pulse under the CLAMPk filter (10us at 8.8A: 88uC, under 0.88mF at a 0.1V
  step) is not seen; the steps then come every 1ms, at most 0.88mF x 15V x 100V/s =
  1.32W. The clamp's response to a VLIM step is not measured on a board.
- With FPWM 0 and no load, a pulled-down output ends below 112.7% of the target (5.58V
  for 5.0V on the plant), as a TPS55285 in PFM; a load takes the rest.
- No calibration storage: the CC6905 zero is the 1.650V default.
- `pwm A B` is refused while a converter runs; a converter asked to run gets its legs
  only after both compare ring halves hold control words (2 ticks).
- The console runs at most one command per main loop pass, between two supervision
  steps; the longest output (`help`, about 65ms at 115200 baud) delays a host's OE
  write by that long.

### Servo programmer

KST and Chaservo servos (two brands with one programming protocol): the protocol core, the
RP2350 pin driver, the IOmcu's programming port (its own pin, GPIO 13 by default, with servo
PWM from the servo tester or the programming protocol, and either the PD mini or the carrier
programming port's fixed 5V supply), link pages 0x32 and 0x33 and the panel's link module
are built and host-tested against a servo, line and supply model; the SERVO screen's
programmer (PROGRAM) reads, edits, writes, saves and loads through them, switches the
selected controllable supply off for 1s and on at CONNECT with the output on and at LEAVE
after a write, and holds the servo type the operator sets on its TYPE row, host-tested
against the same model with a servo that enters programming from a power-up only
(`test_kst_prog_cycle`, `test_kst_panel_type`): [the screen](docs/ServoProgrammer.md), [the
ports](docs/Link.md#the-programming-ports), [the protocol on a port](docs/LinkKST.md), [what
a bench has to measure](protocols/kst/README.md#what-is-measured-and-what-is-not).

The programmers' common frame (`shared/ui/include/prog_servo/sprog.h`, `shared/ui/prog_servo/sprog.c`,
`sprog_draw.c`, `sprog_page.c`): one page shape (tabs, a row grid of 5 lines at a 56px pitch,
the SERVO head, notes with a pager, the bottom line), the presses (tap, 2s hold due on the
next tick, STOP on the press from any contact, step keys with repeat), the keypad, the
keyboard, lists of up to 7 entries and hold pages with folding and parts. It is built and
host-tested on a fake brand of 2 tabs and 9 rows (`test_sprog`, `test_sprog_draw`,
`test_sprog_page`). Both programmers draw, take presses and open their editors and pages
through it: a brand fills the view and switches on the frame's result; the frame calls no
brand: [the frame and what a new brand supplies](docs/Screens-bench.md#servo-programmer-frame).
Code lines in `shared/ui` (`tools/check_sizes.py`) at main `abb5849b8`: the frame 1,798,
KST 3,228, Hitec 3,706, 8,732 in sum, against 8,382 for KST (4,080) and Hitec (4,302) at
`6f1449dc2` with no frame. The sum is 350 lines more than the two brands held without it; the design's
estimate of 7,090 (frame 1,450, KST 2,650, Hitec 2,990) is 1,642 below it. `shared/ui`
holds 110,776 code lines in all.

Hitec servos: the wire core, the RP2350 pin driver and link page 0x34 (raw transactions on a
programming port, with a POWER cycle at 4800 to 6000mV) are built and host-tested against a
line and servo model; the register models of both families (parameters, encodings, model
identification, write plans; `protocols/hitec/hitec_reg.c`) are host-tested against bench
reads and captured writes; the session state machine (entry of both families, reads, write
plans with their read-back, moves, leave; `protocols/hitec/hitec_session.c`) is host-tested
against a servo model; the live loop's core (`protocols/hitec/hitec_live.c`: target mapping,
reach, slew, the judges of a pass, FIND STOP) is host-tested and drives MOVE SERVO; the
panel's link half (`shared/bench/hitec_link.c`), which runs a session's steps on page 0x34,
is host-tested against the page; the SERVO screen's Hitec programmer
(`shared/bench/hitec_prog.c`, `shared/ui/prog_servo/hitec_panel*.c`,
`firmware/panel/main/panel_hitec.c`) connects, enters, reads both series, edits, writes with
a record of the values before each write (`shared/bench/hitec_prog_write.c`,
`shared/bench/hitec_card.c`, `firmware/panel/main/hitec_record.c`), saves the session's
backup before the first write, saves and loads servo files in `BENCH/HITEC/CONF`, reads what
a write's plan depends on a second time and refuses the write where two reads differ,
restores the session's backup, with the unit confirmed by a 2s hold for a D series servo and
a classic one without a serial (`shared/bench/hitec_prog_unit.c`), writes a classic servo's FACTORY DEFAULT
(`shared/bench/hitec_prog_file.c`, `shared/bench/hitec_card_run.c`,
`shared/logfile/servo_store.c`, `firmware/panel/main/hitec_files.c`) and leaves through
them, and is host-tested against the page, the servo model and a card in memory
(`test_hitec_prog`, `test_hitec_prog_safe`, `test_hitec_prog_codes`,
`test_hitec_prog_write`, `test_hitec_prog_file`, `test_hitec_prog_backup`,
`test_hitec_prog_chain`, `test_hitec_prog_unit`, `test_hitec_prog_reread`, `test_hitec_card`,
`test_hitec_card_run`,
`test_ew_a`, `test_ew_pio`, `test_ew_line`, `test_ew_id`, `test_ew_map`, `test_ew_guard`,
`test_ew_session`, `test_ew_session_write`, `test_ew_text`, `test_ew_session_text`,
`test_servo_store`, `test_hitec_panel`, `test_hitec_panel_states`, `test_hitec_panel_write`,
`test_hitec_panel_file`): [the screen](docs/HitecProgrammer.md).

A D series line receives with a pull-up on the wire or, with Hitec D receive on the Hitec
tab's MORE list at PRECHARGE (register 23 of the page, protocol 4.24, the panel's only write
to it), by precharge and sample with no pull-up: the decoder host-tested, the receive
measured on one D485HW with the bench reader it is built from: [the
page](docs/LinkHitec.md), [the
receiver](protocols/hitec/README.md#receive-by-precharge-and-sample). A run's writes on a
Hitec servo (`shared/bench/hitec_prog_run.c`, `shared/ui/prog_servo/hitec_panel_run.c`: LEFT END and
RIGHT END in travel units, the run's 2s start hold as the consent, the backup file before
the run's first write) are host-tested against the same page and servo model
(`test_hitec_prog_run`, `test_hitec_panel_run`) and used by LIMIT RUN and RUDDER AUTO
through `servo_limit_seam.c`: [Runs](docs/HitecProgrammer.md#runs). MOVE SERVO on the D
series TRAVEL tab (`shared/bench/hitec_move.c`, `shared/ui/prog_servo/hitec_panel_move.c`: the horn
moved to the position edited while SAFE, `-`/`+` keys, the judges, the end with the servo's
restart and a compare, every hard end an error) is host-tested against the page and a servo
model whose horn follows its target (`test_hitec_move`, `test_hitec_panel_move`); its
thresholds are not measured on a bench: [MOVE SERVO](docs/HitecMove.md). FIND STOP inside
the same loop (the search from the neutral outward to a bind, the end point into the draft,
nothing written) is host-tested against the same model with a horn held at a block
(`test_hitec_find`, `test_hitec_panel_find`).

### Servo label

The label of a servo id for a Supvan T50M Pro label printer is built and host-tested; SERVO
LABEL's PRINT row and the debug console print it. `shared/ui/label/label_bitmap.c` holds the printer's column-major bitmap,
48 bytes a column, least significant bit first; reading (0, 0) on a 40x30mm roll is column 0,
head row 351, and (319, 223) is column 223, head row 32 (`test_label_bitmap`).
`shared/ui/label/label_layout.c` places the QR (Quick Response) code from the vendored qrcodegen
1.8.0 (`third_party/qrcodegen`) at level M, versions 1 to 3, quiet zone 2 modules, beside or
over the prefix, the serial and DUT NAME, for rolls of 15 to 48mm by 20 to 100mm
(`test_label_layout`). Where the height drops a DUT NAME line, the id is joined in one line over DUT NAME in
smaller faces; where no pair of faces fits, DUT NAME stands alone and the id is in the code
only: on 25x25mm `WING LEFT` is one line of 10x20.
`render_label` writes a label as a PNG in reading orientation; the host
suite compares 11 labels with `test/host/fixtures/label/`, and `test/tools/test_label_qr.py`
decodes their codes with OpenCV or zbarimg. Print quality and a scan of a printed label are
not measured.

`shared/ui/label/print_ctl.c` is the printer's Bluetooth LE client on the `blec` task
(`firmware/panel/main/panel_print.c`): the bound address, a link made for a request and ended
30s after the last answer, a QUERY for the roll, the layout and one print buffer encoded each
5ms poll in one heap block, the PRINT job and the counter's verdict, 23 errors with EN and DE
texts. It is host-tested against the simulated printer of `test/host/sv_sim.h` behind a
scripted host stack that serves the GATT table the station read (H0): every error, the
printer gone at each stage, the MTU at 130 and 131, the linger at 30,000ms, and a
23-character id and DUT NAME decoded from the stream the printer joined
(`test_print_ctl`, `test_print_ctl_ends`). The console's `print test` and `print id <id>`
on the station are step H1: the first link of a session took 4.94s, later ones 0.1s to
0.8s, the MTU was 240, the build 37ms to 42ms, a 40x30mm label 4.2s to 6.7s from the request
to its verdict, and an IMU at 100Hz with the Dial linked lost no frame during a job.

The screens' side of printing is `shared/ui/label/print_req.c` (the requests and the view the frame
task reads) and `shared/ui/label/wireless_printer.c`: SETUP > WIRELESS > PRINTER with 8 rows, SEARCH
fed by the controller's scan (`PRINT_REQ_SCAN`: public addresses `A4:93:40`, 10s, refused while
ARMED, while a job, a scan or a device update runs, waiting up to 10s for Bluetooth LE), the
bind into `prn_ble` and `prn_name`, and the frame-task tick that marks a printed servo and puts a
request's error on the band. SERVO LABEL's PRINT row (`servo_label_rows.c`) sends the active
servo's id and DUT NAME, reads PRINT AGAIN for one of the session's last 8 ids printed and for a scanned or typed id, follows
the job and keeps its verdict, and is locked with its reason. `print_ctl_busy()` counts a scan,
so a device update is refused while one runs (`test_wireless_printer`, `test_print_ctl_scan`,
`test_servo_print_row`; `test_print_ctl_ends` holds that a printer gone after a silent job is
not sought past the 30s linger). A print from the screen on the station is step H3b.

### Printer description files

`protocols/prnengine` drives a label printer from a text file of data,
`protocols/printers/<id>.prn` (format reference in
`protocols/printers/README.md`). The reader takes a
file of at most 8,192B into a fixed 6,080B spec with no heap, or refuses it
with a code E01 to E30 and a line. The engine renders templates, builds
pages and chunk or row frames, joins answers and runs QUERY and PRINT jobs
in a 2,048B job. `supvan-t50m-pro.prn` (MIT) drives the T50M Pro with the
same bytes as `protocols/supvan`: the pages, the literal stream and the
data frames of the station's capture H0 byte for byte, each of its 29
writes, and `sv_job` beside the engine through every scenario of
`test_supvan_job` and `test_supvan_job_ends` with each write's bytes, kind
and time equal (`test_prn_job_vs_sv`, `test_prn_image`). The reader, the
templates and the job also run in `test_prn_parse`, `test_prn_tmpl`,
`test_prn_job` and `test_prn_fuzz`; `tools/printer_files.py --check` reads
every file of record in CI and agrees with the C reader on 3,000 changed
files (`prn_parity`). `orgsta-s001.prn` (MIT)
describes the ORGSTA S001 from the station's decode of 2026-12-02;
`test_prn_s001` runs it against a fake S001 byte for byte. Its 12mm
labels take the narrow layout (`test_label_narrow`): the code at 3 dots a
module. No S001 label has printed from the panel yet, and the reading of
3-dot codes by a phone or scanner is a station check.
`shared/ui/label/prn_ble.c` builds a `protocols/bleuart` profile from a spec
(`prn_profile_of()`) and lists a scan's devices by `prn_match()` over
several specs (`prn_ble_match()`), each with its spec's index and score
(`test_prn_ble`). The central writes up to 244B without response as
`BLEU_ACT_WRITE_NR_EXT` and sends it again 10ms after full host buffers,
for up to 1,000ms (`test_bleuart_ext`); a service in the Bluetooth base is
searched in 16 bits (`test_bleuart_profile`).
The panel reads up to 16 card files of `BENCH/PRINTER/CONF` beside the
built-in file into an index (`shared/ui/label/prn_index.c`): each file's id,
name, version and match lines, or its code and line; the 17th file on is
counted (E31), an unreadable one is E32. One file drives the printer of an
id: a card file of a higher version than the built-in's, else the
built-in, else the card file; `prn_drv` naming no loading id leaves the
controller without a file, and every request ends `NO PRINTER FILE` with no
link. A scan matches every file in force, the highest score winning, ties
to the built-in and then the lower id (`test_prn_index`). SETUP > WIRELESS
> PRINTER's Driver row and list, SEARCH's file names, `NO PRINTER FILE
MATCHES`, BIND into `prn_drv` and the Roll list of a file of fixed rolls
run in `test_wireless_printer_drv`; the controller without a file and the
picked roll in `test_print_ctl_spec`.
`tools/mutate.py --files protocols/prnengine/prn_tmpl.c` makes 77 mutants: 67 killed, 6
do not compile, 4 survive. The 4 change the condition that leaves `{ck:svpage}` to
`prn_page_fill()`. No file the reader takes can tell them apart: an svpage token is
never a length token, and the checksum of that kind is 0, the bytes the skip leaves.

A release carries the files of record as one signed bundle,
`rcbench-printers-vX.Y.Z.txt` (`tools/printer_files.py --bundle`, read
back by `--check-bundle` in CI and at the tag). `shared/prnfiles` takes a
bundle only with a signature that verifies, reads it strictly with codes
B01 to B14 and a line, and writes a file to the card through `<id>.NEW`
and a rename only over no file or a lower version; a card file of the
same or a higher version, and one the reader refuses, stay
(`test_prn_bundle`: every refusal, the 16-file and 65,536B limits, each
row of the version rule, a failed write or rename leaving the old file).
The C and the Python reader agree on 800 changed bundles
(`prn_bundle_parity`). The download goes by the device images' DEVICE job
(`test_wa_fetch_dev`); the PRINTER FILES row on UPDATES' devices' page is
`test_upd_prn`. The fetch on the station is step H-P3.

## The tree

[Building: The tree](docs/Building.md#the-tree) lists the directories and what
each holds. `git ls-files <directory>` lists the files of one.

### Who compiles what

| Module | panel | iomcu | host |
| --- | :-: | :-: | :-: |
| `gfx` · `theme` · `touch` · `ui` · `settings` · `logfile` · `files` | yes | | yes |
| `link` · `bench` · `outputs` · `servo` · `safety` · `can` · `text` · `mstime` · `base` · `fwupdate` · `rxbus` · `sumd` · `crsf` · `exbus` | yes | yes | yes |
| `artwork` · `esc` · `webaccess` · `clock` | yes | | yes |
| `ppm` · `i2c_txq` | | yes | yes |
| `sense` · `pdmini` · `phase_tap` · `kst` · `hitec` · `dshot` · `passthru` | yes | yes | yes |
| `escwire` · `openyge` · `la` · `rxuart` · `sbus` · `ppmin` | yes | yes | yes |
| `witmotion` · `la_sr` | yes | | yes |
| `hc05` · `dial` · `ledstrip` · `mcp4728` | | | yes |
| `tps55285` · `rsn9` | | yes | yes |
| `ncore` | | | yes |
| `bleuart` · `dialknob` · `vibe` · `rcnode` · `bleota` · `devupd` · `scanner` · `supvan` · `prnengine` · `prnfiles` · `plane` | yes | | yes |

Each module carries one `CMakeLists.txt` that registers an IDF component under
`ESP_PLATFORM` and a static library otherwise. The panel sets
`EXTRA_COMPONENT_DIRS`; the IOmcu and the host suite use
`add_subdirectory()`. Includes are flat: `#include "gfx.h"`. A module under
`protocols/` includes nothing from the rest of the tree, and its `rp2350/`
folder is built by the IOmcu only; `tools/check_protocols.py --check`
fails on an include that leaves the module, on a public header that does
not compile as C++17 and on a core C file that does not compile as strict
C11.

## Tests and CI

CI (continuous integration) runs on GitHub Actions. The workflows, their
triggers and what each runs are in the table in
[Building: CI](docs/Building.md#ci).

Not in CI: clang-tidy over `firmware/`, which needs the ESP-IDF and pico-sdk headers to
compile each file, and cppcheck's style class over `firmware/`, which reports 12 findings
there with cppcheck 2.17. The cppcheck step over `shared/`, `protocols/` and `test/host/`
resolves the headers under `shared/*/include`, `protocols/*/include` and `test/host`, and
reports no finding. clang-tidy reports none over the same files except
`test/host/render_screen.c` and `test/host/bench_frame.c`, which CMake does not build and so
have no compile command; `tools/render_ui.py` builds the first with `-Werror`, and cppcheck
reads both. The firmware check enables cppcheck's warning, performance and portability
classes. A completed CI wait for `docs.yml` and `release.yml` is not recorded here.

The host suite is more than 1,000 binaries, one line per case.
`test/host/CMakeLists.txt` lists them, one name a line, and
`ctest --test-dir test/host/build -N` prints them. A name in backticks on this page is a
binary CMake builds.

The harness is `test/host/greatest.h`, written for this project. `CHECK_EQ` compares
integers and pointers as `long` and does not compile on a floating operand; `CHECK_FEQ`
compares floating values exactly, `CHECK_NEAR` within a tolerance (`test_harness`, and the
ctest `harness_check_eq_refuses_float`, which passes when the compiler stops at the
static assertion). `test/host/touch_feed.h`
feeds the router, one screen or one widget frames of contacts through
`touch_tracker_update()`, as the panel does, so a touch case cannot use an event sequence
the tracker does not emit. `test/host/tick_wrap.h` runs a case with the clock started at
tick 0 and again a chosen number of ms before the 32-bit millisecond count wraps at 2^32ms,
and a failure names the start it happened at. `test/host/guard_canvas.h` puts 8
guard pixels above, below and beside a canvas, so a pixel written off the canvas fails the
plain build and not only the sanitizer one.

No servo, ESC, HC-05 module or Bluetooth sensor is connected to a host suite. Each runs
against a model: `test/host/kst_sim.h`, `hitec_sim.h`, `ew_sim.h`, `ew_sim_text.h`,
`oy_sim.h`, `hc05_sim.h` and `ble_sim.h`. What each suite holds is in the `@brief` of its file
and in the block below it; the [list of the suites](#the-host-suites) is written from them.

The host suite takes 6.2s on one x86-64 host, 8.1s in the sanitizer build, and ctest stops it
after 120s. `tools/mutate.py --files shared/safety/heartbeat.c --max-mutants 0` makes 45 mutants
and the suite fails on 42. The other 3 give the result of the original for every input, so
no test can fail on them: in `heartbeat_mon_window()`, `>` to `>=` and `HEARTBEAT_MAX_GAP_MS`
to `HEARTBEAT_MAX_GAP_MS - 1` on line 70 set a window of exactly 150ms to the 150ms it
already is, and `>` to `>=` on line 73 stores the window already stored. A defined test case that is never called fails the build
(`-Werror=unused-function`). `tools/check_docs.py` holds the list of the
binaries to `test/host/CMakeLists.txt`. Of the 37 `test_kst_*` binaries, 34 run against the servo and
line model in `test/host/kst_sim.h`; no servo is connected. 5 run the core of
`protocols/kst/`.

The panel's card task and its table over the storage component,
`firmware/panel/main/panel_files.c`, are not host-tested. The card task of the FILES tests
(`test/host/files_host_io.c`) copies the logger's open files at each read of the bench, as the
panel's does, so a report LOGS opens after FILES last read the bench is checked against the
bench read again.

ctest also runs these cases outside the suite executables: `esc_parity`
(`test/host/fuzz_parity.py`, Python 3) changes the profiles of record in structure and in
text, 1500 cases from each of 2 fixed seeds, reads each with `tools/gen_esc_profiles.py`
and, through `test/host/esc_parse_dump.c`, with `esc_profile_parse()`, and fails on a file one
takes and the other refuses or the two read differently; `kst_headers_cxx` calls the module
through its 7 headers from C++11, when the host has a C++ compiler, `hitec_headers_cxx`
through its 6 headers, `i2c_txq_headers_cxx` calls the core from C++11, and
`escwire_headers_cxx` is built and run; `sense_trace_tool` runs `tools/sense_trace.py` on a
synthetic console log (`test/host/test_sense_trace_tool.py`).

Coverage floors: 94% overall, 85% for every file; of the branches 95% in `shared/safety`,
93.5% in `shared/outputs` and 91% in the files that read outside input, with a floor for each
file as well. `tools/coverage.py --check` fails below a floor, when the whole percent in the two READMEs is more than 1 percentage point from the
measurement, and on a C file under `shared/` or a core file under `protocols/` that is in
neither of its two lists, is not compiled, or has no counters. The files of
`firmware/node/main`, `firmware/nodecore`, `firmware/devota` and `firmware/rpbb/core` that a
suite compiles count too; its list `NO_HOST_TEST` names the others. CI runs `--check` on every
event. `render_ui.py --check`, `render_dial.py --check` and `render_node.py --check` hold
more than 1,500 committed screenshots to the current render, each view in English and in German, and `render_ui.py --fit` fails on a string that
overflows where it is drawn, in either language, except an English overflow it lists as
known (none listed). `image_slot.py` holds the panel image to the smaller of its two update
slots.

`stack_check.py --iomcu` holds each IOmcu core's deepest chain, one interrupt and 256 bytes
to the core's stack: core 0 reaches 1748 of 4096 with 528 for an interrupt. `stack_check.py`
holds each panel task's deepest chain on the ESP32-P4, decoded from its RISC-V code, and
1024 bytes to the task's stack; the main task reaches 5424 of 8192. `frame_cost.py --check` holds 38
modes to ceilings of L2 fills under the P4's caches; the bench frame has no ceiling while
the PSRAM bandwidth is not measured, and `test_frame_cost.py` measures five modes twice,
from paths of different lengths, and fails on one fill of difference.

`psram_bss.py` holds the panel image's static internal RAM to 240,000 bytes. The panel prints
the RAM free at run time, and every stack's high-water mark, on its console. `check_docs.py` holds the protocol version, the heartbeat and link timings, the
heartbeat and CAN pins, the coverage floors, the stack margin, the servo test's constants
and the ESP-IDF and pico-sdk tags the pages state to the headers, the tools and `ci.yml`.
`check_sanitizers.py` holds every compile command of the sanitizer build to
`-fsanitize=address,undefined -fno-sanitize-recover=all`.

### The host suites

One line a suite, in the order of `test/host/CMakeLists.txt`: its `@brief`. The list is written by
`tools/gen_status_suites.py --write` and held by `--check` in CI; edit the brief in the test file,
not this list. When git reports a conflict between the marks, run `--write` and take its result.

<!-- suites -->
- [`test_about_screen`](test/host/test_about_screen.c): ABOUT (`about_screen.h`): SETUP > PANEL's About rcbench opens it, BACK and the home tag return to PANEL's list as it was left, the bar and a drag scroll the column to its last row, PAGE UP and PAGE DOWN move a screen, and the column follows the language.
- [`test_acc_cal`](test/host/test_acc_cal.c): The accelerometer's 6-position calibration (`shared/bench/acc_cal.c`).
- [`test_action_fill`](test/host/test_action_fill.c): The colours of an output-action button by state, in both themes (`ui_action_fill()`), and the reason a tap on a refused one puts in the alert band (`ui_action_refused()`).
- [`test_adxl345`](test/host/test_adxl345.c): The ADXL345's codec (`shared/sense/adxl345.c`): the set-up's writes, the SPI command byte, an axis from its bytes, `FIFO_STATUS`'s entries and the self-test's limits, against the data sheet, Rev.
- [`test_analyser`](test/host/test_analyser.c): What the analyser decides: which state word it shows, and that a failsafe frame is never presented as if it were live.
- [`test_analyser_lanes`](test/host/test_analyser_lanes.c): The RECEIVER screen's lanes (`analyser_lanes.c`): the colour of a trace in failsafe, a bar that points down, a trace on a canvas that leaves no room, and the lanes an open list covers: a lane is skipped only when the list touches it on every side.
- [`test_analyser_map`](test/host/test_analyser_map.c): RECEIVER's MAPPING tab (`analyser_map.c`): every servo PWM output of the binding has a face on every board, whichever view OUTPUTS has; a tap opens the receiver list, which maps the output; the list covers no OFF, closes with the screen and with its output, and writes nothing on an ARMED bench.
- [`test_analyser_pass`](test/host/test_analyser_pass.c): The RECEIVER screen's pass-through part (`analyser_pass.c`): the switch in the footer's middle slot, its refusals, OFF on the press, the state and reason in the right slot, and the list of mapped outputs on RAW DATA.
- [`test_analyser_pass_arm`](test/host/test_analyser_pass_arm.c): ARM and DISARM of the receiver pass-through on the RECEIVER screen (`analyser_pass.c`): the right footer slot while the pass-through is enabled, the 2s hold through the arming service (`servo_screen_rx_post()`), DISARM on the press, the answer waited for, and what leaving does.
- [`test_analyser_pass_gaps`](test/host/test_analyser_pass_gaps.c): The RECEIVER screen's pass-through part (`analyser_pass.c`): the places the other two suites leave: which feeds show ARM, a second contact beside the ARM hold, OFF on a press while the line is only asked for, an ARM refused because a SERVO run holds the surface role, and the footer and the list for a state, a reason and a pulse width the other cases do not draw.
- [`test_analyser_raw`](test/host/test_analyser_raw.c): RAW DATA of the RECEIVER screen on the PPM bus (`analyser_raw.c`): the widths of the newest frame in place of the bytes.
- [`test_analyser_supply`](test/host/test_analyser_supply.c): The supplies of the RECEIVER screen (`analyser_supply.c`) on the real screen under the router, against a PD mini that takes a command one or more frames after it is asked, and the IOmcu's pass-through and output bank (`rx_pass_rig.h`).
- [`test_analyser_supply_disarm`](test/host/test_analyser_supply_disarm.c): DISARM on RECEIVER switches the servo rail off and leaves no supply coming on: whoever switched it on, in a hold on either ON, and with an ON on its way (`analyser_supply_all_off()`).
- [`test_ang_node`](test/host/test_ang_node.c): The angle node's controller on the panel (`ang_node.h`): the angle role's handler on the rcnode central, over a scripted host stack and node.
- [`test_ang_source`](test/host/test_ang_source.c): ANGLE SOURCE NODE on the panel's side of the link (`ang_node.h`): every frame of the angle node goes to the node's own IMU model, whose reading the frame task hands to the servo runs as the IMU's.
- [`test_arm_refused`](test/host/test_arm_refused.c): A refused ARM returns the screen that asked to SAFE, and nothing else.
- [`test_arming`](test/host/test_arming.c): The rules that decide whether something spins.
- [`test_arming_owner`](test/host/test_arming_owner.c): Who asked the arm in force or waiting (`arming_owner()`): set when the ask is taken, gone with the arm, and an arm cancelled before it landed publishes its stamp as refused, so the screen that asked can read the end.
- [`test_art_fetch`](test/host/test_art_fetch.c): The order of the transactions that fetch a board's drawing.
- [`test_art_store`](test/host/test_art_store.c): Keeping a board's drawing in the panel's flash.
- [`test_as5600`](test/host/test_as5600.c): The AS5600 magnetic angle sensor (`as5600.h`), the output encoder: its codec and driver against a modelled part (`fake_ina.h`), its slot in the sampling schedule (`sense_sched.h`) and its place in the sensor service's snapshot (`sense_svc.h`).
- [`test_bal_bind`](test/host/test_bal_bind.c): SETUP > WIRELESS > BALANCE NODE from the glass to the link: SCAN FOR NODE and BOUND NODE tapped through the setlist's touch path, SEARCH's found list and its bind question (`wl_search.h`), the pane's queue, the panel's frame and `blec` glue (a model of `panel_bal.c`'s order), the controller (`bal_ctl.h`) and a node that answers at once (`wl_bind_rig.h`).
- [`test_bal_cfg`](test/host/test_bal_cfg.c): The balance node's own name on the panel (`node_cfg_link.h` through `bal_ctl.h`) against the scripted host stack and node of `bal_rig.h`.
- [`test_bal_ctl`](test/host/test_bal_ctl.c): The panel's balance node controller (`bal_ctl.h`) against the scripted host stack and node of `bal_rig.h`.
- [`test_balance`](test/host/test_balance.c): What the balance screen decides: both panes draw, the tabs switch them, the blade arithmetic, and no line of guidance runs off its card.
- [`test_band_hwstop`](test/host/test_band_hwstop.c): SETUP > PANEL > Hardware stop: the band's red HWSTOP chip in FAULT's place while the heartbeat bit stands, the band as without the setting while it is OFF, the STOP latch's grace over both, the setting kept by its key, and the chip and its box at the band's width in both languages. The IOmcu's side is held as well: the bit clears with the line and no CLEAR, while the arm latch waits for one. An ARM the IOmcu refuses names the heartbeat wire and the stop button from the same bit.
- [`test_band_rxpwm`](test/host/test_band_rxpwm.c): The RX>PWM chip of the band (`ui_band.c`): shown while the receiver's channels drive PWM outputs, in LIVE and HOLD, with its help bubble.
- [`test_band_supply`](test/host/test_band_supply.c): The band's supply chip: what it knows of an output (`band_supply.c`), its facts from the links (`band_supply_src.c`) and its place in the band (`ui_band.c`).
- [`test_base_helpers`](test/host/test_base_helpers.c): The helpers of `shared/base` beside SHA-256: the two CRC-32 (cyclic redundancy check) functions held to the published check value and to each other, and the numbers in bytes held to their written-out order.
- [`test_base_sha256`](test/host/test_base_sha256.c): SHA-256 (Secure Hash Algorithm) as the updates use it (`base_sha256.h`), held to the test vectors of FIPS (Federal Information Processing Standard) 180-2 appendix B and to the padding boundaries: 55 bytes is the longest message whose length fits its last block, 56 the shortest that needs another, 64 a block exactly.
- [`test_bench`](test/host/test_bench.c): The bench model: the fixed-point wire form of `bench_state`, and a simulator that declares its output as simulated.
- [`test_bench_loss`](test/host/test_bench_loss.c): The counts of the link's losses and of new faults (`shared/safety/bench_loss.c`).
- [`test_bench_pair`](test/host/test_bench_pair.c): One bench state across the local IOmcu and the servo node (`shared/safety/bench_pair.c`): the ARM's order and its refusals, the card's wait at its limits and across the clock's wrap, the additive ARM in one direction only, every SAFE taking both, the node's reports as errors once each, the run's power after the hold and its RUN deadline, the channel stream's late gaps, the accept card, the band's chip.
- [`test_bench_pair_acts`](test/host/test_bench_pair_acts.c): What the bench's one state across two IOmcus does and forgets at each end (`shared/safety/bench_pair.c`): the `SRV_SAFE` and the OFF of the ARM's power on every way out, what a STOP, an error or a lost node leaves behind for the next ARM, which frame is the first to judge, and how the actions merge.
- [`test_bench_pair_halts`](test/host/test_bench_pair_halts.c): The servo node's own halts as errors of the bench's one state (`shared/safety/bench_pair.c`): a stall stop on the node (`RCNODE_SEV_STALL`) and a THROTTLE aged out on the node (`RCNODE_SF_THR_AGED`), each one error of its own kind, once an episode, while the node is involved.
- [`test_bind_link`](test/host/test_bind_link.c): A binding on the link: the panel's write and read sequences (`shared/outputs/bind_link.c`, `shared/link/link_port.c`) against the IOmcu's page rules and its prepared pages (`shared/outputs/` `outputs_pages.c`, `out_stage.c`), over a modelled bus.
- [`test_bleota`](test/host/test_bleota.c): `protocols/bleota`'s codec at its limits: every control write and notification round-trips, every wrong length and unknown kind is refused, a CREDIT whose limit lies before its next offset and a FAIL code past the last are refused, and a chunk's length and the MTU's chunk size hold at both ends; the image head is checked field by field; random writes decode only to their own bytes, and the device side takes them without a read or write outside its buffers.
- [`test_bleota_dev`](test/host/test_bleota_dev.c): The device's side of a bleota transfer (`bleota_dev_t`): BEGIN's refusals before anything opens (kind, size against the slot, the running version, protocol and flags, a BEGIN while busy), the confirmation of both kinds at 999ms and 1,000ms with a stuck key and the 30s window, the buffer's order with a skipped chunk answered once, a repeat, an overlap and a chunk past the limit, the credit steps and their gap mark, the image head checked before the first write, END early, the SHA-256 compare, the install and the restart (also after an ABORT or a lost link while it runs, and after a BEGIN, HASH or END sent again), the idle timeout, a failed open or write and a lost link, and a lost link or an ABORT while the caller opens the slot, writes or finishes the SHA-256 outside the device's lock: exactly one release follows and a new BEGIN starts.
- [`test_bleuart`](test/host/test_bleuart.c): The BLE central of `protocols/bleuart` (`bleuart.c`) against the scripted peer of `test/host/ble_sim.h`: the connect sequence, the stream and every timeout.
- [`test_bleuart_adv`](test/host/test_bleuart_adv.c): The data side of `protocols/bleuart` (`bleuart_adv.c`): the advertising data parser, the scan list and the address text.
- [`test_bleuart_backoff`](test/host/test_bleuart_backoff.c): The connect backoff of `protocols/bleuart`: a bound peer that does not answer, alone and beside a Dial on the same hub (`hub_rig.h`).
- [`test_bleuart_ext`](test/host/test_bleuart_ext.c): `protocols/bleuart`'s long write, 16-bit characteristic UUIDs, the scan by address prefix and the hub's seven clients, against the scripted peer of `test/host/ble_sim.h` and the hub rig.
- [`test_bleuart_fair`](test/host/test_bleuart_fair.c): The queue of `protocols/bleuart`'s hub (`bleuart_hub.c`): every connect that waits for the host stack's one scan or connect gets the slot after at most one attempt of each other client.
- [`test_bleuart_hub`](test/host/test_bleuart_hub.c): Several bleuart machines on one host stack through the hub of `protocols/bleuart` (`bleuart_hub.c`), each against its own scripted peer of `test/host/ble_sim.h`.
- [`test_bleuart_link`](test/host/test_bleuart_link.c): The BLE central of `protocols/bleuart` (`bleuart.c`) against the scripted peer of `test/host/ble_sim.h`: the write path, the sensors it refuses, the link's end in every state, reconnect, scans beside a connect, OFF, late answers and the bound address.
- [`test_bleuart_profile`](test/host/test_bleuart_profile.c): The profile and the owner of `protocols/bleuart` against the scripted peer of `test/host/ble_sim.h`.
- [`test_board_ask`](test/host/test_board_ask.c): The question IS THE MODULE ON THE RBMOD CARRIER?
- [`test_board_drawing`](test/host/test_board_drawing.c): The IOmcu's drawing of its board against the panel's catalogue, and on a canvas.
- [`test_board_fix`](test/host/test_board_fix.c): A board with soldered pins: the rbmod carrier (`shared/outputs/` `out_board_rbmod.c`, `board_fix.c`) and the IOmcu image a panel offers it (`shared/fwupdate` `fw_coproc_image()`).
- [`test_board_fix_rsn`](test/host/test_board_fix_rsn.c): The servo node, board 3 (`shared/outputs/out_board_rsn.c`, `rsn_pins.h`, `board_fix.c`): its entry, its catalogue and its roles.
- [`test_board_fix_rsn9`](test/host/test_board_fix_rsn9.c): The servo node(9x) carrier, board 4 (`shared/outputs/out_board_rsn9.c`, `rsn9_pins.h`, `board_fix.c`): its entry, its catalogue, its roles, and the arithmetic the IOmcu image runs on its pins.
- [`test_boot_diag`](test/host/test_boot_diag.c): The console's boot line: the boot ROM's boot type, the partition booted, the diagnostic source and the diagnostic word, from the boot word 0xttppbbdd and `boot_info_t`.boot_diagnostic.
- [`test_busfault_reconnect`](test/host/test_busfault_reconnect.c): The bus-fault screen once the link answers again: RECONNECT after `BUSFAULT_BACK_MS` of answers, withdrawn by a drop, its hold and its hint, the counters that move, and a bench left as it was.
- [`test_busfault_screen`](test/host/test_busfault_screen.c): The bus-fault screen: the acknowledgement gesture, and the one latch the application reads.
- [`test_can_selftest`](test/host/test_can_selftest.c): The CAN (Controller Area Network) echo self-test, run against a simulated bus that can lose, delay, corrupt and reorder.
- [`test_can_timing`](test/host/test_can_timing.c): CAN (Controller Area Network) bit timing for the two controllers on the link: the MCP2515-compatible XL2515 on the IOmcu and the ESP32-P4's TWAI (Two-Wire Automotive Interface) controller on the panel, clocked from its 40MHz crystal.
- [`test_can_txq`](test/host/test_can_txq.c): The CAN transmit queue (`can_txq.h`) on a modelled MCP2515: three transmit buffers with TXREQ and TXP, sent as the datasheet orders them (the requested buffer of the highest TXP first, and of equal TXP the highest buffer number first), one frame per wire step.
- [`test_can_watch`](test/host/test_can_watch.c): The restart of the IOmcu's CAN controller (`can_watch.h`) on a modelled MCP2515: CANSTAT, CNF1 to CNF3 and the rules the datasheet gives them.
- [`test_card_tree`](test/host/test_card_tree.c): Making a folder of the card one level at a time, `card_make_dirs()`, over a card held in memory: every level made in order, a level that is there already, a file holding a level's name, a card that takes no folder, and the paths of the bench's folders.
- [`test_carrier_rev`](test/host/test_carrier_rev.c): The rbmod carrier's version on the panel: the BOARD page's exchange (`board_rev_link.h`), the kept port numbers (`ui_board_rev_step()`) and the choice V1 | V2 on LAYOUT (`carrier_rev.h`).
- [`test_carrier_rev_pins`](test/host/test_carrier_rev_pins.c): The rbmod carrier's version on the IOmcu's pins: `iomcu_board.c`, the PROG page (`shared/outputs/prog_port.c`) and the output layer (`outputs_hw.c`, `out_render.c`) as the firmware builds them, over pin drivers that keep every pin's pulses apart.
- [`test_chip_gate`](test/host/test_chip_gate.c): The servo node's chip check (`shared/outputs/chip_gate.c`) and the writes a chip before the RP2350 A4 stepping refuses (`shared/link/link_gate.c`, `link_dev_refuse_drive()`).
- [`test_cmd_judge`](test/host/test_cmd_judge.c): Whether a screen's command that switches an output on or drives it is still valid when the control task takes it (`shared/safety/cmd_judge.c`).
- [`test_cmd_queue`](test/host/test_cmd_queue.c): The offer of a screen's command to the control task's queue (`shared/safety/cmd_queue.c`).
- [`test_cmd_say`](test/host/test_cmd_say.c): The band's words for an ON or an ARM the control task did not take: every cause that has no other alert names itself and the way out, an error's alert is never replaced, and what is no ARM says nothing.
- [`test_console_tunnel`](test/host/test_console_tunnel.c): The bench console over the link: the IOmcu's page and console, the panel's relay, and between them both ends of the link over a bus that can drop frames.
- [`test_coproc_update_screen`](test/host/test_coproc_update_screen.c): The IOmcu update's screen and its driver: the progress, which takes no touch and carries no band, inside its canvas at every step and count; the version comparison behind the word "older"; the START UPDATES' hold hands over and the way back to UPDATES; and the offer as the driver serves it: screens the panel forces over UPDATES and STOP decline nothing, the next link-up offers again, a decline counts for the offer UPDATES showed only, and the band line names what the opening waits for and stays silent while an update run waits to open UPDATES itself.
- [`test_copy_pick`](test/host/test_copy_pick.c): The channel list of a COPY S.BUS pin (`copy_pick.c`) on its own, without a screen: where it stands, when it closes, what a press on a row does and does not, the guard after it closes and the rows it draws.
- [`test_crsf`](test/host/test_crsf.c): CRSF, fed the byte streams a receiver and a noisy line produce.
- [`test_cst816`](test/host/test_cst816.c): The CST816 touch decoder (`shared/touch/cst816.c`), the controller of the Guition JC3636K518C and the Waveshare ESP32-S3-Touch-LCD-1.85.
- [`test_cu_carrier`](test/host/test_cu_carrier.c): The generic IOmcu image on the rbmod carrier (`fw_carrier.h`) and the offer of the carrier's image on SETUP > UPDATES (`coproc_update_screen.h`).
- [`test_devimg`](test/host/test_devimg.c): The device images the panel fetches when an update asks for one (`shared/devupd/devimg.c`): the release's file names and the card's paths, each image's slot as the size limit at one byte under, at and over it, every check an image passes before a sender gets it (the SHA-256 of SHA256SUMS, the application checks, a node role sent to the other node, another version), where each hold takes its image from (GitHub, the card after a failed download, GitHub again after a failed card read, the card without a home network, memory once it arrived), the failure codes, and the update owed to the hold: started once its gate opens, kept while the radio goes off up to `DEVIMG_OWED_MS` and not a millisecond more, across the 32-bit millisecond wrap, and dropped for any other gate.
- [`test_devimg_board`](test/host/test_devimg_board.c): The display node's image beside the C6 power node's (`shared/devupd/` `devimg.c`): the release asset rcbench-node-display-<version>.bin and its card path, the longest name at its bound, the image the power node's row picks for the board its INFO names (C6-Zero, ES3C28P, none yet, a board no image is for), the image the kind a node's CONFIG names picks over its row (a C6 node in the other image's role; 0 from a node built before keeps the row's), the last check before sending (the board takes the image, the C6-Zero both C6 images, the head names its chip and kind: a C6 image for the display node, a display image for the C6 node, a Dial or balance image for either, an image number or board out of range), the checks a downloaded display image passes (chip, role, version: older and newer refused as for the C6 node's), the signature path of its card file, a release whose SHA256SUMS has no line for the file, and every asset name of a release at the widest version inside SHA256SUMS' bound; the 1.85's and the 1.69's kinds picking their own images over either node row, the discontinued C6-1.47 without one, and the roles each node image runs by board and kind (NODE ROLE's list), held to the node's own table (`firmware/node/main/common/node_roles.c`).
- [`test_devupd`](test/host/test_devupd.c): The device update's engine (`devupd_t`) against a simulated device, the device side of `protocols/bleota` over a modelled flash: a whole image in order, a lossless link with 0ms, 20ms and 40ms of latency sent once with no rewind, a lost chunk, a lost last chunk found by POLL, a credit stall ended after three polls, each refusal code, a link lost during the install left unknown and settled by the device's version, the start's gate, a wrong SHA-256, no confirmation, a disconnect mid-transfer and a retry from the first byte, the link and answer timeouts, a failed control write, the chunk size at each MTU, `devupd_busy()` over every phase (the bench refuses ARM while it holds) and UPDATES' row; a device that answers without moving on, ended at 30s of no progress and not at 29.9s; an abort in every phase, which waits through the install from END on; and the settle of an unknown install tied to its own device, reported before a second device's start.
- [`test_devupd_client`](test/host/test_devupd_client.c): The panel's client of a device update (`devupd_client_t`) over a scripted host stack with the device side of `protocols/bleota` behind it: the connect to the bound address, the discovery that finds CTRL as STREAM and CMD and DATA's handle, the subscribe and the MTU, BEGIN through the machine's command write, the chunks to DATA, the install, and the machine switched off at the end; a device without DATA never starts the transfer; an owner out of range is refused.
- [`test_dial_batt`](test/host/test_dial_batt.c): The Dial's battery (`shared/dial/dial_batt.c`): the share the faces draw, and the Guition JC3636K518C's supply reading with its USB detection, LOW and EMPTY.
- [`test_dial_bind`](test/host/test_dial_bind.c): SETUP > WIRELESS > DIAL from the glass to the link: SCAN FOR DIAL and BOUND DIAL tapped through the setlist's touch path, SEARCH's found list and its bind question (`wl_search.h`), the pane's queue, the panel's frame and `blec` glue (a model of `panel_dial.c`'s order), the controller (`dial_ctl.h`) and the hub (`bleuart_hub.h`) against scripted peers (`ble_sim.h`): the Dial, and an IMU and a power node that are bound and never answer.
- [`test_dial_bond`](test/host/test_dial_bond.c): The Dial's bound panel from the store (`firmware/dial/main/dial_bond.c`).
- [`test_dial_button`](test/host/test_dial_button.c): The Dial's screen button (`shared/dial/dial_button.c`): PRESS and HOLD for the panel, the switch-off's warning at 5,000ms and its choice OFF `/` KEEP ON, and the forget at 10,000ms.
- [`test_dial_ctl`](test/host/test_dial_ctl.c): The panel's M5Stack Dial controller (`dial_ctl.h`) against the scripted host stack and Dial of `dial_rig.h`.
- [`test_dial_face`](test/host/test_dial_face.c): The M5Stack Dial's faces (`shared/dial`): which face a model shows, what each reading says and in which colour, where its ring ends, and that a draw of only what changed leaves the canvas as a full draw would.
- [`test_dial_fit`](test/host/test_dial_fit.c): Every string of the Dial's faces fits where it is drawn (`shared/dial`): its ink inside radius 100 of the round display, a reading's inside its cell, no two strings on each other, in English and in German, for the fixed models and for models at the ends of every field.
- [`test_dial_idle`](test/host/test_dial_idle.c): The switch-off of a Dial without a panel (`shared/dial/dial_idle.c`), stepped every 50ms as the face task does, its clock near the wrap.
- [`test_dial_motor`](test/host/test_dial_motor.c): The M5Stack Dial on MOTOR & ESC: its turn, its PRESS and its HOLD from the Dial's EVENTs (`dial_rig.h`) through the controller (`dial_ctl.h`) and the frame's paths (`dial_panel.h`) into the bench screen.
- [`test_dial_nav`](test/host/test_dial_nav.c): The M5Stack Dial navigates the panel (`ui_focus.h`): the focus moves and wraps, a SELECT opens what a tap opens, SET keeps and cancels, nothing shows while the Dial is off, nothing moves while ARMED, and the ring costs no repaint.
- [`test_dial_nav_hold`](test/host/test_dial_nav_hold.c): The M5Stack Dial on OUTPUTS' board view (`ui_focus.h`): the focus walks the list's face, CLEAR ALL and the pins, a SELECT opens and picks in the protocol list, and a SELECT on CLEAR ALL, a 2s hold, completes nothing however long the bench runs after it.
- [`test_dial_runs`](test/host/test_dial_runs.c): Random runs of a Dial at a panel: the input task's code (`dial_touch.c`, `dial_button.c`, `dk518_input.c`) every 5ms, a radio that pauses and refuses packets, a glass whose reads fail, and a panel that changes its screen and arms. The seed is fixed.
- [`test_dial_servo`](test/host/test_dial_servo.c): The M5Stack Dial on SERVO LIVE: its turn, its PRESS and its HOLD from the Dial's EVENTs (`dial_rig.h`) through the controller (`dial_ctl.h`) and the frame's paths (`dial_panel.h`) into the bench screen.
- [`test_dial_status`](test/host/test_dial_status.c): The Dial's STATUS value between its two tasks (`firmware/dial/main/dial_status.c`), on the critical section of `nc_stub/`.
- [`test_dial_stream`](test/host/test_dial_stream.c): The panel's stream to the M5Stack Dial (`dial_stream.h`).
- [`test_dial_touch`](test/host/test_dial_touch.c): What a Dial does at the touch-down (`shared/dial/dial_touch.c`), with the M5Stack Dial's button (`dial_button.c`) and the JC3636K518C's glass (`dk518_input.c`) in front of it, stepped every 5ms as the input task does.
- [`test_dialknob`](test/host/test_dialknob.c): The Dial's packet codec (`protocols/dialknob`).
- [`test_dialknob_face`](test/host/test_dialknob_face.c): The Dial's model of its face (`protocols/dialknob`, `dk_face_t`).
- [`test_dialknob_golden`](test/host/test_dialknob_golden.c): The Dial's wire bytes, frozen (`protocols/dialknob`).
- [`test_dialknob_track`](test/host/test_dialknob_track.c): The panel's side of the Dial's link (`protocols/dialknob`): the turn tracker and the link's state.
- [`test_dk518_boot`](test/host/test_dk518_boot.c): The Guition JC3636K518C's boot face (`shared/dial/dk518_boot.c`), drawn at 360 x 360.
- [`test_dk518_enc`](test/host/test_dk518_enc.c): The Guition JC3636K518C's encoder decode (`dk518_enc.h`) over edges in the text the console's `enc` prints.
- [`test_dk518_face`](test/host/test_dk518_face.c): The Guition JC3636K518C's faces (`shared/dial/dk518_draw.c`), drawn natively at 360 x 360 from the scene the M5Stack Dial's faces use.
- [`test_dk518_input`](test/host/test_dk518_input.c): The Guition JC3636K518C's input (`shared/dial/dk518_input.c`): the still touch that is its screen button.
- [`test_dk518_ring`](test/host/test_dk518_ring.c): The Guition JC3636K518C's encoder edges from the interrupt to the decode (`dk518_ring.h`), with a ring that overflows while the task takes.
- [`test_dk518_scene`](test/host/test_dk518_scene.c): The round GUI for nodes (`shared/dial`): `dk518_render_scene()` draws a scene the caller built, the scene-only builders give the knob's faces from plain values, and a signed ring runs anticlockwise for a negative share.
- [`test_dk518_watch`](test/host/test_dk518_watch.c): The watch over the Guition JC3636K518C's touch controller (`dk518_watch_step()` in `dk518_input.h`), alone and with the still touch behind it.
- [`test_dshot_cadence`](test/host/test_dshot_cadence.c): The DShot frame schedule of `shared/outputs/out_render.c`, over a fake of the `out_render_hw_*()` calls that stamps every frame with the clock.
- [`test_dshot_edt`](test/host/test_dshot_edt.c): When the bench asks an ESC (electronic speed controller) for extended telemetry, held against a model of the ESC that has to accept it.
- [`test_dshot_frame`](test/host/test_dshot_frame.c): The outbound DShot frame, and the map from travel onto it.
- [`test_dshot_telem`](test/host/test_dshot_telem.c): The bidirectional DShot burst: the line code, the group code, the checksum and the sampler that turns a capture into bits.
- [`test_edge_ring`](test/host/test_edge_ring.c): The words the phase tap's PIO program pushes and the ring a DMA channel collects them in (`protocols/phase_tap/edge_ring.c`).
- [`test_endpoints_link`](test/host/test_endpoints_link.c): The throttle's pulse endpoints on their way to the IOmcu, and the switch to ARMED that waits for them.
- [`test_error_remote`](test/host/test_error_remote.c): An error of an output the panel does not drive itself, the servo node's (`shared/safety/error_sites.c`, `error_sites_remote()`).
- [`test_error_sites`](test/host/test_error_sites.c): Where the panel's control task finds an error, and what it does there (`shared/safety/error_sites.c`), with the steps the control task takes for each act as `error_act_steps()` lists them and `firmware/panel/main/panel_supply.c`'s `error_act()` takes them.
- [`test_error_steps`](test/host/test_error_steps.c): An error's act as the steps the panel's control task takes, in order (`error_act_steps()`, `shared/safety/error_sites.c`): the STOP latch first, then one step per field of `error_act_t` in the order of the fields, for each of the 32 acts; none for an act that asks nothing.
- [`test_error_stop`](test/host/test_error_stop.c): The panel's rule for an error: every output off and the bench SAFE.
- [`test_esc_card`](test/host/test_esc_card.c): The card's side of the ESC programmer's files (`esc_card.c`): a save under the proposed name, a list in pages, a load, and what each says of a card that is not there or takes nothing.
- [`test_esc_console`](test/host/test_esc_console.c): The bench console's `esc` command, `shared/outputs/esc_console.c`, on the `ESC_WIRE` page: each operation reaches the page in the frame a panel sends, its limits hold, and no command of it writes to an ESC.
- [`test_esc_det`](test/host/test_esc_det.c): Stick programming: the beep detector on its own (`esc_det.c`), fed supply readings at a chosen rate, and the phase tap's measured beeps.
- [`test_esc_link`](test/host/test_esc_link.c): The panel's half of the `ESC_WIRE` pages: what it sends to whom, and when.
- [`test_esc_link_run`](test/host/test_esc_link_run.c): A session through the panel's half of the `ESC_WIRE` pages: entry, the read copy as it arrives and is checked, a write of a draft with its blocks, its stale case, RESTORE with the backup's identity, BY HAND.
- [`test_esc_port`](test/host/test_esc_port.c): The `ESC_WIRE` page, `shared/outputs/esc_port.c`: the way in and out of a slot and a port, every refusal of OPEN and ENTER at its limit (the board's supply ceiling at 8400mV and 8410mV among them), the supply's order, BY HAND, what the bank's masks say in each state.
- [`test_esc_port_data`](test/host/test_esc_port_data.c): The `ESC_WIRE` page's reads and writes of an ESC, `shared/outputs/esc_port.c`: the blocks of `ESC_DATA`, the read copy's name on a write, the key, the draft's CRC, what a session refuses, the write hold on the supply, a restore, the text line.
- [`test_esc_port_gate`](test/host/test_esc_port_gate.c): The `ESC_WIRE` page with the safety gate and `PROG_SUPPLY` beside it: an ARM asked during the hold is refused and none arms the bank at the CLOSE, a new ARM after it works, and an error switches `PROG_SUPPLY` off, whose ON the hold refuses.
- [`test_esc_port_stop`](test/host/test_esc_port_stop.c): The `ESC_WIRE` page when something ends a session, `shared/outputs/esc_port.c`: a stop, an abort and a lost link in each state, a stop in a write, every session error going to all outputs off (TORN and LOST included, which the session itself leaves in its mode), a supply gone under the session, a restart.
- [`test_esc_profile_family`](test/host/test_esc_profile_family.c): The German family beside an ESC profile's family: the card reader takes `family_de` as the generator does (absent or null: none; 1 to 120 bytes; escapes read), and refuses an empty or mistyped one.
- [`test_esc_profiles`](test/host/test_esc_profiles.c): ESC (electronic speed controller) programming profiles: the generated table, the parser for the card, and the registry that merges the two.
- [`test_esc_prog`](test/host/test_esc_prog.c): The ESC programmer's model on the panel's half of the pages: the flows, the gates, the messages, the session's backup, a load and a restore; and the word ARM and the runs read (`esc_wire_panel.c`).
- [`test_esc_stick`](test/host/test_esc_stick.c): Stick programming against the simulated ESC (electronic speed controller): whole runs through the modelled bench of `esc_stick_rig.h` (an arm that follows the ARM the engine asks for, a supply that switches when asked and is read at a chosen rate, and the simulation drawing the current) and the limits to the readings a run takes.
- [`test_esc_stick_entry`](test/host/test_esc_stick_entry.c): Stick programming: the power-up.
- [`test_esc_stick_hand`](test/host/test_esc_stick_hand.c): Stick programming: the steps a person does at the ESC (electronic speed controller) (a jumper, a button) asked for with a prompt and DONE, and the supply held or kept off around them.
- [`test_esc_stick_layout`](test/host/test_esc_stick_layout.c): ESC STICK's layout on the 1024 x 540px body: tap targets, the alert band, the fullest pages and the longest labels, through the session's private seam (`esc_stick_panel_int.h`).
- [`test_esc_stick_marker`](test/host/test_esc_stick_marker.c): Stick programming: the item loop's marker (scheme.announce.loop_marker).
- [`test_esc_stick_panel`](test/host/test_esc_stick_panel.c): ESC STICK, the session MOTOR & ESC > PROGRAM opens: that a run starts only from the warning held for its two seconds, that it is refused rather than adjusted when the supply cannot give what it needs, and that leaving, ABORT and STOP each end it with the bench let go. The other cases of the session are in `test_esc_stick_panel_*.c`.
- [`test_esc_stick_panel_hold`](test/host/test_esc_stick_panel_hold.c): ESC STICK's pre-power steps and the run page: the hold that needs every step read, the steps after programming and the phase tap.
- [`test_esc_stick_panel_home`](test/host/test_esc_stick_panel_home.c): ESC STICK's two-line strings and the home tag: it climbs a page at a time, leaves the stick class one level at a time and ends a run.
- [`test_esc_stick_panel_keypad`](test/host/test_esc_stick_panel_keypad.c): ESC STICK's SETTINGS list and its keypad: the footer's SETTINGS opens the list on a SAFE bench; a tap on a row's value opens the keypad; OK sets the value through `settings_set()`, the call a "-" or "+" step ends in; a value outside the range is refused with the keypad open; CANCEL and the home tag change nothing; the list closes when the bench arms under it.
- [`test_esc_stick_panel_list`](test/host/test_esc_stick_panel_list.c): ESC STICK's profile list: what it offers for a voltage and a cap, the search and its keys, and the header at the registry's most.
- [`test_esc_stick_panel_makers`](test/host/test_esc_stick_panel_makers.c): ESC STICK's maker and model lists: their order, the family a model opens, the search on both levels and the entry a run waits for.
- [`test_esc_stick_panel_phases`](test/host/test_esc_stick_panel_phases.c): ESC STICK's SETTINGS list and the drawing of a run: every phase, every end and every refusal, and what a stop or a lost touch takes away.
- [`test_esc_stick_panel_source`](test/host/test_esc_stick_panel_source.c): ESC STICK's beep source: the phase tap while its capture runs, the INA3221 channel in the ESC's supply line otherwise, RUN refused with neither; the tap's beeps handed to the run from the readout, and the ends a beep missing or a capture stopping give; the warning and the run's card naming the source; the side column stating a profile's beep lengths.
- [`test_esc_stick_panel_steps`](test/host/test_esc_stick_panel_steps.c): ESC STICK's stack light and manual steps: the green light, the prompt for a manual step, DONE, and what the supply does until it.
- [`test_esc_stick_panel_touch`](test/host/test_esc_stick_panel_touch.c): ESC STICK's touch rules: a control acts on a tap and on nothing less, ABORT acts on the press, and a second finger presses nothing.
- [`test_esc_stick_profile_timing`](test/host/test_esc_stick_profile_timing.c): Stick programming: the timing a profile's stated lengths give a run (`esc_stick_profile_timing()`).
- [`test_esc_stick_rules`](test/host/test_esc_stick_rules.c): Stick programming: what can run (`esc_stick_rules.c`).
- [`test_esc_stick_tap`](test/host/test_esc_stick_tap.c): Stick programming: where the beeps are counted from.
- [`test_esc_wire_node`](test/host/test_esc_wire_node.c): MOTOR & ESC > PROGRAM's ESC wire page on a servo node port (`shared/ui/prog_esc/esc_wire_node.c` and its hooks in `esc_wire_panel.c` and `esc_wire_edit.c`): the node port's name in English and German, every reason CONNECT is refused, the refusal of a SWITCHED supply that would switch the node's other ports off, the PORT row's node entries after the local targets, and a CONNECT that sends nothing while a reason holds and an OPEN of the node port when none does.
- [`test_esc_wire_panel`](test/host/test_esc_wire_panel.c): The ESC signal-wire session on the whole bench of `esc_wire_rig.h`: the connect page with SUPPLY's values and the output it names, the 2s holds, the keypad on a number and the list on a choice, a draft and its count, the warning that names each second-look field, the backup before the first write and the question without a card, the record, a file loaded, RESTORE on an erased AM32, read-only pages, LEAVE, ABORT on the press, and how ESCape32's leave is said.
- [`test_esc_wire_press`](test/host/test_esc_wire_press.c): The ESC signal-wire session's presses: every button shows the pressed colour from press to release and only its own pixels change, every hold fills and only its own pixels change, and a move redraws nothing.
- [`test_esc_wire_rows`](test/host/test_esc_wire_rows.c): The ESC signal-wire session's rows against the maps: every field of every layout that is written in one tab and only one, every tab within its 12 rows, a help line for every row in both languages, and the fit of the controls above the alert band.
- [`test_esc_wire_screens`](test/host/test_esc_wire_screens.c): The ESC signal-wire session as drawn and as said, in both languages: every stage's page on a canvas with the colour that carries its meaning, every message, refusal and session result in words, the connect page's editors, ESCape32's editors, the card's answers in words and the file list's pages.
- [`test_esc_wire_stages`](test/host/test_esc_wire_stages.c): The ESC signal-wire session's stages on the bench of `esc_wire_rig.h`: OPEN with nothing going on is a page of its own with a way out, BACK names a button that acts, a change of stage closes what was open and the screen says the link's state, a leave on an erased AM32, what a press cut by the band does, and the identity tab.
- [`test_esc_wire_walk`](test/host/test_esc_wire_walk.c): The ESC signal-wire session on what the operator meets at the bench: what a stop leaves on offer, the keypads against SUPPLY's limits, a link that falls with no change of stage, how long a word stands, each hold's own hint, a page at rest that moves no revision, a button or a row that goes while a finger is on it, presses beside what is offered, and what ends or does not end a hold.
- [`test_esc_wire_write`](test/host/test_esc_wire_write.c): The ESC signal-wire session's WRITE on the bench of `esc_wire_rig.h`: the hold writes what the page lists and nothing else, from the hold to the write's outcome the session takes ABORT and STOP only, a card answer finds nothing to act on once the session moved on, the list's pages, and what a backup is taken from.
- [`test_ew_a`](test/host/test_ew_a.c): The wire transaction and protocol A's frames (`protocols/escwire/ew_wire.c`, `ew_a.c`).
- [`test_ew_file`](test/host/test_ew_file.c): The settings file (`protocols/escwire/ew_file.c`) and its name on the card.
- [`test_ew_file_e32`](test/host/test_ew_file_e32.c): ESCape32's settings file (`protocols/escwire/ew_file*.c`) against the simulated ESC of `ew_sim_text.h`.
- [`test_ew_file_load`](test/host/test_ew_file_load.c): A settings file against an ESC (`protocols/escwire/ew_file.c`): a load, each refusal, and every byte but the editable ones staying the ESC's; a restore, each refusal, and the whole way from file to page against the simulated ESC; the names a file gets from the store.
- [`test_ew_guard`](test/host/test_ew_guard.c): The guard (`protocols/escwire/ew_guard.c`): the specification's section 9, one case per refusal, each at and one past its limit.
- [`test_ew_id`](test/host/test_ew_id.c): The identification of an ESC from its contact bytes (`protocols/escwire/ew_id.c`).
- [`test_ew_line`](test/host/test_ew_line.c): The signal wire's RP2350 driver (`protocols/escwire/rp2350/ew_line.c`) against a fake of the pico-sdk calls it makes (`fake_pico/`): what it leaves on the pad and at which moment, what it claims and gives back.
- [`test_ew_map`](test/host/test_ew_map.c): The field maps (`protocols/escwire/ew_map*.c`).
- [`test_ew_pio`](test/host/test_ew_pio.c): The signal wire's PIO (programmable `input/output`) program, run on the host (`protocols/escwire/rp2350/ew_line.pio`), with the arithmetic that feeds it and reads it (`protocols/escwire/ew_pio.c`).
- [`test_ew_session`](test/host/test_ew_session.c): The session's entry, reads, leave and refusals (`protocols/escwire/ew_session.c`), against the simulated ESC of `ew_sim.h`.
- [`test_ew_session_text`](test/host/test_ew_session_text.c): The session's branch for the text interface (`protocols/escwire/ew_session_text.c`), against the simulated ESC of `ew_sim_text.h`.
- [`test_ew_session_write`](test/host/test_ew_session_write.c): The session's writes (`protocols/escwire/ew_session.c`) against the simulated ESC of `ew_sim.h`.
- [`test_ew_text`](test/host/test_ew_text.c): The text interface's lines and replies (`protocols/escwire/ew_text.c`), and ESCape32's keys (`ew_map_e32.c`).
- [`test_exbus`](test/host/test_exbus.c): JETI EX Bus, fed the byte streams a receiver and a noisy line produce.
- [`test_far_stop`](test/host/test_far_stop.c): A stop the IOmcu made (`far_stop.h`): a pressed hardware stop button ends the run with `STOP`, a lost heartbeat with `ERROR LINK`, and both take the same outputs-off steps in the same order.
- [`test_fault_log`](test/host/test_fault_log.c): The fault log under its 1MiB cap, `fault_log_note()`, over a card held in memory: a line that ends the file at the cap exactly, one that would pass it, RCBENCH.OLD replaced, the folder made, and every failure that writes nothing past the cap.
- [`test_files_changed`](test/host/test_files_changed.c): The editor's SAVE against a file changed on the card since it was read: the CRC-32 (cyclic redundancy check) the LOAD and each SAVE take, the compare before a byte is written, the question CANCEL, READ AGAIN or OVERWRITE behind its 2s hold, and the sum the Wi-Fi page's ETag shares.
- [`test_files_edit`](test/host/test_files_edit.c): The text editor on FILES' viewer: EDIT, the keys into the text, the cursor, the limits of the text, and the question over unsaved changes on every way out: the home tag, LOGS' opener, another open, STOP and a route of the application.
- [`test_files_layout`](test/host/test_files_layout.c): FILES' layout and its edges: nothing that acts under the alert band in any view, every label in its button in both languages, the sizes and times as the rows and INFO write them, the name keyboard's file-name rules, and the way in from LOGS and from SETUP with the home tag back to each.
- [`test_files_open`](test/host/test_files_open.c): OPEN on FILES' reports: every file the list labels a report, and every other text file, opens in the text viewer; a CSV file of LOGS' folders opens in LOGS on its folder's tab; LOGS' own list holds the same reports and opens them in the same viewer; a file OPEN refuses says why, truly.
- [`test_files_ops`](test/host/test_files_ops.c): FILES' operations over a card in memory: COPY and MOVE to the other pane, RENAME and NEW through the name keyboard, DELETE behind its question, INFO, OPEN into LOGS, the write gate while ARMED and while a run is logged, a copy's box with CANCEL and an ARM part way, the places the bench keeps, and the home tag over every box.
- [`test_files_rescan`](test/host/test_files_rescan.c): RESCAN and the way back into FILES list every entry the card holds at the rescan: a log the logger writes while FILES shows its folder, a file a Wi-Fi upload writes, a folder made beside the panes, each in either pane and in a folder of more than one page. RESCAN selects each pane's newest file by run number, on the page on show or on the page that holds it, scrolled on screen.
- [`test_files_save`](test/host/test_files_save.c): The editor's SAVE on FILES' card task: the text through "<name>.NEW", the write gate before and during the save, a card pulled part way, a KST file the servo programmer then reads as EDITED, and an ESC profile's note.
- [`test_files_screen`](test/host/test_files_screen.c): FILES' panes over a card in memory: where they start, their order and counts, the taps that select, switch and open, UP, PREV and NEXT, the scroll by drag and by the bar, the card gone, swapped or never there, a task that does not start, a listing under way, and RESCAN, which keeps each pane's page and top row, and the selection in a folder whose files carry no run number.
- [`test_files_view`](test/host/test_files_view.c): The text viewer FILES hosts: a file read through the card task into the viewer, shown from its first row; its bench words in their classes in English and German; the faces, the page keys, the drag and the scroll bar at their ends; a line wrapped with its mark; and every file the viewer refuses at its limit and one past it.
- [`test_flash_gate`](test/host/test_flash_gate.c): When the panel may write its own flash, the board drawing's keep under that rule, and when the IOmcu may not write its own.
- [`test_fm_logname`](test/host/test_fm_logname.c): RENAME LOG's rename of the MOTOR log closed last (`fm_logname.h`) over a card in memory (`fm_fake.h`): the label written and taken off again; a taken name; a log renamed elsewhere; the card pulled or swapped since the run; ARMED and a log open; a full and a write-protected card; and the refusals before the card, an empty record, a label too long or with a mark FAT refuses. Every refusal leaves both names as they were.
- [`test_fm_match`](test/host/test_fm_match.c): A save that checks what it replaces (`fm_job_match()`, `fm_ops.h`), over a card in memory (`fm_fake.h`): the sum equal replaces the file, the sum different or the file gone fails CHANGED with nothing written; a taken name fails ABSENT; ARMED, CANCEL and a card pulled while the old file is read stop the save with no ".NEW"; a ".NEW" already there is kept; and the check is refused for any job but a SAVE that has not run. A LOAD and a SAVE sum the bytes they read or write (`fm_job_sum()`): the sum the next SAVE of the file compares with.
- [`test_fm_name`](test/host/test_fm_name.c): The file manager's names and paths: every rule of a name a person gives, with its reason, at the length limits; the ".NEW" name a save writes; folder paths, joining, going up and the last name.
- [`test_fm_ops`](test/host/test_fm_ops.c): The file manager's jobs over a card in memory (`fm_fake.h`), and the rules they ask first (`fm_rules.h`): copies of 0B, 1B, 16,383B, 16,384B, 16,385B and 1MiB; a copy stopped after each chunk, by CANCEL, by a full card, by a card pulled and by the gate; every overwrite refused; move, rename, delete and NEW at their refusals; the save sequence cut after the write, after the delete and after the rename; the load at its limit; the gate as a pure function.
- [`test_fm_recheck`](test/host/test_fm_recheck.c): What the file manager's jobs ask again once they run (`fm_ops.h`), over a card in memory (`fm_fake.h`): the fault log's copy when the IOmcu link drops before the open and between two chunks; a rename or a move of a name that changed its kind since it was listed; a run's report that cannot be deleted with its log; each single-call job queued while SAFE and run ARMED, with a log open, and SAFE; a save whose absent target another writer made between two chunks; a report whose stat fails after its run went; a card swapped during a pane's fallback walk; a folder holding only a hidden file; a copy or a save whose ".NEW" is the programmer's journal; names whose case differs in an umlaut. And `fm_name.h` with the core's headers in one unit.
- [`test_fm_req`](test/host/test_fm_req.c): The runner of the FILES screen's requests (`fm_req.h`) over a card in memory (`fm_fake.h`): a page, a folder entered and left, INFO of a file and of a folder, a job to its end with the bench and CANCEL asked before each step, a look at the slot first, and the refusals of a request with nothing to run on.
- [`test_fm_servo`](test/host/test_fm_servo.c): FILES' rules for the labelled servos' folders (`fm_rules.h`): `Servos` and every id folder in it SERVO, with no RENAME, MOVE or DELETE; a folder that is no id, and every file inside, FREE; the run names of a servo folder labelled as runs and reports at 000 and 999; the analyzer's files and anything else labelled by their extension; a file the logger has open INFO only; a COPY of a servo file into `USER/LOGS`; lower case as upper; a run's DELETE with its report, a report without its CSV kept.
- [`test_fm_tree`](test/host/test_fm_tree.c): A pane of the file manager over a card in memory (`fm_fake.h`): folders of 0, 1, 47, 48, 49 and 999 entries, paging by key to every edge and back, a pane started at a key it does not hold, the pane's order, names of 63 and 64 characters, the places and kinds of every path `card_tree.h` names and of the two log folders, a busy name, entering and leaving at the root, and a card gone part way through a walk. And the page keeping under it (`fm_select.h`) at its NULL and empty edges.
- [`test_footer`](test/host/test_footer.c): The common footer (`ui_footer.h`): its three slots of 328 x 48px at x 10, 348 and 686, body y 444 to 492, 4px above the alert band; the hit test with its 10px gaps; the name and its line, the line in the warning colour when the screen drives nothing; SETTINGS' neutral fill; the ground cleared under the slots only.
- [`test_frame_watch`](test/host/test_frame_watch.c): The render loop's watchdog (`frame_watch.h`): a counter the render loop moves once a pass, read by the control task, which stops an ARMED bench or a live supply output when the counter has stood still for `FRAME_WATCH_MS`.
- [`test_frame_work`](test/host/test_frame_work.c): What a frame costs to draw, ARMED against SAFE.
- [`test_ft5x06`](test/host/test_ft5x06.c): The FT5x06 touch decoder (`shared/touch/ft5x06.c`), the map of the ES3C28P's FT6336G and the M5Stack Dial's FT3267.
- [`test_fuzz_engines`](test/host/test_fuzz_engines.c): Random runs of the automatic servo test and of the stick programming engine, with what a caller relies on checked at every step.
- [`test_fw_c6`](test/host/test_fw_c6.c): The C6 radio's update (`fw_c6.c`): the carried image's check, the C6 RADIO row's state and the order of its reasons, the reinstall offered to a C6 that runs the carried version and sent in full, and the update's steps: every answer of every step, a late answer and another update's answer ignored, each step's limit at one millisecond under it and at it, the same across the 32-bit millisecond wrap, the activate call only from 2.6.0 on, a failed write closed without an activate, and the write lengths at one byte under and over a run.
- [`test_fw_cu`](test/host/test_fw_cu.c): The panel's update of its IOmcu as a sequence (`shared/fwupdate/fw_cu.c`).
- [`test_fw_image`](test/host/test_fw_image.c): The checks a panel image passes before the first erase.
- [`test_fw_install`](test/host/test_fw_install.c): Writing a panel image into the slot that is not running.
- [`test_fw_release`](test/host/test_fw_release.c): What GitHub says about the panel's releases, read strictly.
- [`test_fw_release_scan`](test/host/test_fw_release_scan.c): The highest release's tag out of GitHub's API answer of up to 5 releases, and which release a panel is offered.
- [`test_fw_run`](test/host/test_fw_run.c): The run note: the fact that an update run goes on after a restart.
- [`test_fw_sig`](test/host/test_fw_sig.c): The release signature's policy and its hex form on the Wi-Fi page.
- [`test_fw_sign`](test/host/test_fw_sign.c): The release signature of an image, verified with Mbed TLS.
- [`test_fw_slots`](test/host/test_fw_slots.c): The IOmcu's two update slots on the RP2350 boot ROM (`shared/fwupdate/include/fw_slots.h`).
- [`test_fw_trial`](test/host/test_fw_trial.c): When a new build's first start is kept (`shared/fwupdate/include/fw_trial.h`).
- [`test_fw_upload`](test/host/test_fw_upload.c): Receiving a panel image over the Wi-Fi page into memory.
- [`test_fw_version_rc`](test/host/test_fw_version_rc.c): Release-candidate versions: MAJOR.MINOR.PATCH-rcN, N 1 to 255.
- [`test_gfx`](test/host/test_gfx.c): Host unit tests for the gfx rasteriser.
- [`test_gfx_clip`](test/host/test_gfx_clip.c): The rasteriser's shortcuts past what it does not draw.
- [`test_gfx_damage`](test/host/test_gfx_damage.c): The damage record: what the rasteriser wrote, for Screen rotation 180° to copy and nothing else (`gfx_damage.h`).
- [`test_gfx_faces`](test/host/test_gfx_faces.c): Host unit tests for the four faces of the 1024 x 600 layout.
- [`test_gfx_key`](test/host/test_gfx_key.c): `gfx_key.h`: the published values of 32-bit FNV-1a, each step's order, a text without its NUL, and no text at all.
- [`test_gfx_ring`](test/host/test_gfx_ring.c): The antialiased 1px ring from a coverage table (`shared/gfx`, `gfx_ring.h`).
- [`test_gfx_sprite`](test/host/test_gfx_sprite.c): `gfx_sprite_draw()`: each kind of run, the blend at every alpha and both extremes of the destination without a channel carrying into the next, clipping to the canvas and to a clip against an unclipped reference, the damage record and the fit check's box, the work counted, and a short, long or damaged table refused without a read past its end. Every generated cat reads to its last byte.
- [`test_gfx_subpixel`](test/host/test_gfx_subpixel.c): Host unit tests for `gfx_subpixel.h`: the disc, the capsule and the ring placed in fractions of a pixel.
- [`test_gfx_turn`](test/host/test_gfx_turn.c): Screen rotation 180° in the flush (`gfx_turn.h`), with a fake copy engine in place of the ESP32-P4's PPA (pixel-processing accelerator).
- [`test_gm861`](test/host/test_gm861.c): The GM861 command protocol and its sequencer (`gm861.h`) against a simulated module.
- [`test_graph_key`](test/host/test_graph_key.c): GRAPH on the result cards (`graph_key.h`): the key on LIMIT RUN, RUDDER AUTO, TEST, MOTOR & ESC and SUPPLY in each state (no run, the run's file open, ARMED, written, USER LOGS off, the card swapped) the tap that opens LOGS on the file in the graph, the home tag back to the card with its result still shown, two fingers, and a release the router flags `TOUCH_FLAG_NO_TAP`.
- [`test_harness`](test/host/test_harness.c): The asserts of `greatest.h`: `CHECK_FEQ` tells floats apart that differ by less than 1, `CHECK_EQ` compares integers and pointers. That `CHECK_EQ` does not compile on a floating operand is the ctest `harness_check_eq_refuses_float` (`check_eq_float.c`.in).
- [`test_hc05`](test/host/test_hc05.c): The HC-05 AT exchange state machine (`protocols/hc05/hc05.c`) against the scripted module of `test/host/hc05_sim.h`, firmware 2.0 and 3.0.
- [`test_hc05_bind`](test/host/test_hc05_bind.c): BIND and ANY of the HC-05 AT exchange state machine (`protocols/hc05/hc05.c`) against the scripted module of `test/host/hc05_sim.h`, firmware 2.0 and 3.0.
- [`test_hc05_lines`](test/host/test_hc05_lines.c): The HC-05's answer lines and addresses (`protocols/hc05/hc05_line.c`).
- [`test_heartbeat`](test/host/test_heartbeat.c): The safety line, both ends: the generator on the panel and the monitor on the IOmcu.
- [`test_help_files`](test/host/test_help_files.c): FILES' screen guide: three pages over the panes, none over a box or the text viewer; every page fits in both languages and themes, SAFE and ARMED, and the footer's eight buttons are each marked once.
- [`test_help_guides`](test/host/test_help_guides.c): SERVO's and SUPPLY's screen guide pages: what each state offers, that every page fits its dock and marks controls in the live half, in both languages and themes, SAFE and ARMED, and that no offered page's dock covers a control that stops an output.
- [`test_help_logs`](test/host/test_help_logs.c): LOGS' screen guide: two pages on the file list, two on the import view, one on the plot, none over the DELETE question; every page fits in both languages and themes, SAFE and ARMED.
- [`test_help_motor`](test/host/test_help_motor.c): MOTOR & ESC's screen guide: LIVE's and PROGRAM's page and the rail's, the OPTIONS list's two, ESC STICK's over its session, none over the signal-wire session and none off SAFE; every page fits in both languages and themes, SAFE and ARMED, and no dock covers DISARM.
- [`test_help_net`](test/host/test_help_net.c): WI-FI's and UPDATES' screen guides: the pages each state offers, that every page fits its dock and marks controls in the live half in both languages and themes, SAFE and ARMED, that the labels follow what the controls read, and that a level the guide does not explain leaves no page.
- [`test_help_outputs`](test/host/test_help_outputs.c): OUTPUTS' screen guide: the board view's two pages on a protocol and on a PROG PORT entry, the grid view's one on a board without a drawing and on the rbmod carrier, none over an open list; every page fits in both languages and themes, SAFE and ARMED.
- [`test_help_pages`](test/host/test_help_pages.c): The screen guide's pages and dock: every page of every screen fits its dock and marks controls the dock leaves in view, in both languages and themes, SAFE and ARMED; ARMED offers only the pages marked for it; the screen draws nothing under the dock.
- [`test_help_receiver`](test/host/test_help_receiver.c): RECEIVER's screen guide (`help_receiver.c`): two pages on each pane; every page fits in both languages and themes, SAFE and ARMED, on the rbmod carrier and on a board without PROG 5V; no page whose dock covers DISARM or an OFF; none over an open list.
- [`test_help_router`](test/host/test_help_router.c): The screen guide in the router: the band's "?" opens it, its buttons turn the pages, every other press closes it, and STOP, the chips, the knob and a lost touch stream act through it as they act through a chip's bubble. On the menu, the one screen with guide pages.
- [`test_help_setup`](test/host/test_help_setup.c): SETUP's screen guide: two pages on the tiles, on a list and on SENSORS, none over the keypad; every page fits in both languages and themes, SAFE and ARMED, and marks each tile once.
- [`test_help_srvn`](test/host/test_help_srvn.c): SERVO NODE's screen guide (`help_srvn.c`): two pages on each tab and on the channel view, a third on TEST after a run; every page fits in both languages and themes, SAFE and ARMED, and no dock covers a control that stops something.
- [`test_help_stick`](test/host/test_help_stick.c): ESC STICK's screen guide: two pages on the makers and on a maker's models, two on a profile, the OPTIONS list's two over it, none over the keyboard, the RUN warning, the manual steps, a run or its result; every page fits in both languages and themes, SAFE and ARMED.
- [`test_hinge`](test/host/test_hinge.c): The angle node's deflection maths (`shared/bench/hinge.c`), with its calibration (`shared/bench/acc_cal.c`) and the QMI8658's FIFO parse (`shared/sense/qmi8658.c`) in front of it.
- [`test_hitec_card`](test/host/test_hitec_card.c): The texts of the Hitec programmer's record and servo files (`shared/bench/hitec_card.c`).
- [`test_hitec_card_run`](test/host/test_hitec_card_run.c): The card's side of the Hitec programmer's servo files (`shared/bench/hitec_card_run.c`) over a folder held in memory: a save named by the card and by the operator, each refusal of the card, all 999 proposed names taken, a list of 1 page and of pages behind the first 64 files with each file's model, a load, a file larger than any servo file, a file that does not parse and one the folder does not hold; the backup line written and read, and a file without it counted a backup by its proposed name.
- [`test_hitec_connect_grey`](test/host/test_hitec_connect_grey.c): CONNECT of HITEC's session is green only where its press starts: with a reason that stands before anything is sent, a classic servo without a PD mini among them, the button is grey, the press puts the reason in the alert band, no hold begins and the port stays in PWM; the READY card's session names the pin and the supply.
- [`test_hitec_entry`](test/host/test_hitec_entry.c): The classic Hitec entry in one transaction (4.47): the decoder of both `+` (`hitec_entry_decode()`, `protocols/hitec/hitec_wire.c`) and the session's entry in one POWER (`hitec_session_enter_joint()`, `protocols/hitec/hitec_session.c`), on the rig of `hitec_session_rig.h`.
- [`test_hitec_find`](test/host/test_hitec_find.c): FIND STOP on the Hitec programmer's model (`shared/bench/hitec_move.c`): the search on each side to a block, with the end point 75 counts inside the stop taken into the draft and nothing written; the reach's edge with no block; the 40s cap, the way to the neutral included; a stop too close to the neutral; the operator's end, before and during the search; the refusals; the positions taking no edit while it runs; a bind on the way to the neutral; MOVE OFF, ABORT and STOP during the search.
- [`test_hitec_line`](test/host/test_hitec_line.c): The Hitec line's RP2350 driver (`protocols/hitec/rp2350/hitec_line.c`) against a fake of the pico-sdk calls it makes (`fake_pico_hitec/`): the order in which it stops a state machine, lets the receive channel take the FIFO, reads the channel's count and restarts.
- [`test_hitec_link`](test/host/test_hitec_link.c): The panel's half of the HITEC page (`shared/bench/hitec_link.c`) against the page itself (`shared/outputs/hitec_port.c`) in a loopback through the link dispatch: the way in and out, every refusal the page gives, a request the page ends without running it, the key and the check, a command without an answer 1, 2 and 3 times, one taken with its answer lost (its SEQ tells), STOPPED and CLEAR, ABORT at each stage of a request, POWER with and without a PD mini, at most 4 exchanges a pass.
- [`test_hitec_link_loss`](test/host/test_hitec_link_loss.c): The panel's half of the HITEC page (`shared/bench/hitec_link.c`) when the link fails under it: the link lost at 5 points of a request, the port held over a silence and released by CLOSE, a port another writer opened or commanded, another writer's command at the SEQ a lost try left free (a step, CLOSE and CLEAR), an IOmcu that starts again (idle, under a request, under a request and a command at SEQ 0), a command at SEQ 0 refused with its answers lost, SEQ across 65535, the 25,000ms limit and the poll periods, both across the wrap of the millisecond clock.
- [`test_hitec_link_run`](test/host/test_hitec_link_run.c): A session with a servo end to end: `hitec_session` (`protocols/hitec`) hands out the steps, the panel's link half (`shared/bench/hitec_link.c`) runs each on the HITEC page (`shared/outputs/hitec_port.c`) through the link dispatch, and the servo model of `hitec_sim.h` answers.
- [`test_hitec_live`](test/host/test_hitec_live.c): The live loop's core (`protocols/hitec/hitec_live.c`): the D series target mapping, the pass's command, its judge and FIND STOP.
- [`test_hitec_move`](test/host/test_hitec_move.c): MOVE SERVO on the Hitec programmer's model (`shared/bench/hitec_move.c`): the gate and each refusal with nothing sent, the passes toward the followed position with the slew and the reach, the end with its reboot and its compare, a bind by each judge with the move back, the current at the stall level under and over 400ms, the 32-bit ms wrap, and every hard end: STOP, a switch to SAFE at the bench, the link lost, the supply off, the AS5600 gone, a failed read, ABORT.
- [`test_hitec_panel`](test/host/test_hitec_panel.c): The Hitec programmer's overlay (`shared/ui/prog_servo/hitec_panel*.c`) on the whole loopback of `hitec_prog_rig.h`: the SERIES row before CONNECT and kept in the settings, a change of series dropping the other series' read; CONNECT, the rows a read fills; the PORT row naming the port and its GPIO in every state; CLOSE while the port is held opening LEAVE, and a hold of 2s leaving; a port another session holds offering RELEASE PORT; a classic servo with no PD mini refused with its reason; CONNECT a 2s hold with a PD mini and a tap without one, and taken back by a touch loss found after its hold completed; the supply's lock while a port is held; the restore question after a LEAVE and after no other end of the hold; every control a tap target above the alert band, every label and value inside its field and every note above the band, in English and German, for both series.
- [`test_hitec_panel_file`](test/host/test_hitec_panel_file.c): The servo files and backups in the Hitec programmer's overlay (`shared/ui/prog_servo/hitec_panel_file.c`): FILES in place of SERIES while the port is held, its pages of 5 and their turn back to the first, the keyboard of a new file's name with the next proposed name and the names the card refuses, a load into the draft, CHECK THIS FILE for a soft rule and for another model, RESTORE of the session's backup with the count of cells of no setting it writes back, FACTORY DEFAULT from MORE, a backup file that brings a cell of no setting back, the load page counting it and WRITE's hold sending it, both refused with an edit standing, the backup file's line on the SERVO tab, the notes of what the write of waiting edits does, the state line while the backup file is saved, a list the card does not give in 5000ms, FILES without a card, and every new page and message in both languages inside the card.
- [`test_hitec_panel_find`](test/host/test_hitec_panel_find.c): FIND STOP on the Hitec programmer's overlay (`shared/ui/prog_servo/hitec_panel_move.c`): the row in DIRECTION's place while MOVE SERVO's loop runs, its two keys of 48px and more, a tap that starts the search on one side and a second that ends it, the other side's key taking no tap meanwhile, the note while it runs, the line of each way it ends in both languages, and a tab change during the search.
- [`test_hitec_panel_frame`](test/host/test_hitec_panel_frame.c): HITEC's screen around its session (`servo_prog_ready.c`): no CLOSE, the home tag closes the session; the READY card names PORT, the supply CONNECT switches and the servo read, and follows SERIES as HITEC's SETTINGS list changes it; with OUTPUTS as the target PORT is red and a tap opens the PORT list; the footer's middle is WRITE n VALUES, grey and naming why before CONNECT, and asks no ARM.
- [`test_hitec_panel_gate`](test/host/test_hitec_panel_gate.c): The Hitec overlay's write gate around WRITE n VALUES' hold: the gate opened for one write and shut when the write is refused, the hold that a finger, the home tag or the session ends, the presses a moving session keeps, and the taps that look at the card slot.
- [`test_hitec_panel_move`](test/host/test_hitec_panel_move.c): MOVE SERVO on the Hitec programmer's overlay (`shared/ui/prog_servo/hitec_panel_move.c`): the row on the D series TRAVEL tab, its page with the risks and the hold, the band's hint of a short release, the refusal said where the gate refuses, the `-/`+ keys of the positions with their repeat, the keypad between them, the live lines that name the port the loop drives, and the ways off: a tap on ON, a tab change, CLOSE and the home tag, a STOP; and the SERVO screen's guide, which offers no page while the loop runs.
- [`test_hitec_panel_node`](test/host/test_hitec_panel_node.c): CONNECT of the HITEC programmer on a servo node port (`hitec_panel_edit.c`, `hitec_panel_page.c`, `hitec_panel_text.c`): the PORT row names the node port or the reason CONNECT is refused there, a refused CONNECT opens nothing, and the ask page before a session at another voltage switches the node's other ports off holds the OPEN back until its hold.
- [`test_hitec_panel_run`](test/host/test_hitec_panel_run.c): The Hitec programmer's run seam on the overlay (`shared/ui/` `hitec_panel_run.c`) on the loopback of `hitec_panel_rig.h`: CONNECT, the write and LEAVE polled in order for a D series servo (the save, 100ms, the reboot, 1000ms, the read-back) and for a classic one (the cells and the balance); a CONNECT that finds no servo; a CONNECT on an ARMED bench; ready while the overlay holds the port; the backup file kept over LEAVE; the operator's supply back at the run's end; a write the servo does not take.
- [`test_hitec_panel_states`](test/host/test_hitec_panel_states.c): The Hitec programmer's overlay (`shared/ui/prog_servo/hitec_panel*.c`) in every state and with every editor, on the loopback of `hitec_prog_rig.h`: the state line of each state, a retry and its code, a port without a pin; MORE with the programming voltage and current on the keypad at their limits and CANCEL, and on the rbmod carrier the 5V fixed in their place; READ ALL, ABORT and CLEAR by their buttons; the home tag over an editor, without a port and over another session's port; a hold that the finger leaves; values that show raw, a fail-safe position, LIMP and an overload limit; a classic resolution and a classic servo whose name no model has; a D series servo whose number no model has, a classic checksum that does not balance, a voltage above 6.0V, a message the state line says, the registry's hooks, a D series leave and a note that does not fit above the message.
- [`test_hitec_panel_stop_fingers`](test/host/test_hitec_panel_stop_fingers.c): The Hitec programmer's overlay stops the servo on the press, whatever other fingers hold (`shared/ui/prog_servo/hitec_panel_touch.c`): MOVE SERVO while it reads ON, and the FIND STOP key whose side searches, act as the contact comes down, the only contact on the glass with track id 1, 2 or 3, or a further one while one contact holds the overlay's press and others rest on the glass.
- [`test_hitec_panel_unit`](test/host/test_hitec_panel_unit.c): RESTORE of the session's backup in the Hitec programmer's overlay (`shared/ui/prog_servo/hitec_panel_file.c`, `hitec_panel_page.c`) for a servo the bench does not tie to the backup: a D series servo and a classic servo without a serial.
- [`test_hitec_panel_write`](test/host/test_hitec_panel_write.c): The Hitec programmer's overlay writing (`shared/ui/prog_servo/hitec_panel_edit.c`, `hitec_panel_page.c`): a value edited by its list and its keypad, marked `*`; CHECK THIS CHANGE held and cancelled; WRITE n VALUES by its 2s hold; REPAIR CHECKSUM from MORE; RESTORE's list after an interrupted write; the keypad's refusal with its reason; every new page's lines inside the page in both languages; with STOP latched no line offers CLEAR; the card half, the record notes, RESTORE's page, the refusals the pages say, the keypads on a raw value, a pressed row, and every write message's lines.
- [`test_hitec_pio`](test/host/test_hitec_pio.c): The Hitec line's PIO (programmable `input/output`) program, run on the host (`protocols/hitec/rp2350/hitec_line.pio`), with the arithmetic that feeds it and reads it (`protocols/hitec/hitec_pio.c`).
- [`test_hitec_pio_answer`](test/host/test_hitec_pio_answer.c): The end of a LISTEN's answer on the Hitec line's PIO program (`protocols/hitec/rp2350/hitec_line.pio`), run on the host by the model of `hitec_pio_model.h`: the answer is 10 bit times, and the receiver waits for the next byte from the end of the answer's stop bit, not from the end of the 16 bit times of the answer word.
- [`test_hitec_port`](test/host/test_hitec_port.c): The HITEC page on a programming port (`shared/outputs/hitec_port.c`): the way in, every refusal of OPEN and of a transaction, each transaction kind, the decoders on the page, the capture's 16 bytes and their times, the write key, the staged CRC (cyclic redundancy check) and SEQ, ABORT, the transaction count and the frame a SEND has on the wire.
- [`test_hitec_port_cut`](test/host/test_hitec_port_cut.c): An error while the HITEC page holds a port (protocol 4.31): the panel's OFF of the supply, which the SUPPLY page holds back from the PD mini while the port writes to the servo's memory: while a SEND whose frame writes runs and for `HITEC_PORT_WRITE_TAIL_MS` after it, or while the last command taken started its step with `LINK_HT_W_CMD_MORE` (`hitec_port_writing()`, `supply_page_port_writes()`).
- [`test_hitec_port_entry`](test/host/test_hitec_port_entry.c): The HITEC page's classic entry decoder (`shared/outputs/hitec_port.c`, protocol 4.47, `LINK_HITEC_DEC_ENTRY`): a POWER whose LISTEN takes both `+` of a classic servo, the first answered, decoded on the IOmcu.
- [`test_hitec_port_hold`](test/host/test_hitec_port_hold.c): The HITEC page's hold of the SUPPLY page (`shared/outputs/hitec_port.c`, protocol 4.29): held in every state from the OPEN that takes the port to the CLOSE that gives it back, and released by every way the port ends.
- [`test_hitec_port_rx`](test/host/test_hitec_port_rx.c): The HITEC page's receive mode (`shared/outputs/hitec_port.c`, protocol 4.24): write register 23, what an OPEN takes from it, the transactions a PRECHARGE line refuses, and the supply going off under a PRECHARGE receive, POWER's ramp included.
- [`test_hitec_port_stop`](test/host/test_hitec_port_stop.c): The HITEC page's stops and supply (`shared/outputs/hitec_port.c`): a stop in each state and what it blocks until CLEAR, an unsafe bench, CLOSE, the POWER cycle with its 4800 to 6000mV bounds, a supply that does not read off or refuses the ON, the 10s abort, and each timer across the wrap of the millisecond clock.
- [`test_hitec_pre`](test/host/test_hitec_pre.c): The precharge-and-sample receiver's core (`protocols/hitec/hitec_pre.c`): the cycle arithmetic, the sampler's PIO program, the decoder and the run, without a pin.
- [`test_hitec_prog`](test/host/test_hitec_prog.c): The Hitec programmer's model (`shared/bench/hitec_prog.c`) on the whole loopback: CONNECT, the entry and the read of the full set for a D series and a classic servo, READ ALL, LEAVE; every refusal of CONNECT, each with nothing sent; the programming voltage and current at their bounds; a command the control task does not take in time; the ids after a model that starts again; the clock across its wrap.
- [`test_hitec_prog_backup`](test/host/test_hitec_prog_backup.c): The Hitec programmer's load of a backup file (`shared/bench/` `hitec_prog_file.c`) on the whole loopback of `hitec_prog_rig.h`:
- [`test_hitec_prog_chain`](test/host/test_hitec_prog_chain.c): The Hitec programmer's chain of custody (`hitec_prog.c` `read_done()`, `hitec_prog_file.c` `hpf_read_done()`) on the whole loopback of `hitec_prog_rig.h`: a D series read is of the servo read before it while every writable register is as that read found it, or, after a write left unverified, while the record's verdict is SAME, DONE or MIX.
- [`test_hitec_prog_codes`](test/host/test_hitec_prog_codes.c): Every code the Hitec programmer's model (`shared/bench/hitec_prog.c`) turns into a message, and its edges, by feeds written by hand: each refusal of the page, each outcome kind and result, each answer of the link's task that is not OK, a request without an outcome past `HITEC_PROG_RUN_MS`, an ABORT before the command is taken, the command ids across 2^32 and the operations refused in each state; a step its decoder refuses, an ABORT of a step not handed out and of an OPEN on its way, a RELEASE the page refuses, a link back after a loss, READ ALL on a stopped port and a CLEAR given up; a command unanswered for 2s with no gate and with its pass claimed, the last port and pin and one past them, an ABORT with nothing out.
- [`test_hitec_prog_file`](test/host/test_hitec_prog_file.c): The Hitec programmer's files and backups (`shared/bench/hitec_prog_file.c`) on the whole loopback of `hitec_prog_rig.h`:
- [`test_hitec_prog_reread`](test/host/test_hitec_prog_reread.c): The second read before a Hitec write's plan (`shared/bench/hitec_prog_write.c`) on the whole loopback of `hitec_prog_rig.h`:
- [`test_hitec_prog_run`](test/host/test_hitec_prog_run.c): The Hitec programmer's run seam (`shared/bench/hitec_prog_run.c`) on the whole loopback of `hitec_prog_rig.h`:
- [`test_hitec_prog_safe`](test/host/test_hitec_prog_safe.c): The Hitec programmer's model (`shared/bench/hitec_prog.c`) where the bench stops: a STOP during READ ALL, a switch to SAFE at the bench alone, an ABORT, a lost link, a panel that starts again with the port held (the IOmcu's failsafe latched, CLEAR refused UNSAFE, ARM refused while the port is held), a port another session opened, an IOmcu that does not trust the heartbeat, an arm asked while the port is held, and a transaction that never ends.
- [`test_hitec_prog_unit`](test/host/test_hitec_prog_unit.c): The unit the Hitec programmer's session backup is of (`shared/bench/` `hitec_prog_unit.c`, the RESTORE gate in `hitec_prog_write.c`) on the whole loopback of `hitec_prog_rig.h`:
- [`test_hitec_prog_write`](test/host/test_hitec_prog_write.c): The Hitec programmer's writes (`shared/bench/hitec_prog_write.c`) on the whole loopback of `hitec_prog_rig.h`:
- [`test_hitec_reg`](test/host/test_hitec_reg.c): The register models of Hitec servos (`protocols/hitec/hitec_reg.c`): the image, the parameter table, every encoding and model identification, on the bench reads of `hitec_reg_fix.h`.
- [`test_hitec_reg_plan`](test/host/test_hitec_reg_plan.c): The writes of the Hitec register models (`protocols/hitec/hitec_reg.c`): the edits' side effects and the write plans, on the bench reads of `hitec_reg_fix.h`.
- [`test_hitec_rx_link`](test/host/test_hitec_rx_link.c): The panel's half of the Hitec receive mode (`shared/bench/hitec_rx_link.c`): when SETUP's Hitec D receive is written to the HITEC page's register 23, what each answer leaves, and what the row says, against an IOmcu of 4.24 and of 4.23.
- [`test_hitec_series_row`](test/host/test_hitec_series_row.c): HITEC's READY card SERIES row (`servo_prog_ready.c`, `servo_pick.c`): the second of four rows, D SERIES or CLASSIC as `SET_HITEC_SERIES` holds it; a tap opens the two over the left column and a pick writes the setting, asks a save and reaches the programmer's next CONNECT; LIMIT RUN's and RUDDER AUTO's SERVO stay; while the page holds the port the row shows the session's series and a tap names why it takes no pick. The bench is `hitec_limit_panel_rig.h`.
- [`test_hitec_session`](test/host/test_hitec_session.c): The Hitec session (`protocols/hitec/hitec_session.c`): the steps it hands out and what it does with their results, on the rig of `hitec_session_rig.h`.
- [`test_hitec_session_move`](test/host/test_hitec_session_move.c): The Hitec session's move (`hitec_session_move()`), on the rig of `hitec_session_rig.h`.
- [`test_hitec_session_write`](test/host/test_hitec_session_write.c): The Hitec session's writes (`protocols/hitec/hitec_session.c`), on the rig of `hitec_session_rig.h`: the plans of both families, their read- back and leave.
- [`test_hitec_wire`](test/host/test_hitec_wire.c): The Hitec protocol core without a wire (`protocols/hitec/hitec_wire.c`): the frames of both families, the transactions, the reply decoders and the clock helpers.
- [`test_hold_button`](test/host/test_hold_button.c): The hold's flash as `ui_hold_tick()` starts it, and the hold button that draws it (`ui_hold_button()`, `ui_hold_ghost()`).
- [`test_hold_flash`](test/host/test_hold_flash.c): The hold flash walk: every 2s hold this rig reaches, driven through its screen, flashes as it fires.
- [`test_hold_hint`](test/host/test_hold_hint.c): The hint a 2s hold button gives when it lifts before 2s.
- [`test_i2c_pair`](test/host/test_i2c_pair.c): The I2C pin pair rule, three times over: the link's `link_sn_pins_pair()` (`shared/link/include/link_pages_sense.h`), the queue driver's `i2c_txq_block_pair()` (`protocols/i2c_txq/rp2350/i2c_txq_block.h`) and the TPS55285 target driver's `tps55285_i2c_rp2350_pair()` (`protocols/tps55285/rp2350`).
- [`test_i2c_txq`](test/host/test_i2c_txq.c): The I2C transaction queue's order and limits (`protocols/i2c_txq`), over the modelled bus of `i2c_txq_model.c`.
- [`test_i2c_txq_calls`](test/host/test_i2c_txq_calls.c): The I2C transaction queue's calls into and out of its done callback (`protocols/i2c_txq`), over the modelled bus of `i2c_txq_model.c`.
- [`test_i2c_txq_wire`](test/host/test_i2c_txq_wire.c): The I2C transaction queue on a wire (`protocols/i2c_txq`), over the modelled bus of `i2c_txq_model.c`, on a clock advanced 1us at a time.
- [`test_imu`](test/host/test_imu.c): The IMU's reading (`imu.h`).
- [`test_imu_angles`](test/host/test_imu_angles.c): The IMU model fed three angles and a time (`imu_feed_angles()`), for a sensor other than the WitMotion: the same low-pass, still time, rate and age as a WitMotion angle frame through `imu_feed()`.
- [`test_imu_ctl`](test/host/test_imu_ctl.c): The Bluetooth IMU's controller (`imu_ctl.h`) against the scripted host stack and sensor of `ble_sim.h`, 1ms at a time (`imu_rig.h`).
- [`test_imu_filter`](test/host/test_imu_filter.c): The IMU's angle low-pass (`imu.h`): deg += (new - deg) `/` k per angle frame and axis, IMU FILTER k 1 to 50; its seed, its wrap at 180°, the still time that waits for it to settle, the settle allowance AUTO adds, and the angle's text in hundredths.
- [`test_imu_groups`](test/host/test_imu_groups.c): The Bluetooth IMU's command groups across link drops (`imu_ctl.h` on `imu_rig.h`): a group is unlock, register writes and SAVE, and it reaches the sensor whole on one connection or is sent again whole.
- [`test_imu_pane`](test/host/test_imu_pane.c): SETUP > WIRELESS > IMU (`wireless_pane.h`, `sensors_rows.h`): the entry's rows, its state column, and what a RATE or an ALGORITHM change does.
- [`test_imu_sensor`](test/host/test_imu_sensor.c): The sensor side of the Bluetooth IMU (`imu_sensor.h`) without a radio: the test stands in for the link, says whether the stream flows and takes the commands when it asks for them.
- [`test_ina228`](test/host/test_ina228.c): The INA228's codec and driver, and the sensor bus under both drivers, against a modelled part (`fake_ina.h`).
- [`test_ina3221`](test/host/test_ina3221.c): The INA3221's codec and driver, against a modelled part (`fake_ina.h`).
- [`test_inj_emu`](test/host/test_inj_emu.c): The touch injector's core (`testbench/touch-injector/core`): the GT911 register file and the command and gesture engine for one contact, the protocol-1 commands without id=, driven as the RP2350 build drives them (`inj_rig.h`).
- [`test_inj_line_id`](test/host/test_inj_line_id.c): The touch injector's wiring check (`testbench/touch-injector/core`): which of GP4 and GP5 carries SCL, read from synthetic I2C (Inter- Integrated Circuit) traffic sampled as core 1 samples it.
- [`test_inj_multi`](test/host/test_inj_multi.c): The touch injector with several contacts at once: id= on tap, hold, swipe and release, the contacts command, and the GT911 frames that carry up to five contacts, each with its own track ID, per report period.
- [`test_instruments_layout`](test/host/test_instruments_layout.c): RECEIVER and BALANCE at the 1024 x 600 sizes: every tab, button and key is a finger tall and acts where it is drawn; none of BALANCE's is a stop control; nothing is drawn under the alert band in English or German, empty or at the fullest; the longest texts fit the lines the cards hold.
- [`test_iomcu_pages`](test/host/test_iomcu_pages.c): The write guards of the IOmcu's output pages (`firmware/iomcu/src/` `iomcu_pages.c`, `iomcu_bind.c`) on the module wired by hand, compiled as they stand over fake pins (`iomcu_rig.h`).
- [`test_iomcu_pages_rbmod`](test/host/test_iomcu_pages_rbmod.c): The write guards of the IOmcu's output pages (`firmware/iomcu/src/` `iomcu_pages.c`) on a board with soldered pins, the rbmod carrier, compiled as they stand over fake pins (`iomcu_rig.h`).
- [`test_iomcu_pins_gen`](test/host/test_iomcu_pins_gen.c): The pins the IOmcu image for the RP2350-CAN module wired by hand (board 1) reserves at boot (`iomcu_pins.h`) against that board's catalogue: `iomcu_pins_check.h`.
- [`test_iomcu_pins_rbmod`](test/host/test_iomcu_pins_rbmod.c): The pins the IOmcu image for the rbmod carrier (board 2) reserves at boot (`iomcu_pins.h`) against that board's catalogue: `iomcu_pins_check.h`.
- [`test_iomcu_pins_rsn`](test/host/test_iomcu_pins_rsn.c): The pins the IOmcu image for the servo node (board 3) reserves at boot (`iomcu_pins.h`) against that board's catalogue: `iomcu_pins_check.h`.
- [`test_iomcu_pins_rsn9`](test/host/test_iomcu_pins_rsn9.c): The pins the IOmcu image for the servo node(9x) carrier (board 4) reserves at boot, and the boot chain that depends on them: `main.c` reserves `outbind_reserved_mask()` | `IOMCU_RESERVED_PINS`, restores the SENSE page's frame and map from the stored set-up, and SENSE then reads the three INA3221s.
- [`test_iomcu_ports`](test/host/test_iomcu_ports.c): The calls the IOmcu makes over its programmer families (`firmware/iomcu/src/iomcu_ports.c`), compiled here as they stand, on the real ports and pages.
- [`test_iomcu_screen`](test/host/test_iomcu_screen.c): IOMCU (`iomcu_screen.h`) and the router's gate of the logic analyser image: SETUP's tile, the install's and the way back's 2s holds and what greys them, PIN, MODE, ARM, STOP on the touch, SAVE TO CARD, the screens the LA image keeps shut, and the band's LA mode.
- [`test_iomcu_supply`](test/host/test_iomcu_supply.c): A write of the IOmcu's SUPPLY page (`supply_take()`, `firmware/iomcu/src/` `iomcu_sense.c`), compiled as it stands over a fake flash store and a fake UART (universal asynchronous receiver-transmitter) (`iomcu_rig.h`).
- [`test_keypad`](test/host/test_keypad.c): The numeric keypad: what a key adds, what OK hands back and what it refuses, and the press contract every button here keeps.
- [`test_keypad_rows_kst`](test/host/test_keypad_rows_kst.c): The servo programmer's keypads (KST and Chaservo) held to `keypad_rows_rig.h`'s four rules: every number field of TUNE, PULSE and FAILSAFE on a servo read, and MORE's programming voltage, current and PWM wait before CONNECT. A tap opens the keypad with the field's name, unit, the range the core takes and the field's digits; a value past the range is refused and the field keeps its value; CANCEL keeps it; OK sets the value typed. A switch toggles and STRETCH opens its list: neither opens the keypad.
- [`test_keypad_rows_motor`](test/host/test_keypad_rows_motor.c): Every row of MOTOR & ESC > SETTINGS held to `keypad_rows_rig.h`'s four rules on a SAFE bench: a tap on its value box opens the keypad with the row's label, unit, range and its step's digits; a value past the range is refused and the row keeps its value; CANCEL keeps it; OK sets the value typed. The rows are every number of the schema's ESC `/` BENCH category.
- [`test_keypad_rows_servo`](test/host/test_keypad_rows_servo.c): SERVO's keypads held to `keypad_rows_rig.h`'s four rules: the hub list's pulse widths, TRIM, TRAVEL and a CUSTOM frame rate, RUDDER's LENGTH and RUDDER AUTO's box. The supply's set points are SUPPLY's keypads (`test_keypad_rows_supply`). SWEEP's and TEST's numbers are rows of their lists, whose keypad is `ui_setlist.h`'s (`test_servo_test_list`). A tap opens the keypad with the row's title, unit, range and digits; a value past the range is refused and the row keeps its value; CANCEL keeps it; OK sets the value typed.
- [`test_keypad_rows_setup`](test/host/test_keypad_rows_setup.c): Every number row of SETUP's lists (PANEL, SD CARD, SENSORS) held to `keypad_rows_rig.h`'s four rules: a tap on its value opens the keypad with the row's label, unit, range and its step's digits; a value past the range is refused and the row keeps its value; CANCEL keeps it; OK sets the value typed.
- [`test_keypad_rows_stick`](test/host/test_keypad_rows_stick.c): Every row of ESC STICK's SETTINGS list held to `keypad_rows_rig.h`'s four rules: a tap on its value opens the keypad with the row's label, unit, range and its step's digits; a value past the range is refused and the row keeps its value; CANCEL keeps it; OK sets the value typed. The list's rows are every number of the schema's stick category.
- [`test_keypad_rows_supply`](test/host/test_keypad_rows_supply.c): SUPPLY's keypads held to `keypad_rows_rig.h`'s four rules: the two set points on LIVE and every number row of the SETTINGS list. A tap opens the keypad with the row's title, unit, range and digits; a value past the range is refused and the row keeps its value; CANCEL keeps it; OK sets the value typed, and a cap or trip the row's rule moves onto another step shows what was stored.
- [`test_keypad_sign`](test/host/test_keypad_sign.c): The numeric keypad's +`/-` key and a caller's refusal: a signed keypad's keys, -200 taken, -201 refused, -0 read as 0, the sign on an empty entry, and a value refused by the caller's own rule, with the caller's reason drawn in place of the range until the next key; and the range line, its unit joined to a symbol and spaced from a word, in English and German.
- [`test_knob`](test/host/test_knob.c): The rotary knob: the MT6701 angle decode, the relative-motion mapping across the 16383 to 0 wrap, and the rules that stop a knob that is gone from moving anything.
- [`test_kst_card`](test/host/test_kst_card.c): The card's side of the servo programmer's files (`shared/bench/kst_card.c`) over a directory in memory: every answer a save, a list and a load give, with the text of `kst_file.h` and the names of `servo_store.h` under it.
- [`test_kst_connect_grey`](test/host/test_kst_connect_grey.c): CONNECT of KST's session is green only where its press starts: with a reason that stands before anything is sent the button is grey, the press puts the reason in the alert band, no hold begins and the IOmcu gets nothing; the READY card's PORT row is red with no pin.
- [`test_kst_cycle_wait`](test/host/test_kst_cycle_wait.c): The wait after a REBOOT's supply cycle (link protocol 4.30): the KST page on a programming port (`shared/outputs/kst_port.c`) takes `LINK_KS_W_CMD_LEAVE` on a REBOOT from PROGRAMMING and waits in LEAVING for `LINK_KS_W_LEAVE_MS` after `RAIL_WAIT`, and the panel's link module (`shared/bench/kst_link.c`) sends the bit and the wait to an IOmcu of 4.30 only.
- [`test_kst_file`](test/host/test_kst_file.c): The KST servo configuration file: the text of an image, reading it back, reading a text a person wrote, and holding either against a servo.
- [`test_kst_line`](test/host/test_kst_line.c): The KST line's RP2350 driver (`protocols/kst/rp2350/kst_line.c`) against a model of the pad and of the pico-sdk calls it makes (`fake_pico/`): the level on the wire at every call from the close to the next user of the pin.
- [`test_kst_link`](test/host/test_kst_link.c): The panel's half of the KST page (`shared/bench/kst_link.c`) end to end: panel module, link dispatch (`shared/link/link_dev.c`), the programming port and its page (`shared/outputs/kst_port.c`), the session (`protocols/kst`) and the simulated servo of `kst_sim.h`.
- [`test_kst_panel`](test/host/test_kst_panel.c): The overlay of the programmer for KST and Chaservo servos (`shared/ui/prog_servo/kst_panel.c`): what a touch does in each state, what each page asks for, and what the operator is told. The bench under it is `kst_panel_rig.h` on `kst_rig.h`: the simulated servo, the IOmcu's port, link dispatch and the panel's link module. The servo files, the cases with no card and the limit run are `test_kst_panel_files.c`, `test_kst_panel_nocard.c` and `test_kst_panel_limrun.c`.
- [`test_kst_panel_edit`](test/host/test_kst_panel_edit.c): The programmer overlay's tabs and edits: the keypad's range, the hard and soft limits, the switch, the step key and its repeat.
- [`test_kst_panel_expert`](test/host/test_kst_panel_expert.c): KST EXPERT MODE: what the KST and Chaservo programmer hides with the mode OFF, the SERVO > SETTINGS > DUT row that switches it, and the pages that name a hidden value an unwritten edit or a restore changes.
- [`test_kst_panel_files`](test/host/test_kst_panel_files.c): The servo files in the overlay of the programmer (`shared/ui/prog_servo/kst_panel.c`): FILES lists the card, a save asks for a name, a load becomes the pending values, and the first write saves the servo to a file.
- [`test_kst_panel_frame`](test/host/test_kst_panel_frame.c): KST's screen around its session (`servo_prog_ready.c`): the session has no CLOSE and the home tag is its way back; the READY card in the output card's place names PORT, the supply CONNECT switches and the servo read; a tap on PORT opens the PORT list until the session holds the port, a tap on another row names it; the footer's middle is the session's WRITE n VALUES, not ARM, and writes from any tab; a finger on the card or on WRITE keeps SETTINGS and the PORT list shut.
- [`test_kst_panel_gate`](test/host/test_kst_panel_gate.c): The programmer overlay's write gate around WRITE n VALUES' hold and the hold pages: what the press refuses, the gate opened for one operation and shut when it is refused or ends, the hold that a finger, the home tag or the session ends, and the presses that a session leaving its state keeps until the tick ends them.
- [`test_kst_panel_layout`](test/host/test_kst_panel_layout.c): The KST and Chaservo programmer's layout on SERVO's left card: tap targets, the alert band and the fullest list and page.
- [`test_kst_panel_leave`](test/host/test_kst_panel_leave.c): The programmer overlay's current limit, the supply it asks for, and the port it gives back: connect, the wait before PWM and what a leave, a STOP and a lost link leave behind.
- [`test_kst_panel_limrun`](test/host/test_kst_panel_limrun.c): The limit run through the SERVO screen and the overlay of the programmer (`shared/ui/prog_servo/kst_panel.c`, `shared/servo/servo_limrun.c`): the LIMITS page, the refusals before a drive, and the sessions, their 5.0V and the backups around a run on the programming port.
- [`test_kst_panel_limrun_again`](test/host/test_kst_panel_limrun_again.c): LIMIT RUN started again after a run that failed with values written (`shared/servo/include/servo_orig.h`): the card and the report of the failed one, and the 40% of the new one on the values before it.
- [`test_kst_panel_nocard`](test/host/test_kst_panel_nocard.c): The overlay of the programmer with no card (`shared/ui/prog_servo/kst_panel.c`): a write, a restore and a release whose card is missing, put in late or pulled, and the record of an interrupted write read from the card.
- [`test_kst_panel_node`](test/host/test_kst_panel_node.c): CONNECT of the KST programmer on a servo node port (`kst_panel_edit.c`, `kst_panel_warn.c`): refused with the port's reason and nothing sent; the ask page before a session at another voltage switches the node's other ports off, whose hold connects and whose CANCEL sends nothing; and a CONNECT with no other port on that goes at once.
- [`test_kst_panel_notes`](test/host/test_kst_panel_notes.c): The programmer overlay's notes: their flow under the rows, the value tabs' hint, pages, the standing lines and the message.
- [`test_kst_panel_orig`](test/host/test_kst_panel_orig.c): What a servo held before failed runs, through the screens: LIMIT RUN run after run, KST's RESTORE with a label and its list without one, a restart of the panel inside a run, and the stores (`shared/ui/servo_run/servo_orig_keep.c`).
- [`test_kst_panel_ports`](test/host/test_kst_panel_ports.c): The KST and Chaservo programmer on a programming port other than the first (protocol 4.26): the session runs on the port SERVO TESTER names, the IOmcu hands it that port's pin, and SERVO > PROGRAM's row names the port and its pin and goes PORT IN USE while the HITEC page holds it.
- [`test_kst_panel_screen`](test/host/test_kst_panel_screen.c): The programmer overlay on the SERVO screen: the pulse while the port is held, the settings that cannot move, the supply and the ARM hold.
- [`test_kst_panel_texts`](test/host/test_kst_panel_texts.c): The programmer overlay's texts: a line for every message in English and German, every state drawn in both, and the rows a wrapped text takes.
- [`test_kst_panel_type`](test/host/test_kst_panel_type.c): The programmer overlay's TYPE row and the supply cycle as the overlay shows it: the type asked before a load, the lines under the rows, the notes after a write and the page of LEAVE.
- [`test_kst_panel_write`](test/host/test_kst_panel_write.c): The programmer overlay's write: WRITE n VALUES' 2s hold, the card, the working line, an abort, a lost link, the record of an interrupted write and LEAVE with unwritten edits.
- [`test_kst_panel_writepage`](test/host/test_kst_panel_writepage.c): The programmer overlay's unwritten edits on LEAVE's page: each value from the servo's to the new one and the count of the rest; a soft limit asked again; and the lines of a write that runs.
- [`test_kst_pio`](test/host/test_kst_pio.c): The KST line's PIO (programmable `input/output`) program, run on the host (`protocols/kst/rp2350/kst_line.pio`), with the arithmetic that feeds it and reads it (`protocols/kst/kst_pio.c`).
- [`test_kst_plan`](test/host/test_kst_plan.c): KST write plans: which registers are written, in which order, and what the servo holds between two writes.
- [`test_kst_port`](test/host/test_kst_port.c): The KST page on a programming port (`shared/outputs/kst_port.c`) against the simulated servo of `kst_sim.h` and a simulated PD mini: every way out of PWM (pulse-width modulation) and back, the refusals, a stop in each state and in the middle of a frame, the write enable, the supply set, cycled, refusing and not answering, and each timer across the wrap of the millisecond clock.
- [`test_kst_port_cut`](test/host/test_kst_port_cut.c): An error while the KST page holds a port (protocol 4.31): the panel's OFF of the supply, which the SUPPLY page holds back from the PD mini while the port writes to the servo's memory (`kst_port_writing()`, `supply_page_port_writes()`).
- [`test_kst_prog`](test/host/test_kst_prog.c): The servo programmer's state (`shared/bench/kst_prog.c`), end to end: the programmer, the panel's link module, link dispatch, the programming port, the session and the simulated servo of `kst_sim.h`.
- [`test_kst_prog_card`](test/host/test_kst_prog_card.c): The servo programmer's card operations (`shared/bench/kst_prog_card.c`), end to end over the rig of `kst_prog_fix.h`: the save, the list and the load of servo files, and the save of the servo's file before the first write, against the card model of `kst_fake_card.h`.
- [`test_kst_prog_cycle`](test/host/test_kst_prog_cycle.c): The servo programmer's supply cycles (`shared/bench/kst_prog.c`), end to end on the rig of `kst_prog_fix.h`: CONNECT switches a PD mini's output off and on before the sync, LEAVE after a write switches it off and on before PWM, and without a PD mini neither is switched.
- [`test_kst_prog_gone`](test/host/test_kst_prog_gone.c): The servo programmer's last message when the session goes, and what opens CHECK THIS FILE: the soft limits' base, the servo as the session found it.
- [`test_kst_reg`](test/host/test_kst_reg.c): The KST register image: the field table, the conversions between a raw value and the displayed one, the layout fingerprint and the limits.
- [`test_kst_session`](test/host/test_kst_session.c): KST session against a simulated servo: entry, the read passes, a plan's writes with read-back, retry and roll-back, the full verify, and what the master does on the wire while it runs them.
- [`test_kst_wire`](test/host/test_kst_wire.c): KST frames and the reply decoder, fed the captures a servo and a bad line produce.
- [`test_la_cfg`](test/host/test_la_cfg.c): The bench logic analyser's configuration check and capture formats (`protocols/la/la_cfg.c`, `la_board.c`, `include/la_fmt.h`).
- [`test_la_console`](test/host/test_la_console.c): The bench logic analyser's session and console words (`protocols/la/la_run.c`, `la_con.c`) against a model of the pins, the bank and the capture engine.
- [`test_la_fetch`](test/host/test_la_fetch.c): A logic analyser capture fetched for the card and saved there: the sequencer (`shared/la_sr/la_get.c`) over `la_xfer.c` against the IOmcu's pages (`la_page.c`), then `la_save.c` on a card in memory (`fm_fake.h`).
- [`test_la_fmt_sr`](test/host/test_la_fmt_sr.c): The logic analyser's capture layouts (`protocols/la/include/la_fmt.h`) as sigrok session files (`shared/la_sr/la_sr_cap.c`): every layout built with `la_fmt`'s own helpers, written through the adapter into `la_sr`, and read back through zlib sample by sample against a model of the levels.
- [`test_la_page`](test/host/test_la_page.c): The `LA_CTL` and `LA_DATA` pages (`la_page.c`) against a capture source modelled in memory: the SAFE gate on ARM, the bank's ARM ending a capture and keeping it, the command's SEQ and its repeat, the staged request and its CRC, the 32-bit fields, and the blocks of `LA_DATA`.
- [`test_la_page_run`](test/host/test_la_page_run.c): The `LA_CTL` and `LA_DATA` pages on the logic analyser's session (`la_page_run.c` over `protocols/la/la_run.c`), as the LA image serves them, against a model of the pins, the bank and the capture engine.
- [`test_la_pio`](test/host/test_la_pio.c): The bench logic analyser's (LA) PIO (programmable `input/output`) programs, run on the host (`protocols/la/rp2350/la_edge.pio`, `la_raw.pio`).
- [`test_la_sr`](test/host/test_la_sr.c): A logic analyser capture as a sigrok `.sr` file (`shared/la_sr`).
- [`test_la_trig`](test/host/test_la_trig.c): The bench logic analyser's trigger over an edge stream and its UART decoder (`protocols/la/la_trig.c`, `la_uart.c`).
- [`test_la_xfer`](test/host/test_la_xfer.c): A logic analyser capture fetched over the link: the panel's side (`la_xfer.c`) against the IOmcu's pages (`la_page.c`), through `link_host`, `link_port`, the CAN (Controller Area Network) frames and `link_dev`, on a bus that loses chosen requests, chosen replies or frames at random.
- [`test_label_bitmap`](test/host/test_label_bitmap.c): The label's 1-bit canvas: roll limits, the mapping of reading coordinates to the printer's column-major LSB-first bytes, the clip to the label and text in 1-bit and 8-bit faces.
- [`test_label_geom`](test/host/test_label_geom.c): The label's canvas in every geometry a printer file can name (`label_geom_t`): the T50M Pro's own bytes unchanged, each feed edge and dot 0 edge, LSB and MSB first, 0 or 1 black, the byte order turned around, the label at a fixed dot, the margins, and the roll limits at their ends. A dot of every geometry is held against the engine's own line packing (`prn_line_pack()`).
- [`test_label_layout`](test/host/test_label_layout.c): The servo label's layout: the QR code's matrix, version and module size per roll, side by side against stacked, the faces of the lines, DUT NAME's breaks, the refusals and the test label. Every drawn label is checked dot for dot inside the code's block (so no text reaches the quiet zone) and for dots off the label's width.
- [`test_label_narrow`](test/host/test_label_narrow.c): The narrow servo label: a label under 15mm wide, on the ORGSTA S001's geometry (96 dots, 12B lines, MSB first, top edge first, dot 0 at the left, 8 lead lines). The code at 3 dots a module, centered; DUT NAME alone under it where set, else the id's lines; the test label's lines; the refusals under 75 dots and under the code's height; the T50M Pro's 15mm limit kept.
- [`test_layout`](test/host/test_layout.c): The panel's layout header: the figures every screen reads, and the relations between them that the screens assume.
- [`test_layout_screen`](test/host/test_layout_screen.c): LAYOUT on the rbmod carrier and on a board without soldered pins.
- [`test_ledstrip`](test/host/test_ledstrip.c): The LED strip's colour ramp, brightness and modes (`shared/ledstrip/ledstrip.c`, `ledstrip_ramp.c`).
- [`test_ledstrip_cap`](test/host/test_ledstrip_cap.c): The LED strip's 0.80A current cap (`shared/ledstrip/ledstrip_cap.c`).
- [`test_link_artxfer`](test/host/test_link_artxfer.c): Assembling a board drawing out of the blocks the link carries it in.
- [`test_link_bringup`](test/host/test_link_bringup.c): The bring-up diagnosis: each fault is constructed here rather than waited for on a bench.
- [`test_link_can`](test/host/test_link_can.c): The page protocol carried on CAN (Controller Area Network) identifiers.
- [`test_link_crc`](test/host/test_link_crc.c): The CRC-16 (cyclic redundancy check) of the stores and transfers.
- [`test_link_drawing`](test/host/test_link_drawing.c): Reading a board drawing (`LINK_ART_DRAWING`) off bytes somebody else wrote.
- [`test_link_loopback`](test/host/test_link_loopback.c): Both ends of the link, talking to each other over a simulated CAN (Controller Area Network) bus.
- [`test_link_outage`](test/host/test_link_outage.c): The link's outages (`link_outage.h`): when the link-lost screen is due, with the control task's part and the render loop's in every order.
- [`test_link_pages`](test/host/test_link_pages.c): The page dispatcher: what the IOmcu answers, and what it refuses.
- [`test_link_port_batch`](test/host/test_link_port_batch.c): The batch port (`link_batch_port()`, `shared/link/link_port.c`): every frame of one write or read in one call of the transport, the answers through `link_host_accept()`.
- [`test_link_pw_names`](test/host/test_link_pw_names.c): The POWER page's values in words (`shared/link/link_pw_names.c`): board 4's REASON names and board 3's TRIPPED words.
- [`test_link_read_split`](test/host/test_link_read_split.c): A read over the link in parts the panel's receive FIFO holds (`link_read_split()`, `shared/link/link_port.c`, and the device end in `shared/link/link_dev.c`): no request asks for more than `LINK_READ_REGS_MAX` registers, so no reply is more than 4 frames, and a wide read is one state of the page however often the page changes.
- [`test_link_reply_order`](test/host/test_link_reply_order.c): The panel takes a reply's frames in any order (`link_host_accept()`): a 32-register DATA reply of 8 frames and the 8 ACK frames of a 32-register write, encoded with `link_can_encode()` and decoded as received, in 1000 seeded random orders, in reverse, and with duplicates (the answer to the 50ms repeat) mixed in.
- [`test_link_retry`](test/host/test_link_retry.c): The repeat of a request whose answer is lost: the panel's `link_host_retry()` against the IOmcu's `link_dev_dispatch()`, over a modelled CAN (Controller Area Network) bus with a millisecond clock.
- [`test_link_uart`](test/host/test_link_uart.c): Link frames on a UART: COBS (consistent overhead byte stuffing) framing with a CRC-16 (cyclic redundancy check), `shared/link/link_uart.c`.
- [`test_link_uart_loopback`](test/host/test_link_uart_loopback.c): Both ends of the link over a modelled UART (universal asynchronous receiver-transmitter): `link_host.c` at the node, `link_uart_dev.c` and `link_dev.c` at the IOmcu, `link_uart.c`'s framing between them (`uart_link_rig.h`).
- [`test_link_uart_retry`](test/host/test_link_uart_retry.c): The repeat and the timeout over a modelled UART (universal asynchronous receiver-transmitter): the node's `link_host_retry()` against the IOmcu's `link_uart_dev.c` and `link_dev_dispatch()` (`uart_link_rig.h`).
- [`test_link_update`](test/host/test_link_update.c): The IOmcu firmware update, both ends over the real link layer.
- [`test_link_watchdog`](test/host/test_link_watchdog.c): Both watchdogs, driven through their transitions against a mock clock.
- [`test_log_cadence`](test/host/test_log_cadence.c): The run log's cadence: one row per sample, stamped with the wall time since the run's start.
- [`test_log_cols`](test/host/test_log_cols.c): The bench log's INA3221 columns with `SENSE_MAP` in force (`log_cols.h`): a group per watched target, named after it, FAST's first, at most three; written from `bench_state_t`.chw on the row of its window, and read back by the reader, which groups them as INA3221.
- [`test_log_csv`](test/host/test_log_csv.c): Host unit tests for the CSV analysis (`shared/logfile/log_csv.c`): finding the delimiter, the decimal convention, the units and the time axis of a file, building the arrays that are plotted, the row cap, the allocator and the error paths.
- [`test_log_event`](test/host/test_log_event.c): The `event` column of MOTOR, SERVO and SUPPL files (`log_event.h`): each word written and read back, the run's events as the control task keeps them, the writer's event cell and end row against the reader, the fullest SERVO file of 27 columns against the ceilings of 32, 26 (firmware 0.23.18) and 25 (0.23.17), an event on the run's first and last row, the graph's EVENT marks, and a file without the column.
- [`test_log_fig`](test/host/test_log_fig.c): The figures LOGS' TABLE compares (`log_fig.h`): every figure of a LIMIT, a SERVO sweep and an AUTOMATIC TEST fixture against a hand-computed answer, and each limit: an empty matched range, one row, a constant column, no angle column, no `travel (ms)` value, a file past `LOG_FIG_ROWS`. The table of several runs, its steps and its writing. The fixtures' figures are held to `fixtures/log_fig.json`, which the browser viewer's tests read; `LOG_FIG_JSON_WRITE`=1 in the environment rewrites it.
- [`test_log_info`](test/host/test_log_info.c): The `info` cell (`log_info.h`): its keys and escape rule, the date and an unset clock, the longest cell, the reader of a whole file, and the three bench files (MOTOR, SERVO, SUPPL) written by `log_writer.c` and read back with LOGS' reader at 32 and at 25 columns. ATEST, LIMIT and RUDDR files are read back in `test_servo_test.c`, `test_servo_limrun_rows.c` and `test_servo_rauto.c`.
- [`test_log_label`](test/host/test_log_label.c): The names of the files LOGS shows side by side: what tells them apart in the cells there are.
- [`test_log_marks`](test/host/test_log_marks.c): The traces and markers of LOGS' XY graph (`log_marks.h`), read from the files the bench writes: a LIMIT RUN of `servo_limrun_rig.h` written by the run and read back, its bound rows the markers; LIMIT's traces split by search and side, searches 2 and 3 dashed; a side with no bound; RUDDR's SEARCH and STEPS pictures, of a file of 13 columns and of one of firmware 0.23.17; a file of one row; a blank line, which the build skips; the row ceiling; the marker ceiling; and the walk of the rows (`log_csv_each_row()`).
- [`test_log_name`](test/host/test_log_name.c): Run log names by writer: ATESTnnn for the AUTOMATIC TEST, LIMITnnn for a LIMIT RUN's report, SERVOnnn and MOTORnnn for an ARMED run by the screen that armed it, SUPPLnnn for a supply run; BENCHnnn and ESCnnn of firmware 0.21.0 and older read back; one number series across all 7 in a folder.
- [`test_log_node_cols`](test/host/test_log_node_cols.c): The servo node's columns in a SERVO and a MOTOR file (`log_node.h`, `log_writer_set_node_ports()`, `log_writer_set_node()`) and the stream's windows on their way into them (`srv_win_log.h`).
- [`test_log_numbers`](test/host/test_log_numbers.c): Host unit tests for the number parsing of the log reader: splitting a value from its unit, the evidence a value gives for the German or English decimal convention, parsing under a known convention, units and time units.
- [`test_log_open`](test/host/test_log_open.c): A log file is made, never emptied (`log_open.h`): a run's CSV and a test's report are opened by it, and a file of that name that came to the card since the number was taken keeps its contents.
- [`test_log_preset`](test/host/test_log_preset.c): The presets of LOGS' plot (`log_preset.h`): each kind of file matched by its header alone, by its name alone and by a labelled name; the files of firmware 0.21.0 and 0.23.17; a file with a column missing; a foreign CSV that matches none; and the columns a preset picks. The MOTOR, SERVO, SUPPL, ATEST and LIMIT headers are the writers' own, so a renamed column fails here.
- [`test_log_reader`](test/host/test_log_reader.c): Host unit tests for the CSV reader's byte layer (`shared/logfile/log_reader.c`): the row splitter with its quoting, line ends and store limits, the delimiter sniffer, a source that fails part way, and the tail read that finds a cut last row past the row cap.
- [`test_log_series`](test/host/test_log_series.c): The colour and the dash of LOGS' series (`log_series.c`): the quantity's colour whatever the column's place, a step for a second series of a quantity, commands dashed among readings, on a band and on a chip's mark.
- [`test_log_span`](test/host/test_log_span.c): The arithmetic of LOGS' two cursors and zoom keys (`log_span.h`): the figures between two rows against a direct sum, in either order, over one row, with cells that hold no number and with rows left out; the window of `+` and `-` in rows at both ends of a file, at the narrowest window and at the whole file; the range of time they ask for; the rows a knob's turn is worth.
- [`test_log_sweep`](test/host/test_log_sweep.c): A SERVO run against its pulse (`log_sweep.h`): the rising and the falling rows and the period, of a triangle, a sine and a square sweep the bench's curve drives `servo_sim`'s servo through and the logger writes (`servo_sweep_csv.h`); a sweep with dwells; a run with one reversal and with none; a paused sweep; LIVE drags; and the rules' limits on runs made by hand: 3 and 4 reversals, 3 of 5 and 4 of 6 periods that agree, a period 5% and 15% off, an end 1% and 3% of the span off, rows without a number, no time column, more reversals than are kept; and the split from a file's pulse cells as read (`log_sweep_split_cells()`).
- [`test_log_take`](test/host/test_log_take.c): The logger's numbering in a folder, `log_take()`, over a card held in memory: the folders made one level at a time, one walk per folder until a take fails, the 10 probes, the 3 refused creates, and the open marks of one folder that do not hold back a file in another.
- [`test_log_throttle`](test/host/test_log_throttle.c): A MOTOR file's commanded throttle (`throttle (%)`, after `rpm`): on an IOmcu's sample the THROTTLE in force when it was read, the last one the IOmcu acknowledged, 0 under an ARM that arms no motor (`bench_throttle_t`); on the model's the throttle it runs at.
- [`test_logs_strip`](test/host/test_logs_strip.c): The LOGS tile's strip: one tile, two screens. Tabs change screen, the home tag of each goes to the menu, a level under the first takes no tab. LOGS' WI-FI button: where it sits, what takes no press on it, and the way back from WI-FI.
- [`test_logview`](test/host/test_logview.c): Host unit tests for the log viewer screen: opening a file, the states of the card, and the import view.
- [`test_logview_compare`](test/host/test_logview_compare.c): LOGS' comparison of up to 4 files (`log_compare.h`): MORE > COMPARE and its panel of 4 rows; 1, 2, 3 and 4 files; a file switched off and on by its chip; QUANTITY; one scale over every file; the matched range and two files with disjoint pulse ranges; files with and without the `info` cell and the marks for another meter and another set voltage; the 49th file of the list on the folder's second page; a file of another kind refused; the fourth file's allocation refused while the others stay; a compared file deleted while shown and by LOGS' DELETE; time files aligned at their first rows; RUDDER AUTO's other picture; the cursor and each file's value at it; the home tag; and a steady frame that draws nothing.
- [`test_logview_compare_more`](test/host/test_logview_compare_more.c): LOGS' comparison beside the bench's other views: set voltages compared in whole millivolts; a BENCH-named supply run listed; renamed run logs listed beside the originals; one cursor, the knob and the readout under the plot; TABLE taking the knob first and showing the compared files' figures; no EVENT line over a comparison; a compared file's unreadable cells named; a press held across GRAPH | TABLE cancelled.
- [`test_logview_compare_refuse`](test/host/test_logview_compare_refuse.c): LOGS' comparison at its edges (`log_compare.h`): the refusals of a file of more than 2,048 rows, of a file gone from the card and of a file with no rows, in English and German; a compared file without a column of the reference, drawn without a line and with no value at the cursor; another angle source marked, the angle node's among them; the `info` cell's date; the list with no other file of the kind; MORE > COMPARE's touches: a drag over the plot, a tap on an empty slot, a press that is no tap, a second finger on the list and on the panel; the reference deleted; the public reads outside their range.
- [`test_logview_cursors`](test/host/test_logview_cursors.c): LOGS' plot keys and two cursors (`log_cursors.h`): `-`, `+` and FIT on a MOTOR run over its time and on a file plotted by row number, at both ends of the file and at 8 rows; the hold-repeat of `<` and its timing; a press that slides off a key; A|B setting B and swapping the cursor moved; the figures between the cursors against a direct sum, zoomed and whole; the line under the plot in English and German; the XY graph's grey zoom keys; and a turn of the knob and the Dial, one window computation a turn; a cursor on an END row's event line.
- [`test_logview_cuts`](test/host/test_logview_cuts.c): LOGS' notes on a file past a limit (`log_table.h`, `log_graph.h`): TABLE's figures from rows 1-4096 of a SERVO run of 4,097 rows, none for one of 4,096; in a comparison the note names the file; a LIMIT RUN of 2,049 rows opens by row number with the note that the XY graph takes at most 2,048, one of 2,048 opens in the graph without it; both notes drawn and in German.
- [`test_logview_delete`](test/host/test_logview_delete.c): Host unit tests for deleting a file in the log viewer.
- [`test_logview_graph`](test/host/test_logview_graph.c): LOGS' graph of an XY file (`log_graph.h`): a LIMIT RUN's and a RUDDER AUTO's file open in the graph over the pulse; the markers at the plot's first and last pixel column; a side with no bound; a file of one row; the chips' value at the cursor; a chip tap that focuses, hides and brings back its series, and the focused scale at the left edge; the cursor by finger and by < and >, over the rows drawn only; RUDDR's SEARCH and STEPS tabs; a second finger on a footer key while one holds the cursor; BACK; and the frame work of a steady frame under the logs limit of `tools/frame_cost.py`.
- [`test_logview_layout`](test/host/test_logview_layout.c): LOGS at the 1024 x 600 sizes: the file list shows seven rows on a 48px pitch, each row a finger tall from its top pixel to its bottom one; the scroll bar reaches the last row of a card of 20 runs; no text or control of any view reaches the alert band, in English or German, with the longest warnings and messages showing. A report opens in the text viewer, `test_files_view.c`'s.
- [`test_logview_pages`](test/host/test_logview_pages.c): Host unit tests for the pages of the log viewer's list and its scroll bar.
- [`test_logview_plot`](test/host/test_logview_plot.c): Host unit tests for the log viewer's plot view.
- [`test_logview_preset`](test/host/test_logview_preset.c): LOGS' routes with the presets (`log_preset.h`): OPEN on a file the bench wrote goes to the plot with the preset's columns; a foreign CSV and a run's name over columns no preset knows go to the import view; MORE > COLUMNS reaches the import view; BACK and the home tag return where the plot came from; a press beside MORE's list closes it and presses nothing; FILES' OPEN takes the same route.
- [`test_logview_pulse`](test/host/test_logview_pulse.c): A SERVO run in LOGS' graph against its pulse (`log_graph_int.h`, `log_sweep.h`): MORE's X AXIS rows on a SERVO run and not on a MOTOR run or a SERVO run past 2,048 rows; X AXIS: PULSE draws the rising rows 2px in the series' colour and the falling rows 1px in its dim shade, a turn at each reversal; the period in the summary over the time and over the pulse, and none for a run with one reversal; X AXIS: TIME back; a file opened again opens over its time; COLUMNS where it was; the texts in German; two cursors over the pulse (`log_cursors.h`).
- [`test_logview_rank`](test/host/test_logview_rank.c): Host unit tests for the order of a card's runs in the log viewer.
- [`test_logview_report`](test/host/test_logview_report.c): Host tests for the reports on LOGS.
- [`test_logview_row`](test/host/test_logview_row.c): A row of the LOGS file list: the file's name, its date as FILES INFO writes it and its size.
- [`test_logview_table`](test/host/test_logview_table.c): LOGS' TABLE (`log_table.h`): the GRAPH | TABLE tabs on a LIMIT, ATEST and SERVO file's graph, over time and over its pulse, and on no other; TABLE's lines, the conditions of the `info` cell, a step's heading; a drag that scrolls a line per 24px and stops at the last page; < and > a page; a press under the table that moves no cursor; GRAPH back; a new file opening on GRAPH; the tabs taken from the summary row's whole height; German.
- [`test_logview_tabs`](test/host/test_logview_tabs.c): Host unit tests for the log viewer's folder tabs.
- [`test_logview_time`](test/host/test_logview_time.c): LOGS' graph of a time file (`log_graph.h`, `log_graph_int.h`): an AUTOMATIC TEST recorded on the bench (`fixtures/servo-mg90s.csv`) and a SERVO run of INA3221 windows (`fixtures/servo-ms24-windows.csv`) drawn over their time; a step in time of exactly the gap threshold and one row interval more; a time that steps back; 257 marks; a strip that changes in every pixel column; the spans of `>` and `clipped`; the chips' taps and the presses MORE, BACK and a reload cancel; two fingers' zoom; the frame work of a steady frame; the summary in German; and a constant series of 1e9.
- [`test_logview_touch`](test/host/test_logview_touch.c): Host unit tests for the log viewer's touch rules and its text.
- [`test_logwriter`](test/host/test_logwriter.c): The logger, checked against this project's own reader: every case writes a run, parses it with the CSV (comma-separated values) reader, and asserts on what comes out.
- [`test_loop_watch`](test/host/test_loop_watch.c): The IOmcu's watchdog on its own main loop (`loop_watch.h`): when the firmware enables the RP2350's watchdog, where it feeds it, and what a restart by it reports.
- [`test_lzlit`](test/host/test_lzlit.c): `protocols/supvan`'s literal-only LZMA encoder against golden streams of `tools/lzlit.py` (`test/host/fixtures/supvan/lzlit-*.bin`, and label-lit.lz of the captured print buffers label-bufs.bin), byte for byte, fed whole and in uneven pieces; the header; the overflow answer at one byte short and at the exact size; the bound on input that grows.
- [`test_mbal_guide`](test/host/test_mbal_guide.c): MOTOR & ESC > BALANCE's step line (`mbal_guide.h`): the step from the node's reading, the runs and the solver's status, and its text in English and German.
- [`test_mcp2515`](test/host/test_mcp2515.c): The extended identifier, spread across four registers with a three-bit gap in the middle of the second.
- [`test_mcp4728`](test/host/test_mcp4728.c): The MCP4728 codec (`protocols/mcp4728/mcp4728.c`).
- [`test_menu_openers`](test/host/test_menu_openers.c): The menu's openers through the router: SERVO's caps button to SUPPLY's LIMITS, DUT's AS5600 button to SENSORS, UPDATES' and LOGS' buttons to WI-FI and the TARGET row from a programmer asking for a port, RUDDER AUTO's READY rows ANGLE and METER, LIMIT RUN's METER and TEST's METER on the PD mini to SENSORS on the part that watches the target, the ANGLE SOURCE list's AS5600 entry from RUDDER, RUDDER AUTO, TEST and LIMIT RUN to SENSORS, PORT's `OUTPUTS: NO PIN` entry and RECEIVER's OPEN OUTPUTS to OUTPUTS on SERVO PWM, and the READY row SERVO's refusal on an ARMED bench. Each one's way back by the home tag, its refusal while the target refuses, a busy target, what a later entry by a tile finds, LOGS' and FILES' SETTINGS to SD CARD, MOTOR & ESC > BALANCE's BALANCE NODE to WIRELESS, and the rule that no text names a path.
- [`test_motor`](test/host/test_motor.c): What the bench screen decides: hit regions, the commands it produces, and the two rules that keep a tap from spinning something.
- [`test_motor_arm`](test/host/test_motor_arm.c): The MOTOR & ESC screen's throttle against the bench's armed state: no control changes it while the bench is not armed, a disarm returns it to 0%, and every arm starts from there.
- [`test_motor_balance`](test/host/test_motor_balance.c): MOTOR & ESC > BALANCE (`motor_balance.h`) and the BALANCE screen's node readings, drawn with model values.
- [`test_motor_balance_keys`](test/host/test_motor_balance_keys.c): MOTOR & ESC > BALANCE's blade count, rotor and step line on the screen (`motor_balance.h`): one count and one rotor with BALANCE, the band's word when a change clears runs, the keypad SAFE only and over the body, the next key in the OK colour.
- [`test_motor_draw`](test/host/test_motor_draw.c): The bench screen's panes and redraws: both framebuffers, the plot of a run, and the gestures that are cancelled.
- [`test_motor_layout`](test/host/test_motor_layout.c): MOTOR & ESC at the 1024 x 600 sizes: DISARM is the footer's middle slot, a finger tall, acts where it is drawn and lies above the alert band, apart from the other controls; the cards end 8px over the footer and no text of LIVE, TABLE or the SETTINGS list reaches the alert band, in English or German at the longest texts.
- [`test_motor_logname`](test/host/test_motor_logname.c): RENAME LOG on MOTOR & ESC: the button in the strip row, dimmed and saying why while ARMED, while ARM is held, while a log is open, with no log since the start, with AUTO LOGS OFF and with the log's card gone; the keyboard it opens with the run's plain name and the label; ARM, the knob and the bench under it; the home tag and the bench leaving SAFE closing it; OK handing one request over and the answer coming back as the band's notice.
- [`test_motor_node_target`](test/host/test_motor_node_target.c): MOTOR & ESC's TARGET with motors on the servo node (`motor_workbench.c`, `motor_screen.c`): the node's throttle outputs named as `NODE S3` (`MODUL S3`), several with `+N`, both boards in the warning colour, and the bench's own names back once the node's outputs go.
- [`test_motor_program`](test/host/test_motor_program.c): MOTOR & ESC's PROGRAM: its list (the registry's MOTOR rows, no modelled protocol among them), the STICK MENU row that opens ESC STICK full width, the output strip in place of the tabs and the output card, its text per state and its fit in both languages, the session's hold on every press, the home tag's levels and the DISARM on leaving.
- [`test_motor_throttle`](test/host/test_motor_throttle.c): The bench screen's throttle at an arm and its TARGET row: every arm starts from zero, no command or drag outlives the disarm, and the row names the protocol and the pins, counts them, takes its colour from its state and redraws when they change.
- [`test_motor_workbench`](test/host/test_motor_workbench.c): MOTOR & ESC as a workbench: the strip LIVE | PROGRAM and what each task keeps, the footer's SETTINGS and the list it opens (its rows, scroll, keypad, SAVE, RESET, the leave warning and the home tag), the pulse rows' lock and the SAFE rule of the list, the CONTROL card's TARGET row and its lock, the way to OUTPUTS and back; the TARGET text with DShot programming ports beside the slots and alone, in 18 and 26 cells.
- [`test_mstime`](test/host/test_mstime.c): The wrap-safe millisecond helpers: the deadline helpers at the deadline, one millisecond either side and across the 2^32 wrap; the span helper at its edge and across the wrap; the time since a start that lies ahead.
- [`test_nav`](test/host/test_nav.c): The shell: the band, the router, and the two safety properties they carry.
- [`test_nav_alert`](test/host/test_nav_alert.c): The shell's alerts: the band's two rows, the 30s clear, slots taken back or replaced, the tap that clears one, and what the band shows.
- [`test_nav_bubble`](test/host/test_nav_bubble.c): The band's chips and their bubbles: what each opens, that none covers STOP, and how each follows the bits it names.
- [`test_nav_contact`](test/host/test_nav_contact.c): Who owns a contact: one owner from its DOWN to its UP, the screen or the router. A contact that comes down on the band, leaves by it, or outlives a touch loss.
- [`test_nav_drag`](test/host/test_nav_drag.c): A drag that leaves by the band or ends under STOP, ARM, HOME or a touch loss, for the throttle, the dial, the speed and the set point.
- [`test_nav_mark`](test/host/test_nav_mark.c): The shell's simulation mark and the cached chrome: what it covers, what it lets through, and what repaints when it switches.
- [`test_nav_stop`](test/host/test_nav_stop.c): STOP and DISARM act on the press, and a press the router keeps ends a latched drag, with the second contact on the glass and injected.
- [`test_nav_success`](test/host/test_nav_success.c): The alert band's success (`ui_router_set_success()`): its colour, its time, and the alert and the notice that go before it.
- [`test_nav_tiles`](test/host/test_nav_tiles.c): The shell's navigation: the SETUP tiles, WiFi and its opener, the home tag climbing one level from every screen, the home grid with its texts in both languages, and every screen's title.
- [`test_nc_ble`](test/host/test_nc_ble.c): The node core's Bluetooth LE (Low Energy) peripheral (`firmware/nodecore/ble/nc_ble.c`) on a stand-in of NimBLE: when it advertises, a start NimBLE refuses, made again every 1000ms until one succeeds, the device holds it off or a link stands; and whose events reach the protocol: the link's, never a second central's.
- [`test_nc_board_ws169`](test/host/test_nc_board_ws169.c): The Waveshare ESP32-S3-Touch-LCD-1.69's pin table (`firmware/nodecore/include/nc_board_ws169.h`), read through `nc_board.h` as the node image reads it.
- [`test_nc_glue`](test/host/test_nc_glue.c): The node core's calls of ESP-IDF for the cell and the touch controller (`firmware/nodecore`, `nc_power.c` and `nc_touch.c`), on the calls of `nc_stub/` and the 1.69's board header.
- [`test_nc_link`](test/host/test_nc_link.c): The node's one link (`firmware/nodecore/ble/nc_link.h`) and the reason a second panel reads from it.
- [`test_nc_nvs`](test/host/test_nc_nvs.c): The node core's NVS (non-volatile storage) backend (`firmware/nodecore/store/nc_nvs.c`) on a stand-in of ESP-IDF's calls: a record never stored is told from one that cannot be read, each kind goes through its own call, and every write is committed and every handle closed.
- [`test_nc_touch_es3c28p`](test/host/test_nc_touch_es3c28p.c): The touch controller of the LCDWIKI ES3C28P (FT6336G): `nc_touch_check.h` with the board's calls and its glass.
- [`test_nc_touch_k518`](test/host/test_nc_touch_k518.c): The touch controller of the Guition JC3636K518C (CST816S): `nc_touch_check.h` with the board's calls.
- [`test_nc_touch_ws169`](test/host/test_nc_touch_ws169.c): The touch controller of the Waveshare ESP32-S3-Touch-LCD-1.69 (CST816): `nc_touch_check.h` with the board's calls and its glass.
- [`test_nc_touch_ws185`](test/host/test_nc_touch_ws185.c): The touch controller of the Waveshare ESP32-S3-Touch-LCD-1.85 (CST816): `nc_touch_check.h` with the board's calls and its glass.
- [`test_ncore_latch`](test/host/test_ncore_latch.c): The power of a node board with a latch (`shared/ncore/ncore_latch.c`): the Waveshare 1.85 in its power and its angle role.
- [`test_ncore_led`](test/host/test_ncore_led.c): A node board's status LED (`shared/ncore/ncore_led.c`).
- [`test_ncore_policy`](test/host/test_ncore_policy.c): The node core's power decisions (`shared/ncore/ncore_policy.c`).
- [`test_ncore_role`](test/host/test_ncore_role.c): The node core's role rules (`shared/ncore/ncore_role.c`), the node images' table (`firmware/node/main/common/node_roles.c`) and rcnode's ROLE write and CONFIG kind (`protocols/rcnode`).
- [`test_ncore_store`](test/host/test_ncore_store.c): The node core's settings records (`shared/ncore/ncore_store.c`).
- [`test_node_aface`](test/host/test_node_aface.c): The angle role's settings, travel and CALIBRATE's face names (`firmware/node/main/screen/node_aface.c`), and the touch-face board's INA228 full scale and I2C SCAN line (`node_rface.c`): the rules the screens (`node_bui*.c`) show and step through.
- [`test_node_ang_axis`](test/host/test_node_ang_axis.c): The angle node's NODE AXIS from the store (`firmware/node/main/sensor/node_ang_policy.c`).
- [`test_node_ang_policy`](test/host/test_node_ang_policy.c): The angle role's pure decisions (`firmware/node/main/sensor/node_ang_policy.c`).
- [`test_node_ang_rcal`](test/host/test_node_ang_rcal.c): The angle node's remote CALIBRATE (`firmware/node/main/sensor/node_ang_rcal.c`).
- [`test_node_balance`](test/host/test_node_balance.c): The balance node's readings, captures and solution on the panel (`node_balance.h`), and both methods end to end: a rotor model's 1x vectors encoded as reports, carried by `bal_rig.h`'s node through the controller's decode, captured and solved.
- [`test_node_bui`](test/host/test_node_bui.c): The touch nodes' bench-style screens on the glass (`firmware/node/main/screen/node_bui*.c`): every scene the docs show, in English and German, lies inside the safe circle (radius 174 about the middle, 6px inside the glass's edge) on the round 1.85 and inside the rounded outline, 3px off the edge, on the 1.69; every target is 56px (7.3mm) or more, on the 1.69 62px (7.2mm) or more, in both directions, over the 48px of the display node and the servo node, and the panel's 7.2mm or more; no two targets overlap and nothing lies under a target; every text fits its item; no page runs out of items.
- [`test_node_bui_nav`](test/host/test_node_bui_nav.c): The round node's bench-style screens' navigation (`firmware/node/main/screen/node_bui*.c`): every tap goes through a target the page on screen shows.
- [`test_node_bui_redraw`](test/host/test_node_bui_redraw.c): The touch nodes' redraw of what changed (`shared/dial` `nui_dirty()`, `nui_draw_rect()`) on the ANGLE home (`firmware/node/main/screen/node_bui*.c`): a new angle sample redraws its boxes only, a step without one redraws nothing, the boxes drawn alone give the frame the whole page gives, and the bytes a 20ms tick sends fit the bus of each board.
- [`test_node_graph`](test/host/test_node_graph.c): The display node's graph model without hardware (`firmware/node/main/screen/node_graph.c`).
- [`test_node_gview`](test/host/test_node_gview.c): The display node's graph screen without hardware (`firmware/node/main/screen/node_gview.c`).
- [`test_node_light`](test/host/test_node_light.c): The display node's strip inputs and LIGHT chip (`firmware/node/main/board/node_light.c`).
- [`test_node_motor`](test/host/test_node_motor.c): MOTOR & ESC on the servo node's outputs (`shared/ui/node_link/node_motor.c`): the node's throttle outputs read from the remote IOmcu's snapshot, held to the node's own reading of the same pages (`firmware/node/main/` `node_srv_thr.c`'s `nthr_bound()`); where the run's motors are; ARM's refusals in their order and at their limits; what the run asks of the bench's one state; the node's BENCH page in the bench state; the gap judgement at its ms boundaries and across the clock's wrap; INA228 SOURCE SERVO NODE changed on a SAFE bench only.
- [`test_node_policy`](test/host/test_node_policy.c): The node's battery and sleep decisions (`firmware/node/main/common/node_policy.c`).
- [`test_node_pwr_sens`](test/host/test_node_pwr_sens.c): The power node's INA228 search and shunt setting (`firmware/node/main/sensor/node_pwr_sens.c`), over the modelled bus of `fake_ina.h`.
- [`test_node_recs`](test/host/test_node_recs.c): The records of the node's own settings (`firmware/node/main/common/node_recs.c`).
- [`test_node_role`](test/host/test_node_role.c): The role a node starts in and its change (`firmware/node/main/common/node_role.c`) in the C6-Zero's power image, which offers the power and the balance role.
- [`test_node_role_refused`](test/host/test_node_role_refused.c): The start of an image whose servo role has no write gate (`firmware/node/main/common/node_role.c`, with a role table of this suite).
- [`test_node_scan`](test/host/test_node_scan.c): The node SETUP's I2C SCAN (`firmware/node/main/common/node_scan.c`), over fake parts.
- [`test_node_setup`](test/host/test_node_setup.c): The display node's boot splash and its own SETUP (`firmware/node/main/screen/node_setup.c`, `node_setup_view.c`).
- [`test_node_srv_ask`](test/host/test_node_srv_ask.c): The servo node's ARM card (`firmware/node/main/servo/node_srv_ask.c`) with its policy (`node_srv_policy.c`).
- [`test_node_srv_ble`](test/host/test_node_srv_ble.c): The servo role's part of the node's Bluetooth LE (`firmware/node/main/servo_ble/node_srv_ble.c`) with the bond's rules (`node_srv_bond.c`) as the firmware has them; the link's security and the posts to `srv` are this suite's.
- [`test_node_srv_bond`](test/host/test_node_srv_bond.c): The servo node's bond rules and pairing window (`firmware/node/main/servo_ble/node_srv_bond.c`).
- [`test_node_srv_bscr`](test/host/test_node_srv_bscr.c): The servo node's BOND screen (`firmware/node/main/servo_screen/node_srv_bscr.c`) and the bond on the band and the ARM card (`node_srv_draw.c`, `node_srv_touch.c`).
- [`test_node_srv_frame`](test/host/test_node_srv_frame.c): The servo node's side of `protocols/rcnode` (`firmware/node/main/` `node_srv_frame.c`): the panel's writes into the `srv` task's posts, and the view into `RCNODE_T_SRV` and `RCNODE_T_SRV_PW`, and the KEEPALIVE gap.
- [`test_node_srv_grant`](test/host/test_node_srv_grant.c): The servo node's run grant (`firmware/node/main/servo/node_srv_grant.c`) with its card (`node_srv_ask.c`) and policy (`node_srv_policy.c`): one 2s hold on the RUN card arms a LIMIT RUN or RUDDER AUTO on a node port for its whole run.
- [`test_node_srv_grant_off`](test/host/test_node_srv_grant_off.c): An OFF pressed on the servo node against what a central sends after it (`nsg_off_here()` of `node_srv_grant.c`, `node_srv_grant_rig.h`).
- [`test_node_srv_menu`](test/host/test_node_srv_menu.c): The servo node's MENU, its pages and its own settings (`firmware/node/main/servo_screen/node_srv_menu.c`, `node_srv_uiset.c`): the band's button, every button's size, what each tap and hold does, RESTART's gate, the language rule and the settings' store.
- [`test_node_srv_policy`](test/host/test_node_srv_policy.c): The servo node's safety decisions (`firmware/node/main/servo/node_srv_policy.c`).
- [`test_node_srv_poll`](test/host/test_node_srv_poll.c): The servo node's poll of the Core2350B (`firmware/node/main/servo/node_srv_poll.c`).
- [`test_node_srv_power`](test/host/test_node_srv_power.c): The servo node's screen switching the servo rail: the policy's gate for an ON and the OFF owed (`firmware/node/main/` `node_srv_policy.c`), and the rail as the screen shows it, its reasons and the refused ON's words (`node_srv_rail.c`).
- [`test_node_srv_pump`](test/host/test_node_srv_pump.c): The order in which the servo node's pump takes the panel's operations (`firmware/node/main/servo/node_srv_pump.c`), over the real queue and counts (`node_srv_evq.c` on a FreeRTOS queue of this file) into the real policy, card, grant and switch.
- [`test_node_srv_pw`](test/host/test_node_srv_pw.c): The screen's switch of the rail and the ports (`firmware/node/main/servo/node_srv_pw.c`) against a fake IOmcu: board 3's RAIL ON through the PD mini, the OFFs, the refusals and the drops.
- [`test_node_srv_role`](test/host/test_node_srv_role.c): The servo node's Bluetooth LE path as the image links it: `node_ble.c`'s GATT (generic attribute profile) callback on `nc_stub/host/ble_hs.h`, the role `node_role_start()` picks, its hooks (`node_srv_ble.c`), the bond's rules and the sink (`node_srv.c`, `node_srv_frame.c`).
- [`test_node_srv_stall`](test/host/test_node_srv_stall.c): The servo node's stall stop (`firmware/node/main/servo/node_srv_stall.c`), with the policy's stop (`node_srv_policy.c`) and the dispatch and the frame's event (`node_srv_frame.c`).
- [`test_node_srv_sub`](test/host/test_node_srv_sub.c): The servo node's page subscriptions (`firmware/node/main/servo_ble/node_srv_sub.c`): up to 4 slots read at their period and pushed as `RCNODE_T_SRV_PAGE`.
- [`test_node_srv_thr`](test/host/test_node_srv_thr.c): A central's THROTTLE on the servo node (`firmware/node/main/` `node_srv_thr.c`), with the policy's age and latch (`node_srv_policy.c`), the frame's flag and the dispatch (`node_srv_frame.c`), and the channel commands' rule for throttles (`node_srv_win.c`).
- [`test_node_srv_touch`](test/host/test_node_srv_touch.c): The servo node's touch (`firmware/node/main/servo_screen/node_srv_touch.c`): the press, the tap, the 2s hold and what each does on the screen.
- [`test_node_srv_tun`](test/host/test_node_srv_tun.c): The servo node's page tunnel (`firmware/node/main/servo_ble/node_srv_tun.c`), with the dispatch of `RCNODE_OP_SRV_TUN` (`node_srv_frame.c`) and the policy's KEEPALIVE and STOP (`node_srv_policy.c`).
- [`test_node_srv_tunq`](test/host/test_node_srv_tunq.c): The page tunnel's glue on the servo node's `srv` task (`firmware/node/main/servo_ble/node_srv_tunq.c`) over the real tunnel, bindings and grant: a session's ON opens the node's RUN page before its frame goes, one kept off by an OFF on the node opens nothing and goes nowhere, any other frame opens nothing, and a batch that finds the mailbox full is answered BUSY.
- [`test_node_srv_view`](test/host/test_node_srv_view.c): The servo node's screen without hardware: the bindings (`firmware/node/main/servo/node_srv_bind.c`), the model, traces, layout and texts (`node_srv_view.c`) and the drawing (`node_srv_draw.c`).
- [`test_node_srv_view_menu`](test/host/test_node_srv_view_menu.c): The servo node's boot splash and the pages that follow it (`firmware/node/main/servo_screen/node_srv_spl.c`, `node_ui.c`): the 10s timer, what ends it, the MENU button, an open page staying open while a central connects, and the splash's drawing.
- [`test_node_srv_view_run`](test/host/test_node_srv_view_run.c): The servo node's screen while a paired panel holds it: the RUN page, and the panel's name in the band (`firmware/node/main/servo_screen/node_srv_draw.c`).
- [`test_node_srv_win`](test/host/test_node_srv_win.c): The servo node's channel stream and the central's channel operations (`firmware/node/main/servo_ble/node_srv_win.c`): `RCNODE_T_SRV_WIN` and `RCNODE_T_SRV_PASS` from the node's view, and the rules that take or refuse SETMV, SOURCE, PEAKS and CMD.
- [`test_node_store`](test/host/test_node_store.c): The node's own settings and their store (`firmware/node/main/common/node_store.c`), over a store in memory.
- [`test_node_strip`](test/host/test_node_strip.c): The display node's LED strip (`firmware/node/main/board/node_strip.c`) over a recording fake of its hardware (`fake_strip_hw.c`): every frame that would go out on IO44 is recorded with its current estimate.
- [`test_node_temp`](test/host/test_node_temp.c): The display node's 8 TMP1075s (`firmware/node/main/sensor/node_temp.c`), over the modelled bus of `fake_ina.h`.
- [`test_node_text`](test/host/test_node_text.c): The words on the nodes' own screens (`shared/text`'s `node_text.def`): every German converts what its English converts, the faces hold every letter, and each reader gives the English where a text has no German.
- [`test_node_vals`](test/host/test_node_vals.c): The values the nodes' screens show (`firmware/node/main/screen/node_vals.c`), on the critical sections of `nc_stub/`, which this suite counts.
- [`test_node_view`](test/host/test_node_view.c): The display node's screen without hardware (`firmware/node/main/screen/node_view.c`).
- [`test_node_vmodel`](test/host/test_node_vmodel.c): The power node's values without a screen (`firmware/node/main/screen/node_vmodel.c`), as the round faces read them: the model compiled with no drawing code.
- [`test_nui`](test/host/test_nui.c): The bench-style components of the touch nodes (`shared/dial/nui*.c`): the frames' safe shapes, the smallest target against the panel's 7.2mm, the list's whole rows and position bar, the strip's buttons with BACK first at the bottom left, the display node's palette, and the finger's gesture: a tap on the release on its target, no tap off it, a drag that taps nothing and scrolls nothing, the hold-repeat of 500ms and 150ms.
- [`test_on_clear`](test/host/test_on_clear.c): FAILSAFE CLEAR ahead of a supply's own ON (`on_clear.c`), on the real SUPPLY and RECEIVER screens under the router, for the four holds: SUPPLY's OUTPUT ON and PROG 5V ON, RECEIVER's servo supply and PROG 5V ON.
- [`test_openyge_file`](test/host/test_openyge_file.c): The settings file of programming for YGE ESCs: a table written as text reads back as the same table; every refusal code of the parser comes from the file that causes it; the size cap holds at its byte; a load never gives a draft the guard refuses.
- [`test_openyge_frame`](test/host/test_openyge_frame.c): The OpenYGE codec, fed the frames a real line produces: good ones, short ones, bit-flipped ones, and good ones sitting behind noise that looks like a sync byte.
- [`test_openyge_guard`](test/host/test_openyge_guard.c): The guard before the driver: every row of its table refuses on the path of a draft (`oy_guard_approve`) and on the path of a frame (`oy_guard_frame`), with the reason of that row.
- [`test_openyge_map`](test/host/test_openyge_map.c): The field map of OpenYGE ESCs (electronic speed controllers): access per index exactly as `docs/OpenYGE.md` section 5.3 states it, and every writable field at its minimum, its maximum and one past.
- [`test_openyge_params`](test/host/test_openyge_params.c): The parameter cache: one value arrives per telemetry frame, and the table is either whole or it is not the settings of the ESC (electronic speed controller).
- [`test_openyge_pio`](test/host/test_openyge_pio.c): The PIO (programmable `input/output`) program of programming for YGE ESCs, run on the host (`protocols/openyge/rp2350/oy_line.pio`), with the arithmetic that feeds it and reads it (`protocols/openyge/openyge_pio.c`).
- [`test_openyge_session`](test/host/test_openyge_session.c): The OpenYGE session up to a read: the boot wait, listening, takeover, table reads at the count limits, reply timeouts at 199ms and 201ms, tries on CRC errors and sequence mismatches, the sequence number and the clock across their wraps, and a legacy ESC (electronic speed controller) read only.
- [`test_openyge_session_write`](test/host/test_openyge_session_write.c): The OpenYGE session's writes: the read before, one write per changed index in rising order, the read after, and each way it ends: OK, CHANGED, `NOT_TAKEN`, PARTIAL, GUARD, a refusal before any frame, write replies at 399ms and 401ms, and an abort in every state.
- [`test_openyge_status`](test/host/test_openyge_status.c): The status byte, which carries two unrelated things in one octet and overloads one of them.
- [`test_order_target`](test/host/test_order_target.c): `order_target.h`: whether an order's target is another one when the check runs, and which of the SERVO screen's commands and which reading of the setting name one.
- [`test_out16`](test/host/test_out16.c): Protocol 4.41: 16 slots and 16 channels over the output pages and their _HI halves (`shared/link/include/link_pages_outputs.h`), the binding prepared and taken over both halves (`shared/outputs/out_stage.c`, `bind_link.c`), and a 4.40 end against a 4.41 one.
- [`test_out_copy`](test/host/test_out_copy.c): COPY S.BUS in the binding: a PWM pin that carries one channel of the S.BUS line.
- [`test_out_dshot`](test/host/test_out_dshot.c): The DShot pin driver (`protocols/dshot/rp2350/out_dshot.c`) against a fake of the pico-sdk calls it makes (`fake_pico_dshot/`): the level it leaves on the pad at every step, in both modes.
- [`test_out_render`](test/host/test_out_render.c): The output bank rendered onto pins (`shared/outputs/out_render.c`), over a fake of the `out_render_hw_*()` calls that writes every call into one log.
- [`test_out_store_run`](test/host/test_out_store_run.c): The output store's sequence as the IOmcu runs it (`out_store_run.h`): load, save, the passes that write it, and the erase of a spare sector, on a modelled flash of 8KiB.
- [`test_out_store_verify`](test/host/test_out_store_verify.c): The read-back of the output store (`out_store_verify.h`), on a modelled flash of 2 sectors with 8 slots that the store's own plan (`out_store_map.h`) and record (`out_store_rec.h`) run on: a good write, a record that reads back wrong, a sector that takes no program, one that does not erase, and the live record and the next save after a failure.
- [`test_outbind`](test/host/test_outbind.c): Binding a protocol to pins, and the OUTPUTS page that falls out of it.
- [`test_outbind_regs`](test/host/test_outbind_regs.c): A board as the registers of its link pages (`out_bind_regs.c`) at the edges a board's description can reach: a holder the page has no code for, a board without pads or a shape, and more of either than the page holds.
- [`test_outbind_take`](test/host/test_outbind_take.c): Moving one pin from the protocol that holds it to another (`shared/outputs/out_bind_take.c`).
- [`test_outputs`](test/host/test_outputs.c): The output intermediary: one set of rules for every output.
- [`test_outputs_fed`](test/host/test_outputs_fed.c): The bank's two masks for a receiver's pass-through (`outputs.h`): the channels a receiver feeds, which take no command from any other writer, and the channels muted, which carry no pulse and rest while the arm stays as it is.
- [`test_outputs_hw`](test/host/test_outputs_hw.c): The age of an ESC's last reading, as the IOmcu's output layer (`firmware/iomcu/src/outputs_hw.c`) reports it, across the wrap of the 32-bit millisecond clock at 2^32ms (49.7 days).
- [`test_outputs_hw_ports`](test/host/test_outputs_hw_ports.c): The programming ports in the IOmcu's output layer (`firmware/iomcu/src/outputs_hw.c`): a SERVO PWM port bound to the PWM generator, a NONE port parked (protocol 4.26), a DSHOT port bound to a DShot state machine (4.28).
- [`test_outputs_layout`](test/host/test_outputs_layout.c): OUTPUTS at the 1024 x 600 sizes: every control a finger tall and acting to its edges, nothing drawn under the alert band in English or German at the longest texts, the fullest list and the empty binding.
- [`test_outputs_node`](test/host/test_outputs_node.c): OUTPUTS with two boards (`outputs_node.h`): the board switch shown only with a node ON, linked and answering, its counts and its taps in both views; the node's grid, a binding written to the node and never to the bench and the reverse, the refusals while ARMED, while a session holds the tunnel and while a write is on its way, a write lost or refused with nothing assumed bound, a reading taken only from a pass after the write, a board 3 node, held and reserved cells, the port tags, and the node going mid-visit.
- [`test_outputs_screen`](test/host/test_outputs_screen.c): The outputs screen: a protocol list that opens, and a pin grid that ticks.
- [`test_outputs_screen_carrier`](test/host/test_outputs_screen_carrier.c): OUTPUTS on a board that solders its pins, the rbmod carrier.
- [`test_outputs_screen_copy`](test/host/test_outputs_screen_copy.c): COPY S.BUS on the grid view: the entry is in the protocol list beside an S.BUS pin only, a tick opens the channel list, the cell names the channel it copies, a channel or REMOVE is written once, and a press off the list or the home tag closes it without a write.
- [`test_outputs_screen_draw`](test/host/test_outputs_screen_draw.c): The outputs screen's rendering, its read-back of the binding, a change of board, and the fit of its strings.
- [`test_outputs_screen_off`](test/host/test_outputs_screen_off.c): The outputs screen's overview and OFF: every bound pin named, a pick and back, and a binding that did not read.
- [`test_outputs_screen_port`](test/host/test_outputs_screen_port.c): The outputs screen's PROG PORT entries: one per port reported, the pin a port lights and the tester it sets.
- [`test_outputs_screen_rx`](test/host/test_outputs_screen_rx.c): OUTPUTS and the receiver: a tap on a servo's PWM pin in the overview opens the receiver list, a channel there maps the pin's bank channel, the cell says which channel, and a pin of a throttle keeps its old behaviour.
- [`test_outputs_view`](test/host/test_outputs_view.c): OUTPUTS as one screen: which view a board gets, the entry a TARGET row opens on and the opener the home tag returns to, the PROG PORT rows in the board view's column, LAST WRITE, UNBIND ALL PINS and the cat in a protocol's view and a PROG PORT's, in English and German.
- [`test_outstore`](test/host/test_outstore.c): Where a saved output binding goes in the IOmcu's flash.
- [`test_outstore_range`](test/host/test_outstore_range.c): Which flash ranges the IOmcu's update may erase and program: never a byte of the boot ROM's two boot slots below 0x2000, where the partition table lives, and never a byte of the output store.
- [`test_overlays`](test/host/test_overlays.c): The shared overlays and widgets on the 1024 x 600 panel: the faces of the keypad's and the keyboard's keys, the tabs' and the choice list's faces, the TARGET row's cells, the plot ring and the plot's time labels over its trace.
- [`test_page_console`](test/host/test_page_console.c): The bench console (`shared/outputs/page_console.c`) on a page table with a read-write page, a read-only page and the HITEC page of a `shared/outputs/hitec_port.c` whose driver hands back a set capture: the raw read and write, the refusals as the link gives them, the parsing of numbers and lines, the hitec conveniences down to the registers they stage, the report when a transaction ends, the output taken in whole lines or a long line in pieces with lines said from outside after it, and a console that does not hold the link's failsafe off.
- [`test_pair_ways`](test/host/test_pair_ways.c): The way out of a servo node error, held to what the bench accepts next: every error of the pair (`bench_pair.c`), taken as the panel's control task takes it (`error_sites_remote()`, `arming_stop()`), refuses ARM until STOP is pressed and then held for 2s.
- [`test_panel_i2c`](test/host/test_panel_i2c.c): The addresses taken on the panel board's I2C (Inter-Integrated Circuit) buses: the table's edges, the constant-expression form against the function for every byte, the board's own addresses inside it, and the addresses the I2C specification reserves (NXP UM10204, table 4), less the Hs-mode master codes 0x04 to 0x07, which the MT6701 knob's 0x06 sits in.
- [`test_pass_decode`](test/host/test_pass_decode.c): The pass-through's pulse decoder (`protocols/passthru/pass_decode.c`).
- [`test_pass_page`](test/host/test_pass_page.c): The PASS and `PASS_STAT` pages of the servo node's IOmcu (`shared/outputs/pass_page.c`, protocol 4.41).
- [`test_pass_page_rsn9`](test/host/test_pass_page_rsn9.c): The PASS and `PASS_STAT` pages on the servo node(9x) carrier (board 4, `shared/outputs/pass_page.c`, protocol 4.46): its channel order on the capture's pairs.
- [`test_pass_pio`](test/host/test_pass_pio.c): The pass-through's PIO (programmable `input/output`) programs, run on the host (`protocols/passthru/rp2350/pass.pio`).
- [`test_pass_ring`](test/host/test_pass_ring.c): The capture's ring reader (`protocols/passthru/pass_ring.c`).
- [`test_pass_stats`](test/host/test_pass_stats.c): The IOmcu main loop's pass times (`pass_stats.h`): the longest pass, the passes over 500us, the pass count and its five bins at each edge, the longest run of each section, the clear on a read, and the wrap of the 32-bit microsecond clock.
- [`test_pdmini`](test/host/test_pdmini.c): The PD mini's codec and driver, against a modelled module.
- [`test_pdmini_jobs`](test/host/test_pdmini_jobs.c): The PD mini driver's order of jobs in the corners `test_pdmini` leaves: an output switched off while its ON waits to be confirmed, a set point overtaken by an OFF, the argument for on seen only once or changed, answers that are cut short, too long or for a current the module does not take, and a driver without hardware.
- [`test_perf_watch`](test/host/test_perf_watch.c): The statistics behind the panel's console lines: the frame window, the table of lows and the line schedule (`perf_watch.h`).
- [`test_picker_cat`](test/host/test_picker_cat.c): The cat on OUTPUTS' board view: it covers nothing the screen draws or takes a press on, in every state the screen shows; a tap on it does nothing; the pick is random among the poses that fit and made once a visit; a row that grows into it hides it; a frame that repaints nothing draws nothing for it.
- [`test_picker_layout`](test/host/test_picker_layout.c): OUTPUTS' board view at the 1024 x 600 sizes: the keys are 50 x 56px and the board with both tiers of them ends above the alert band; the PINS table holds a protocol's 8 pins there; nothing is drawn under the alert band in English or German, with no pin bound, at the fullest tables, with the list open beside 4 ports and with no board to draw; the keys clear the tables on a board with no end margin; 4 PROG PORT entries take a second column of 48px rows; the built-in board's keys clear the head.
- [`test_picker_screen`](test/host/test_picker_screen.c): The pin picker: a board with a button on every pin an output may have.
- [`test_picker_screen_copy`](test/host/test_picker_screen_copy.c): COPY S.BUS on the board view: the entry is in the protocol list beside an S.BUS pin only, a tap on a pad opens the channel list, a row writes the channel once, the key's tag says COPY, and the Dial's list is the list's rows.
- [`test_picker_screen_hold`](test/host/test_picker_screen_hold.c): The pin picker's held pins and its OFF state: the programming ports' pins, clear buttons, a full bench, PPM, a reserved pin, and what every visit opens on.
- [`test_picker_screen_table`](test/host/test_picker_screen_table.c): The pin picker's tables and fit: the pins in use, the pins table, every state inside its canvas, the home tag and the reasons.
- [`test_picker_tags`](test/host/test_picker_tags.c): OUTPUTS' board view: the tag under a grey key's number that names what holds the pin (`picker_screen_pin_tag()`), where it is drawn and how the Dial names the key.
- [`test_pin_take`](test/host/test_pin_take.c): OUTPUTS' board view: a tap on a pin another protocol holds asks to move it, MOVE PIN writes the binding the move gives once, and everything else writes nothing; a pin the card does not ask about says why on the reason line.
- [`test_pin_take_grid`](test/host/test_pin_take_grid.c): OUTPUTS' grid view and the rbmod carrier: a tap on a cell another protocol holds asks on a card beside the cell, MOVE PIN writes once, and the carrier's slice rule refuses with its reason.
- [`test_pinlist`](test/host/test_pinlist.c): The pin name and the pin list formatter: how a pin is named, which pins the list names, where it cuts and what the "+N" counts.
- [`test_plane`](test/host/test_plane.c): The plane model (`shared/plane/plane.c`): every type with every combination of counts, the positions' order, sides and partners, what a position keeps through a change of counts, and every refusal.
- [`test_plane_art`](test/host/test_plane_art.c): The drawing of every type at every combination of its counts (`plane_art.h`): each position has a place, no two dots are closer than a tap target, no label lies on a dot or on another label, everything is inside the drawing and clear of the button in its corner, and every label and name fits in English and German.
- [`test_plane_batch`](test/host/test_plane_batch.c): A plane's batch, step by step (`plane_batch.h`): the order, every step's ways on, and random walks against what a person must never see: a servo driven without its step, a run that starts by itself, a GO on a servo that was not centered since its last STOP, FAIL or error.
- [`test_plane_batch_axis`](test/host/test_plane_batch_axis.c): The angle node's axis at each position of a batch, on the simulated plane of `plane_batch_run_rig.h` with hinges of any stand (`hinge_sim.h`): the axis found by the first move, a hinge too steep, a node askew, a V tail.
- [`test_plane_batch_edges`](test/host/test_plane_batch_edges.c): The steps of a batch and its file at their limits: a call in another step changes nothing, a port or a position there is not is refused, and a cell with one wrong value refuses the file at its line.
- [`test_plane_batch_end`](test/host/test_plane_batch_end.c): A batch of LIMIT RUN that finds an end near the center: the question at the panel over the plane's drawing (`shared/ui/servo_run/servo_end_ask.c`), the 5V of the ports while it stands, and the row of an end that was left as it is.
- [`test_plane_batch_fault_limit`](test/host/test_plane_batch_fault_limit.c): The faults of `plane_batch_fault_rig.h` in CENTER's row and in LIMIT RUN's phases.
- [`test_plane_batch_fault_rauto`](test/host/test_plane_batch_fault_rauto.c): The faults of `plane_batch_fault_rig.h` in RUDDER AUTO's phases.
- [`test_plane_batch_file`](test/host/test_plane_batch_file.c): A batch's file (`plane_batch_file.h`) and its two requests on the card (`plane_store.h`): every cell there and back, a damaged file refused whole, the card pulled at each call of a save.
- [`test_plane_batch_fine`](test/host/test_plane_batch_fine.c): FINE CENTER in a whole batch on a simulated plane (`plane_batch_run_rig.h`), by holds and taps on the PLANE screen.
- [`test_plane_batch_guard`](test/host/test_plane_batch_guard.c): A batch against what a person and the bench do beside the plain way, on the simulated plane (`plane_batch_run_rig.h`).
- [`test_plane_batch_hitec`](test/host/test_plane_batch_hitec.c): A batch of LIMIT RUN, SEARCH+PROG, over a classic Hitec servo, on the Hitec bench (`hitec_limit_panel_rig.h`) by the PLANE screen's own controls.
- [`test_plane_batch_node`](test/host/test_plane_batch_node.c): A whole batch of a plane on a servo node(9x) (`plane_batch_node_rig.h`): the node set up and given back by the holds alone.
- [`test_plane_batch_node_ask`](test/host/test_plane_batch_node_ask.c): LIMIT RUN's question on an end near the center, in a batch on an servo node(9x) that takes the panel's hold: the node's own modules (`node_core_far.h`) behind the panel's controller.
- [`test_plane_batch_node_fault`](test/host/test_plane_batch_node_fault.c): A batch on a servo node(9x) against what a person, the link, the node and the angle node do beside the plain way (`plane_batch_node_rig.h`).
- [`test_plane_batch_node_fine`](test/host/test_plane_batch_node_fine.c): FINE CENTER of a plane's batch on a servo node, by holds and taps on the PLANE screen: the panel's own model, its `rio` task's half and its Bluetooth side against the node's own modules (`node_core_far.h`).
- [`test_plane_batch_node_halt`](test/host/test_plane_batch_node_halt.c): A STOP at any moment of a plane's batch on a servo node(9x) that takes the panel's hold: the panel's own model against the node's own modules (`node_core_far.h`), the bench's one state and the ACCEPT ask between them.
- [`test_plane_batch_node_off`](test/host/test_plane_batch_node_off.c): An OFF pressed on the servo node's own screen at any moment of a plane's batch: in the run, in its set-up with an ON on its way, in the 2s hold and right before one. The panel's own model against the node's own modules (`node_core_far.h`), as `test_plane_batch_node_halt` does with STOP.
- [`test_plane_batch_pages`](test/host/test_plane_batch_pages.c): What stands on each page of a batch, in English and in German: the words, their colour, the buttons and what a tap on them does, on the bench and on a servo node (`plane_page_rig.h`).
- [`test_plane_batch_run`](test/host/test_plane_batch_run.c): Whole batches on a simulated plane (`plane_batch_run_rig.h`), from the RUNS page to the END, by holds and taps on the PLANE screen.
- [`test_plane_batch_runs`](test/host/test_plane_batch_runs.c): RUNS, the choice of a batch's run, in English and in German, and what a plane on a servo node adds to a batch's pages: the words, their colour, the buttons and what a tap on them does (`plane_page_rig.h`).
- [`test_plane_batch_silent`](test/host/test_plane_batch_silent.c): A batch whose angle source, an AS5600 switched on in SETUP, does not answer, on the simulated plane of `plane_batch_run_rig.h`.
- [`test_plane_batch_sum`](test/host/test_plane_batch_sum.c): SUMMARY of a batch on the PLANE screen (`plane_sum_int.h`), on the simulated plane of `plane_batch_run_rig.h`: the END opens on it, what a tap on it does, the figures of simulated runs, a batch read off the card after the plane changed, and a plane or a batch opened out of LOGS.
- [`test_plane_batch_ways`](test/host/test_plane_batch_ways.c): The ways of a batch beside the straight one, on the simulated plane of `plane_batch_run_rig.h`: a servo that is not there, the wrong one and the wrong surface, a maker nobody knows, a servo left out, the card pulled out, and the power gone at every step.
- [`test_plane_bench_pulse`](test/host/test_plane_bench_pulse.c): A batch on the bench's own programming port down to the pin: the PLANE screen over the panel's link and the IOmcu's renderer (`bench_port_glue.h`), on the simulated plane.
- [`test_plane_card`](test/host/test_plane_card.c): PLANE and the card under it (`plane_screen.h`, `plane_ctl.h`): the list page by page past empty folders, a list read anew under the finger, the card pulled out while a plane is edited, a full card, a file changed by another hand, one that does not read, answers that come late, and what a save leaves out.
- [`test_plane_edit_page`](test/host/test_plane_edit_page.c): EDIT PLANE of a saved plane (`plane_screen.h`): RENAME by the keyboard and DELETE by the card that asks, through the glass; the names refused, a bench that is ARMED or has an output on, changes that are not on the card, another card's plane of the same name, a card pulled out, and an answer that comes late.
- [`test_plane_file`](test/host/test_plane_file.c): The plane's file (`shared/plane/plane_file.c`): the paths, the text, the round trip over random planes, every refusal with its line, and changed files: every byte, every cut and random edits.
- [`test_plane_parts`](test/host/test_plane_parts.c): No two live controls of the batch's pages meet, in any state and in English and German: RUNS, every step of BATCH, and what covers them.
- [`test_plane_ports`](test/host/test_plane_ports.c): PLANE's list of ports (`plane_pop.c`): every name of a position whole in a node's two columns and in the bench's one, and the reason a port gives no pulse under the name.
- [`test_plane_run`](test/host/test_plane_run.c): The plane model (`shared/plane/plane.c`) and its runs: the results that end with their goals, which way up is, the supply, length and name a run takes, and the batch.
- [`test_plane_screen`](test/host/test_plane_screen.c): PLANE through the glass (`plane_screen.h`): from the hub's tile to a plane saved, its servos by scan, list and keyboard, the ports of the bench and of a node, the angles per group, the refusals of an id, a port and a value, a gesture lost, and the repeat of a label over the wrap of the millisecond clock.
- [`test_plane_stop_fingers`](test/host/test_plane_stop_fingers.c): PLANE's STOP RUN acts on the press, whatever other fingers hold: through the router, on the simulated plane (`plane_batch_run_rig.h`).
- [`test_plane_store`](test/host/test_plane_store.c): The planes on the card (`plane_store.h`): the list with a damaged file and an empty folder in it, a save's steps with a failure at each of them, a card pulled out at every call, a full and a write-protected card, names that differ in case only, a file changed by another hand, and the servo ids by serial.
- [`test_plane_store_move`](test/host/test_plane_store_move.c): A plane renamed and deleted on the card (`plane_store.h`): what goes along and what stays, the names refused, a full and a write-protected card, and for each call on the card one that fails and one at which the card is pulled out: the list then has the old plane or the new state, whole.
- [`test_plane_sum`](test/host/test_plane_sum.c): The summary of a batch (`plane_sum.h`): pairs, figures, differences and what keeps one back, the verdict of the tolerance, the counts and what comes next, and a plane that changed since.
- [`test_plane_sum_page`](test/host/test_plane_sum_page.c): What SUMMARY says (`plane_sum_draw.c`), read off the canvas: every word of a row, of the line under the rows and of a row's page, for batches made here and opened as LOGS opens them, off the card.
- [`test_png_enc`](test/host/test_png_enc.c): The PNG encoder: chunk order, sums, limits and the sink's refusal. It writes pictures for `check_png_enc.py`, which decodes them with Python's zlib and holds every pixel to the expected value.
- [`test_pnode_bind`](test/host/test_pnode_bind.c): SETUP > WIRELESS > POWER NODE from the glass to the link: SCAN FOR NODE and BOUND NODE tapped through the setlist's touch path, SEARCH's found list and its bind question (`wl_search.h`), the pane's queue, the panel's frame and `blec` glue (a model of `panel_pnode.c`'s order), the controller (`pnode_ctl.h`) and a node that answers at once (`wl_bind_rig.h`).
- [`test_pnode_cfg`](test/host/test_pnode_cfg.c): The power node's own settings on the panel (`node_cfg_link.h` through `pnode_ctl.h`) against the scripted host stack and node of `pnode_rig.h`: CONFIG, NAME, INA228 ADDRESS and the shunt's sync.
- [`test_pnode_ctl`](test/host/test_pnode_ctl.c): The panel's power node controller (`pnode_ctl.h`) against a scripted host stack and power node.
- [`test_pnode_meter`](test/host/test_pnode_meter.c): The power node's readings on the panel (`pnode_meter.h`).
- [`test_pnode_shunt`](test/host/test_pnode_shunt.c): The panel's SHUNT write to the power node (`pnode_ctl.h`) against the scripted host stack and node of `pnode_rig.h`.
- [`test_port_mail`](test/host/test_port_mail.c): The programming ports between the panel's control task and its UI task (`shared/ui/node_link/port_mail.c`).
- [`test_port_name`](test/host/test_port_name.c): The names of the bench's ports (`port_name.h`): connector and position on the rbmod carrier V1 and V2, the GPIO on a module, S1 to S9 on the servo node(9x)'s board, a port of J1 by its GPIO while the version is not known, and the 25 and 20 cells the PORT button and a READY card hold.
- [`test_port_ref`](test/host/test_port_ref.c): Port references (`port_ref.h`): the node ports S1 to S9 at their limits, `SET_SERVO_TARGET`'s values 0 to 13 both ways, each node port's GPIO on boards 3 and 4, the compact and full names in English and German at their field widths, the 25-cell PORT button line with local pins and node ports, and the setting's range.
- [`test_port_screens`](test/host/test_port_screens.c): The programming ports on the screens (protocol 4.26): the view the control task hands them (`shared/ui/outputs/port_view.c`), the OUTPUTS PROG PORT entry (`outputs_port_entry.c`) and the board view with a port picked (`picker_port.c`).
- [`test_ports_view`](test/host/test_ports_view.c): The rbmod carrier's ports as the bench case shows them (`ports_view.h`): the positions in wall order, what is lit, and nothing off the carrier.
- [`test_power_page`](test/host/test_power_page.c): The POWER page of the servo node's IOmcu (`shared/outputs/power_page.c`, protocol 4.41).
- [`test_ppm`](test/host/test_ppm.c): PPM frame layout.
- [`test_ppmin`](test/host/test_ppmin.c): PPM sum input decoder, fed edge streams that a generator in this file builds from channel widths, a frame length, a mark and a polarity.
- [`test_print_ctl`](test/host/test_print_ctl.c): The label printer's controller (`print_ctl.h`) on the scripted stack and printer of `print_rig.h`: a label from the request to DONE, with the GATT steps H0 settles (no descriptor discovery, the CCCD at 0x000F written and never read back, every write a write request of 16 or 128 bytes); a 23-character id with spaces and a 23-character DUT NAME through to the stream, decoded and compared with the layout's bitmap; the test label; a QUERY; a request during a job refused; an abort in SENDING; the linger's disconnect at 30s and a second label inside it on the same link; a scan that lists the printer by its address prefix with no service in its advertising; the frame task's requests.
- [`test_print_ctl_ends`](test/host/test_print_ctl_ends.c): The label printer's controller (`print_ctl.h`) on the scripted stack and printer of `print_rig.h`, each way a request ends without a label: every error of `print_err_t` reached, with its text in English and German; the printer gone (the connect unanswered for 10s, the connect refused for want of a radio link, and the link dropped in SENDING with a reconnect inside 5s that prints, one whose counter stays, and none); a second drop after the reconnect, in the counter check and in step 11, giving no verdict; a request that does not wait out a retry gap grown to 30s; an abort while connecting ending the connect; the MTU at 130 refused and 131 taken; the heap block refused; a device update running, and `print_ctl_busy()` for the update's refusal.
- [`test_print_ctl_scan`](test/host/test_print_ctl_scan.c): The label printer's scan (`print_ctl.h`, `PRINT_REQ_SCAN`) on the scripted stack of `print_rig.h`: the list holds only public addresses A4:93:40:xx:xx:xx, with their names and RSSI, never a device for the service it advertises, and no connect follows the scan; a random address binds nothing; the refusals while a job or a scan runs, while ARMED and while a device update runs, and the busy flag the update reads; a switch to ARMED stops the scan; a label stops it and prints; the wait for Bluetooth and its end at 10s; a lingering link ends before a scan, which then lists the bound printer, and a job's link is left; a bind of the bound address keeps the roll and labels left, another address clears them and State, also while a job runs, whose end leaves them clear; the frame task's ask.
- [`test_print_ctl_spec`](test/host/test_print_ctl_spec.c): The label printer's controller (`print_ctl.h`) driven by its printer file: the built-in T50M Pro file, its profile and its scan match, each value the controller takes from a file at its ends (the least MTU, the roll limits, the heap block's cap, a stream without compression, the dictionary in the stream's header), `print_ctl_driver()`'s refusals, `print_ctl_no_driver()` ending every request with NO PRINTER FILE, a request waiting for the driver on its way (`print_ctl_drv_wait()`), and the roll a file of `roll source fixed` takes from `print_ctl_roll()`, whose new pick drops the roll read.
- [`test_prn_ble`](test/host/test_prn_ble.c): A printer file's Bluetooth LE side (`shared/ui/label/prn_ble.c`): the profile a parsed file asks for, and the scan over several files.
- [`test_prn_bundle`](test/host/test_prn_bundle.c): The printer files' release bundle (`shared/prnfiles`): the strict read, every refusal with its code and line, the signature gate, the version rules of the card write, and `<id>.NEW` before the rename.
- [`test_prn_fuzz`](test/host/test_prn_fuzz.c): Random printer files and random printers for the printer engine, with what a caller relies on checked on every case.
- [`test_prn_image`](test/host/test_prn_image.c): The engine's image stream with the T50M Pro file against the station's captures (`test/host/fixtures/supvan`, H0) and against `protocols/supvan`.
- [`test_prn_index`](test/host/test_prn_index.c): The printer files' index (`shared/ui/label/prn_index.c`, `prn_index_build.c`): card files and built-in files listed with their facts or their refusal, the 16-file limit, which file drives an id (PLAN section 3.5, row by row), the order of precedence of a scan, its match and the bound printer's best file.
- [`test_prn_job`](test/host/test_prn_job.c): The engine's job on what the T50M Pro file does not use, with the suites' printer files (`fixtures/printers`): writes without response, a step done on its write, a wait step, a delay, a poll on two conditions with a saved variable, a check, row frames, a notify joiner; a length joiner with a tail and a checksum, chunks without pad, a relink to a step and to the verdict, the verdicts "done" and "result"; the abort range; the start's refusals; a value too large for its encoding; the 120s limit.
- [`test_prn_job_vs_sv`](test/host/test_prn_job_vs_sv.c): Byte identity, layer 3: `protocols/supvan`'s `sv_job` and the engine with `protocols/printers/supvan-t50m-pro.prn`, each against its own simulated printer (`sv_sim.h`), through every scenario of `test_supvan_job.c` and `test_supvan_job_ends.c`. Each scenario runs twice, once per job; the run fails on the first write whose time, bytes, length or kind differ, and on any state the scenario looks at (the step, the end, relinked, counted) that differs.
- [`test_prn_parse`](test/host/test_prn_parse.c): The printer file reader: the T50M Pro file and the suites' fixtures read as written; each refusal E01 to E30 with its line, made by one change of the T50M Pro file; CRLF line ends; the limits of 8,192B, 120B a line and 256 lines on both sides; a refused file leaves the spec zeroed; `prn_spec_check()` on damaged specs; the advertisement match and its score.
- [`test_prn_s001`](test/host/test_prn_s001.c): The ORGSTA S001 file (`protocols/printers/orgsta-s001.prn`) on the engine, against a fake S001 that follows the station's decode of 2026-12-02: 7 credits at the connect, one back after each write, status 0x10 answered by FF, an open cover silent with the next write refused (ATT error 0x0E).
- [`test_prn_tmpl`](test/host/test_prn_tmpl.c): The engine's templates: every checksum kind against its reference value over "123456789"; ranges at both ends of a frame, negative offsets, a range one byte past the frame; lengths; values at the top of each encoding and one past it; the frame's room; the pad.
- [`test_prog5v_box`](test/host/test_prog5v_box.c): The PROG 5V box (`shared/ui/supply/prog5v_box.c`): the programming ports' own 5V on the rbmod carrier, GPIO 21.
- [`test_prog5v_input`](test/host/test_prog5v_input.c): The rbmod carrier's input supply as the PD mini reads it (`prog5v_box_input_low_mv()`): M7 makes the programming ports' 5V from the +15V net, and an input under 13.5V leaves it short of 5V.
- [`test_prog5v_input_hitec`](test/host/test_prog5v_input_hitec.c): The Hitec programmer's CONNECT on the rbmod carrier with its input supply low (`prog5v_box_input_low_mv()`): refused with the input named and the session left in PWM, at 5.1V; taken at 15.0V.
- [`test_prog5v_leave`](test/host/test_prog5v_leave.c): The ports' 5V of the rbmod carrier over the servo programmer's power cycles (`prog5v_box.c`, `servo_screen.c`, `kst_port.c`, `prog_supply.c`): the 5V SERVO or a KST session switched on goes off when SERVO is left, after a session and at each step of its cycle, and does not come on again; a STOP in the cycle; two tools one after the other.
- [`test_prog5v_leave_hitec`](test/host/test_prog5v_leave_hitec.c): The ports' 5V of the rbmod carrier over the Hitec programmer's power cycles, both series (`prog5v_box.c`, `hitec_panel_touch.c`, `hitec_port.c`): SERVO left at any time of a CONNECT or a LEAVE ends with the 5V off once the port is let go, and a 5V that is off at the leave does not come on again.
- [`test_prog5v_lost`](test/host/test_prog5v_lost.c): The PROG 5V watch (`prog5v_lost.h`).
- [`test_prog5v_servo`](test/host/test_prog5v_servo.c): The ports' 5V on SERVO, which shows no PROG 5V box: KST's supply row switches it off or names the lock; the ON RUDDER AUTO's ARM + START asks (`prog5v_box_ask_on()`) is SERVO's until SERVO is left; the hub names it and its reading in its footer. The box's hold, lock, slide and stop are SUPPLY's (`test_prog5v_supply`, `test_prog5v_box`); ARM's 5V across SERVO's screens is `test_servo_drive_ready`'s.
- [`test_prog5v_supply`](test/host/test_prog5v_supply.c): The PROG 5V box on SUPPLY's LIVE task: drawn in the output card's head, its hold, its lock, a stop, a port taking the 5V and leaving the screen.
- [`test_prog5v_wire`](test/host/test_prog5v_wire.c): The PROG 5V watch as the panel's control task drives it (`firmware/panel/main/panel_sense.c`, `prog5v_publish_reading()`): the rbmod carrier's `PROG_SUPPLY` page as read (`prog_supply_link.h`), `SENSE_WIN_A` with 0x40 CH3 (channel 2) watching the ports' 5V (`sense_win_link.h`), the watch (`prog5v_lost.h`), and its trip acted on through `error_sites_stop()` as `bench_error_stop()` acts on it.
- [`test_prog_choice`](test/host/test_prog_choice.c): The programming port chosen on the rbmod carrier (`prog_choice.h`, protocol 4.48), and the OUTPUTS PROG PORT entry that offers it.
- [`test_prog_hold`](test/host/test_prog_hold.c): What the programmers hold (`prog_hold.c`): the ARM refusal and the band's SAFE chip read one table, so every programmer that keeps the bench from arming shows on the band, an ESC wire session included.
- [`test_prog_link`](test/host/test_prog_link.c): The panel's side of the programming ports' page: what is read, what is wanted and the one write between them.
- [`test_prog_link_ask`](test/host/test_prog_link_ask.c): The panel's side of the PROG page: a port's PIN and FUNC written on the operator's ask (`shared/bench/prog_link.c`, protocol 4.26).
- [`test_prog_node`](test/host/test_prog_node.c): The KST and HITEC screens on a servo node port (`shared/ui/node_link/prog_node.c`) and their READY card (`servo_prog_ready.c`): the port's name in English and German, every reason CONNECT is refused, the ask before a session at another voltage switches the node's other ports off, and the card's PORT and supply rows with the supply row's OFF reaching the SERVO NODE screen's request queue.
- [`test_prog_port`](test/host/test_prog_port.c): The programming ports and the PROG link page (`shared/outputs/prog_port.c`).
- [`test_prog_port_fn`](test/host/test_prog_port_fn.c): The programming ports' functions (`shared/outputs/prog_port.c`, protocol 4.26 and 4.28): FUNC per port, SERVO PWM, NONE, DSHOT150, DSHOT300 or DSHOT600.
- [`test_prog_rail`](test/host/test_prog_rail.c): Programming on the servo node's common rail (`shared/outputs/prog_rail.c` over `power_page.c` and the SUPPLY page), with the port switches (FITTED 0x1FF) and without them (FITTED 0).
- [`test_prog_rail_bits`](test/host/test_prog_rail_bits.c): POWER's `PORT_SET` and `PORT_CLR` on board 3 (`prog_rail_page_write()`, `shared/outputs/prog_rail.c`) over the `prog_rail` bench: each new bit judged as a `PORT_WANT` write of the page as it reads with the bits added, the whole write taken or refused; a clear always taken, a session's claimed bit cleared as the panel's OFF, a port held on for a write held as for any OFF; RAIL 0 still switching every port off.
- [`test_prog_rail_esc`](test/host/test_prog_rail_esc.c): An ESC wire session on board 3's common rail: the `ESC_WIRE` page of `shared/outputs/esc_port.c` on the simulated ESC of `ew_sim.h`, its supply the PD mini through the target's port switch (`prog_rail.h`), as `firmware/iomcu/src/iomcu_esc.c` and `iomcu_rsn.c` hook it there (`rsn_prog_view()`, `rsn_prog_set()`, `rsn_prog_tell()`, `rsn_pass()`).
- [`test_prog_rail_hitec`](test/host/test_prog_rail_hitec.c): A Hitec session on the servo node's common rail: the HITEC page of `shared/outputs/hitec_port.c` against the servo of `hitec_sim.h`, whose supply is the PD mini through the session's port switch (`prog_rail.h`), with the port switches (FITTED 0x1FF) and without them (FITTED 0).
- [`test_prog_rail_kst`](test/host/test_prog_rail_kst.c): A KST session on the servo node's common rail: the port of `shared/outputs/kst_port.c` against the simulated servo of `kst_sim.h`, whose supply is the PD mini through the session's port switch (`prog_rail.h`), with the port switches (FITTED 0x1FF) and without them (FITTED 0).
- [`test_prog_rail_off`](test/host/test_prog_rail_off.c): Every OFF that stands ends a session's pending ON on the servo node's common rail (`shared/outputs/prog_rail.c` over `power_page.c` and the SUPPLY page), with the port switches (FITTED 0x1FF) and without them (FITTED 0).
- [`test_prog_rail_pass`](test/host/test_prog_rail_pass.c): The pass-through beside a programming session on the servo node's common rail: the PASS page (`shared/outputs/pass_page.c`) and the rail (`prog_rail.c`) wired as `firmware/iomcu/src/iomcu_rsn.c` and `iomcu_pass.c` wire them.
- [`test_prog_rail_yge`](test/host/test_prog_rail_yge.c): A YGE session on board 3's common rail: the `YGE_PROG` page of `shared/outputs/yge_port.c` on the simulated ESC of `oy_sim.h`, its supply the PD mini through the port's switch (`prog_rail.h`), as `firmware/iomcu/src/iomcu_yge.c` and `iomcu_rsn.c` hook it there (`rsn_prog_view()`, `rsn_prog_set()`, `rsn_prog_tell()`, `rsn_pass()`).
- [`test_prog_registry`](test/host/test_prog_registry.c): The registry of programmers (`prog_registry.h`): the table as it ships, its checks, a row's state and reason, the list rules and the view, the rules exercised on fake tables.
- [`test_prog_star`](test/host/test_prog_star.c): A changed value of ESC STICK, of the ESC signal wire session and of the YGE bus has the cyan star before it (`UI_STAR`). Every value a profile or a map names is measured with its star: it stands as whole as without the star, in both languages.
- [`test_prog_supply`](test/host/test_prog_supply.c): The `PROG_SUPPLY` page: the programming ports' own supply on a board that switches one with a pin (`shared/outputs/prog_supply.c`, protocol 4.32).
- [`test_prog_supply_link`](test/host/test_prog_supply_link.c): The panel's end of the `PROG_SUPPLY` page (`shared/bench/prog_supply_link.c`, link 4.32).
- [`test_qmi8658`](test/host/test_qmi8658.c): The QMI8658's register codec and accelerometer FIFO parse (`shared/sense/qmi8658.c`), against the register map of the datasheet (QST QMI8658C Rev 0.9: Table 22 register map, Table 26 `CTRL2/CTRL5/` CTRL7, Table 35 FIFO registers, Section 8.1 FIFO byte order, Table 7 sensitivity, Table 21 temperature; QMI8658A Rev A Section 8.4: the FIFO count in words of 2 bytes).
- [`test_rail_bind`](test/host/test_rail_bind.c): Binding writes beside a programming session on the servo node's common rail (`shared/outputs/rail_bind.c`, `pass_page.c`), wired as `firmware/iomcu/src/iomcu_pages.c` and `iomcu_pass.c` wire them: the lock is `rail_bind_lock()` of the POWER page, whether a session is open and the session's output, taken at each write; an OUTPUTS write is judged by `rail_bind_slots()` of the pages before and after it, a PROG write by `rail_bind_prog()` of the ports before and after it (`prog_port_revert()` on a refusal), a PASS write by `pass_ctx_t`.locked.
- [`test_rbmod_order`](test/host/test_rbmod_order.c): The rbmod carrier's binding, watches and port settings kept by an image before link 4.48 survive the update on the same pins (`rbmod_order.h`).
- [`test_rcnode`](test/host/test_rcnode.c): The sensor nodes' protocol (`protocols/rcnode`).
- [`test_rcnode_ang`](test/host/test_rcnode_ang.c): The angle node's packets (`protocols/rcnode`): `RCNODE_T_ANG`, the ZERO write, the ANGLE role's writes, its advertising and the 1.85 board.
- [`test_rcnode_cfg`](test/host/test_rcnode_cfg.c): The node's own settings in the sensor nodes' protocol (`protocols/rcnode/rcnode_cfg.c`, the CONFIG packet and the NAME, I228 and CONFIG writes in `rcnode.c`, the named scan response in `rcnode_adv.c`).
- [`test_rcnode_golden`](test/host/test_rcnode_golden.c): The sensor nodes' wire bytes, frozen (`protocols/rcnode`).
- [`test_rcnode_srv`](test/host/test_rcnode_srv.c): The servo node's packets (`protocols/rcnode`): `RCNODE_T_SRV` and `RCNODE_T_SRV_PW`, the central's KEEPALIVE, STOP, ARM, SAFE, `SRV_PWREP` and `SRV_POWER` writes, and which role takes them.
- [`test_rcnode_sub`](test/host/test_rcnode_sub.c): The servo node's throttle and page subscriptions on the air (`protocols/rcnode/rcnode_sub.c`): `RCNODE_OP_SRV_THR`, `RCNODE_OP_SRV_SUB` and `RCNODE_T_SRV_PAGE`.
- [`test_rcnode_tun`](test/host/test_rcnode_tun.c): The servo node's page tunnel on the air (`protocols/rcnode/rcnode_tun.c`): `RCNODE_OP_SRV_TUN` and `RCNODE_T_SRV_TANS`.
- [`test_ready_sign`](test/host/test_ready_sign.c): The signs of a READY card's rows (`ready_sign.c`): the state each stands for, its colours, and its shape, which alone tells it from the others.
- [`test_repaint_parts`](test/host/test_repaint_parts.c): Screens that repaint a part of themselves for what changed on it.
- [`test_report_lines`](test/host/test_report_lines.c): The lines of the IOmcu's 3s console report (`report_lines.h`).
- [`test_report_steps`](test/host/test_report_steps.c): The IOmcu's 3s console report, one line per pass (`report_steps.h`), over a transport and a snapshot source this suite controls: a host that is there or not, a room that is set per pass, and counts of every snapshot and every line.
- [`test_reset_cause`](test/host/test_reset_cause.c): Why the IOmcu last started: one case per pattern of POWMAN `CHIP_RESET`, WATCHDOG REASON, the boot ROM's boot word and WATCHDOG `SCRATCH2/3`, and the text the console prints.
- [`test_rio`](test/host/test_rio.c): The remote IOmcu context (`shared/ui/node_link/rio.c`): the snapshot of the servo node's IOmcu through the page tunnel, requests in session and snapshot mode, which ends count as errors, and the link's end.
- [`test_rio_bind`](test/host/test_rio_bind.c): OUTPUTS' binding written to the servo node's IOmcu through the remote IOmcu context (`shared/ui/node_link/rio_bind.c`): the staged pages and their commit without a SERVO write, the cause read after a refusal, the tunnel ending mid-write as an error with nothing assumed, and every gate that sends nothing.
- [`test_rio_esc`](test/host/test_rio_esc.c): ESC wire programming on a servo node port (`shared/ui/node_link/rio_esc.c`) end to end: the node half over the remote IOmcu context and its tunnel model (`rio_esc_rig.h`), the node IOmcu's `ESC_WIRE` and `ESC_DATA` pages (`shared/outputs/esc_port.c`) and the simulated ESC of `ew_sim.h`.
- [`test_rio_esc_yge`](test/host/test_rio_esc_yge.c): YGE programming on a servo node port (`shared/ui/node_link/rio_esc.c`) end to end: the node half over the remote IOmcu context and its tunnel model (`rio_esc_rig.h`), the node IOmcu's `YGE_PROG` and `YGE_DATA` pages (`shared/outputs/yge_port.c`) and the simulated ESC of `oy_sim.h`.
- [`test_rio_prog`](test/host/test_rio_prog.c): The KST programmer on a servo node port (`shared/ui/node_link/rio_prog.c`) end to end: the node half over the remote IOmcu context and its tunnel model (`rio_prog_rig.h`), the node IOmcu's KST page (`shared/outputs/kst_port.c`) and the simulated servo of `kst_sim.h`.
- [`test_rio_prog_hitec`](test/host/test_rio_prog_hitec.c): The HITEC programmer on a servo node port (`shared/ui/node_link/rio_prog.c`) end to end: the node half over the remote IOmcu context and its tunnel model (`rio_prog_rig.h`), the node IOmcu's HITEC page (`shared/outputs/hitec_port.c`) and the servo model of `hitec_sim.h`.
- [`test_rio_pulse`](test/host/test_rio_pulse.c): The run's pulse on a programming port of the node's IOmcu (`shared/ui/node_link/rio_pulse.c`) against the IOmcu's own rules (`node_iomcu_rig.h`): the set-up, the commands and their period, the errors at their boundary, and the bit taken off after; and OUTPUTS' port jobs (`rio_bind.c`), refused, lost and with the bit still on.
- [`test_rnode_ctl`](test/host/test_rnode_ctl.c): The panel's rcnode central (`rnode_ctl.h`) under a third handler, the probe, which is neither the power node's nor the balance node's: a role runs on the core with its hooks alone.
- [`test_rpbb_ads`](test/host/test_rpbb_ads.c): The ADS131M08 frame codec (`firmware/rpbb/core/rpbb_ads.c`).
- [`test_rpbb_ctl`](test/host/test_rpbb_ctl.c): The core 1 control tick of both rpbb converters (`firmware/rpbb/core/rpbb_ctl.c`), without a plant.
- [`test_rpbb_dis`](test/host/test_rpbb_dis.c): Output discharge of one rpbb converter (`firmware/rpbb/core/rpbb_dis.c`), on a capacitor and clamp model.
- [`test_rpbb_e2e`](test/host/test_rpbb_e2e.c): Both rpbb converters end to end on the host: a host's I2C bytes through the TPS55285 adapters and register models, core 0's supervision (`rpbb_sup.c`), core 1's control tick (`rpbb_ctl.c`) and two plant simulators (`rpbb_plant.c`).
- [`test_rpbb_fault`](test/host/test_rpbb_fault.c): The rpbb fault policy (`firmware/rpbb/core/rpbb_fault.c`).
- [`test_rpbb_hwseq`](test/host/test_rpbb_hwseq.c): DMA ring arithmetic of the rpbb hardware layer (`firmware/rpbb/core/rpbb_hwseq.c`).
- [`test_rpbb_limits`](test/host/test_rpbb_limits.c): Limit DAC levels of the rpbb board (`firmware/rpbb/core/rpbb_limits.c`).
- [`test_rpbb_loop`](test/host/test_rpbb_loop.c): The rpbb control loops (`firmware/rpbb/core/rpbb_loop.c`).
- [`test_rpbb_map`](test/host/test_rpbb_map.c): The TPS55285 register image as rpbb targets (`firmware/rpbb/core/rpbb_map.c`).
- [`test_rpbb_mod`](test/host/test_rpbb_mod.c): The rpbb modulator (`firmware/rpbb/core/rpbb_mod.c`).
- [`test_rpbb_outsw`](test/host/test_rpbb_outsw.c): Output disconnect and leg enable sequence, heartbeat line (`firmware/rpbb/core/rpbb_outsw.c`).
- [`test_rpbb_pins`](test/host/test_rpbb_pins.c): The rpbb GPIO map (`firmware/rpbb/include/rpbb_pins.h`).
- [`test_rpbb_plant`](test/host/test_rpbb_plant.c): The rpbb control core closed around the plant simulator (`test/host/rpbb_plant.c`): one converter with its output LC filter.
- [`test_rpbb_scale`](test/host/test_rpbb_scale.c): Measurement scaling of the rpbb board (`firmware/rpbb/core/rpbb_scale.c`).
- [`test_rpbb_setpoint`](test/host/test_rpbb_setpoint.c): The rpbb setpoint generator (`firmware/rpbb/core/rpbb_setpoint.c`).
- [`test_rpbb_sup`](test/host/test_rpbb_sup.c): Core 0's supervision of both rpbb converters (`firmware/rpbb/core/rpbb_sup.c`), without core 1.
- [`test_rsn9_crit`](test/host/test_rsn9_crit.c): Each port's INA3221 critical limit on the servo node(9x) servo rail (`rsn9_rail_set_crit()`, `shared/rsn9/rsn9_rail.c`) against the board model (`rsn9_fake.h`): the range and its default, the write to the part while the rail runs and at the next start otherwise, and the cut a limit under the port's current makes, named by its port.
- [`test_rsn9_glue`](test/host/test_rsn9_glue.c): Board 4's glue (`shared/rsn9/rsn9_glue.c`): the decisions the IOmcu's servo node(9x) image takes around its POWER page, rail controller and programming sessions, on the board model of `rsn9_fake.h` with board 4's roles.
- [`test_rsn9_kv`](test/host/test_rsn9_kv.c): The servo node(9x)'s status line (`shared/rsn9/rsn9_kv.c`): the line a program reads from the release image every 500ms and from the console's `rsn9 status kv`.
- [`test_rsn9_parts`](test/host/test_rsn9_parts.c): The servo node(9x) rail's part drivers (`shared/rsn9/rsn9_parts.c`): the TPS55285 REF clamp and read-back of F13, the HUSB238 contract, the `IOUT_LIMIT` of F11, the FPWM rule of F6 and the INA3221 Critical limits.
- [`test_rsn9_portbits`](test/host/test_rsn9_portbits.c): POWER's `PORT_SET` and `PORT_CLR` on board 4 (`rsn9_glue_page_wr()`, `shared/rsn9/rsn9_glue.c`) on the board model: a set judged by the glue's own rules for a new `PORT_WANT` bit (a port the check found no switch on, a BEC, the heartbeat, a throttle) and taken or refused as a whole; a clear always taken, a session's claimed bit cleared as the panel's OFF, held for a running write; RAIL 0 still switching every port off.
- [`test_rsn9_power`](test/host/test_rsn9_power.c): Board 4's POWER registers beside the servo node(9x) rail controller (`shared/rsn9/rsn9_power.c`): registers 6 to 12, FITTED, the refusal of RAIL 1, the trip and the F8 heartbeat pause request.
- [`test_rsn9_prog`](test/host/test_rsn9_prog.c): Programming on board 4's servo rail (`shared/rsn9/rsn9_prog.c` over `prog_rail.c`, `power_page.c` and the SUPPLY page), against the servo node(9x) rail controller (`rsn9_rail.c`) on the board model of `rsn9_fake.h`.
- [`test_rsn9_prog_esc`](test/host/test_rsn9_prog_esc.c): An ESC wire session on board 4's servo rail: the `ESC_WIRE` page of `shared/outputs/esc_port.c` on the simulated ESC of `ew_sim.h`, its supply the servo node(9x) rail controller through the target's port switch (`rsn9_prog.h`), as `firmware/iomcu/src/iomcu_esc.c` hooks it there (`rsn_prog_view()`, `rsn_prog_set()`).
- [`test_rsn9_prog_off`](test/host/test_rsn9_prog_off.c): What refuses a session's ON on board 4's servo rail (`shared/rsn9/rsn9_prog.c`): the panel's OFF alone, which the port's view says with `off_asked`, or anything at fault beside it.
- [`test_rsn9_prog_yge`](test/host/test_rsn9_prog_yge.c): A YGE session on board 4's servo rail: the `YGE_PROG` page of `shared/outputs/yge_port.c` on the simulated ESC of `oy_sim.h`, its supply the servo node(9x) rail controller through the port's switch (`rsn9_prog.h`), as `firmware/iomcu/src/iomcu_yge.c` hooks it there (`rsn_prog_view()`, `rsn_prog_set()`).
- [`test_rsn9_rail`](test/host/test_rsn9_rail.c): The servo node(9x) servo rail state machine (`shared/rsn9/rsn9_rail.c`) against a model of the board (`rsn9_fake.h`): the rules F1, F6 to F9, F11 and F13 of the servo node(9x) integration notes 10.1.
- [`test_rsn9_rail_test`](test/host/test_rsn9_rail_test.c): The servo node(9x) rail controller's console test runs (`rsn9_rail_test()` in `shared/rsn9/rsn9_rail.c`) against the board model (`rsn9_fake.h`): each test alone with its measured times, a run that fails, an OFF or an ON while one runs, and what a cancelled or repeated run leaves behind.
- [`test_rsn_pio`](test/host/test_rsn_pio.c): The servo node's PIO block placement (`shared/outputs/rsn_pio.c`) against a model of the RP2350's 3 blocks of 4 state machines and 32 words, searched as pico-sdk 2.3.0 and `out_dshot.c`'s `claim_pair()` search them: PIO2 down to PIO0, the lowest free state machine (a free adjacent pair n, n + 1 modulo 4 for bidirectional DShot), room for the program.
- [`test_rsn_throttle`](test/host/test_rsn_throttle.c): Throttle outputs on the servo node's pins (board 3, PLAN 2.8): the IOmcu's output layer (`firmware/iomcu/src/outputs_hw.c`) over fake pin drivers that keep every pin's state, run by a model of the main loop's safety steps (`safety_gate_step()`, `outputs_off()`, `outputs_arm_roles()`, `outputs_step()`, `outputs_hw_service()`) on a 1ms clock; the SENSE page with board 3's fixed map; the sensor schedule with board 3's parts.
- [`test_rudder_flap_view`](test/host/test_rudder_flap_view.c): RUDDER's side view of the surface on the SERVO screen: the flap at the deflection DEFLECTION shows, after ZERO and REVERSE; no live flap without a reading; an angle past ±90° drawn at ±90°; the MAX of each side; AUTO's targets in AUTO's view alone; the light theme's colours; and the view's place beside the state lines.
- [`test_rudder_layout`](test/host/test_rudder_layout.c): RUDDER's card at the 1024 x 600 sizes: every control a finger tall, inside the card and the guide's live half, above the alert band and apart from the others; the strip's five tabs left of the output card; the card's ink above the alert band in English and German, SAFE and ARMED.
- [`test_rx_auto_pass`](test/host/test_rx_auto_pass.c): AUTO while the receiver pass-through holds the line (`rx_auto_pass_on()`): the search stands still on its find, or ends when the pass-through runs on another bus or port.
- [`test_rx_cancel`](test/host/test_rx_cancel.c): The RECEIVER screen's cancellation watermark (`rx_cancel.h`): it only grows, it is raised to the newest stamp posted by every end, and an ARM at or below it is cancelled wherever it waits.
- [`test_rx_frames`](test/host/test_rx_frames.c): The IOmcu's one decoder of the receiver line (`rx_frames.c`) and its two takers: each byte is decoded once however many take the frames; a loss and a byte with an error drop the frame in progress for each taker; a taker that joins a running SUMD decoder leaves its counters going and gets the first frame whose bytes all came after it asked, neither earlier nor later than a decoder started at its ask gives it; S.BUS and PPM start fresh at every ask; a new session of the line starts the decoder afresh.
- [`test_rx_frames_page`](test/host/test_rx_frames_page.c): `RX_FRAME` and `RX_FRAW` (0x4E, 0x4F, link 4.59): the newest frame of a SUMD or CRSF line decoded on the IOmcu.
- [`test_rx_link`](test/host/test_rx_link.c): The receiver bus from the byte stream to the screen's feed: S.BUS frames become the characters of the IOmcu's line (events with their 1us stamps), go through `rx_port.c` (the page, its bursts, records and blocks), through a link exchange to `rx_link.c` and the S.BUS decoder behind `rxbus.h`, and come out as the feed the RECEIVER screen draws.
- [`test_rx_link_auto`](test/host/test_rx_link_auto.c): AUTO from a byte stream to the screen's feed.
- [`test_rx_link_buses`](test/host/test_rx_link_buses.c): The receiver buses other than S.BUS from the byte stream to the screen's feed: each bus's frames become the characters of the IOmcu's line (events with their 1us stamps at the bus's character time), go through `rx_port.c`, a link exchange, `rx_link.c` and the bus's decoder, and come out as the feed the RECEIVER screen draws.
- [`test_rx_link_frames`](test/host/test_rx_link_frames.c): The panel's end of the frames the IOmcu decodes (`rx_link.c`, `rx_frame_link.c`) against the IOmcu's page (`rx_port.c`, `rx_frames.c`, `rx_frame_page.c`): CRSF at 150Hz to 1000Hz and SUMD with 16 and 32 channels run for 10s with the panel's pass at 18ms and at 25ms, every frame counted, the newest one shown, no error counted, and the CAN frames under a share of the bus.
- [`test_rx_link_ppm`](test/host/test_rx_link_ppm.c): The panel's end of `RX_CTL` on bus 7, the PPM (pulse-position modulation) sum signal (`LINK_RX_BUS_PPM`, since 4.57), against the IOmcu's page (`rx_port.c`) behind the rig of `rx_link_rig.h`.
- [`test_rx_link_rate`](test/host/test_rx_link_rate.c): The rates the receiver line carries whole: frames of S.BUS, SUMD and PPM at their shortest periods go through the page's blocks (`rx_port.c`, `rxu_block.c`) and the panel's drain (`rx_link.c`) for 10s of the rig's clock, with the panel's pass at 18ms and 25ms, and every frame sent comes out of the decoder with no record dropped.
- [`test_rx_link_script`](test/host/test_rx_link_script.c): The receiver link module (`rx_link.h`) against a scripted IOmcu page: what it does with page states and answers the real page does not reach in the other suites.
- [`test_rx_link_split`](test/host/test_rx_link_split.c): A frame that the IOmcu carries in two records comes out whole, whatever idle there is between its bytes.
- [`test_rx_pass`](test/host/test_rx_pass.c): The pass-through of a bus receiver to the PWM outputs (`shared/outputs/rx_pass.c`): a receiver's pulse as the command at the limits of its range, the endpoints, reverse and fan-out; the states WAIT, LIVE, HOLD, FAILSAFE and SILENT and the way back from each, with the silence timeout at its edges across the 32-bit clock's wrap; no pulse while a channel waits, fails safe or is silent, and the pulse on the pass an ARM ends; a channel the frame lacks; the bank's channels a receiver feeds and the commands the CHANNELS page and the SERVO sweep cannot give them.
- [`test_rx_pass_bound`](test/host/test_rx_pass_bound.c): The bytes a pass takes from the line while the IOmcu decodes them, `RX_PORT_DECODE_MAX`, on the line's own ring (`rxu_ring.c`, `rxu_edge.c`): the test is the DMA that writes it.
- [`test_rx_pass_crsf`](test/host/test_rx_pass_crsf.c): CRSF (Crossfire, ExpressLRS) on the PWM outputs, link 4.60 (`shared/outputs/rx_pass.c` on `protocols/crsf`): frames built by the encoder go byte by byte through the line's decoder to the pulse of the bank.
- [`test_rx_pass_crsf_link`](test/host/test_rx_pass_crsf_link.c): The panel's end of `RX_PASS` on CRSF (`rx_pass_link.c`) against the IOmcu's page (`rx_pass.c`): only an IOmcu of link 4.60 or later is asked to pass bus 3; an older one is asked nothing and the screen is told why in both languages; STOP and a lost link end the ask as on the other buses.
- [`test_rx_pass_line`](test/host/test_rx_pass_line.c): The pass-through on the receiver line (`shared/outputs/rx_port.c` with `rx_pass.c` as its listener): real S.BUS and SUMD frames arriving byte by byte at their character times through the page's hooks, decoded and put on the bank in the main loop's order (the line's step, the pass-through's, the bank's).
- [`test_rx_pass_link`](test/host/test_rx_pass_link.c): The panel's end of `RX_PASS` (`rx_pass_link.c`) against the IOmcu's page (`rx_pass.c`): the map, ENABLE, the status read, and every way the ask ends.
- [`test_rx_pass_link_edges`](test/host/test_rx_pass_link_edges.c): The panel's end of `RX_PASS` (`rx_pass_link.c`) against a scripted IOmcu page: the answers and orders the real page does not produce in `test_rx_pass_link.c`: null arguments, each condition of the predicates taken false alone, a STOP that passes between two reads of the count, the results of ENABLE and of a map frame that the page gives only on a fault, and the owner flag of the feed.
- [`test_rx_pass_link_prop`](test/host/test_rx_pass_link_prop.c): The panel's ENABLE of `RX_PASS` (`rx_pass_link.c`) over random interleavings of ON, OFF, stop edges, a lost request, a lost answer, lost reads and the IOmcu's cut and bus flags, against the IOmcu's page (`rx_pass.c`).
- [`test_rx_pass_map`](test/host/test_rx_pass_map.c): The pass-through on the screens (`rx_pass_map.c`): the map kept in the settings and posted to the control task, the pin to bank channel lookup, the report and what is drawn of it, and the reason lines.
- [`test_rx_pass_page`](test/host/test_rx_pass_page.c): The `RX_PASS` page's writes (`shared/outputs/rx_pass.c`): the windows that take a write and the ones that do not, every refused value and that a refusal changes nothing, ENABLE and MAP only while the bank is SAFE, ENABLE 0 at any time and in the same pass, the line that has to be open on a bus the IOmcu decodes, the channels that cannot be mapped (a throttle, a DShot, a bidirectional DShot or a PPM output) and the ones that become such, and the line stopping, which clears ENABLE.
- [`test_rx_pass_pio`](test/host/test_rx_pass_pio.c): Real S.BUS, SUMD and CRSF frames from the wire to the pulse: the PIO program of the receiver line (`protocols/rxuart/rp2350/rxu_line.pio`) run in the host model with a sender 3% fast, exact and 3% slow, the words it pushes read back as bytes with their stamps by the ring reader, and the bytes given to the pass-through, which commands a bank channel for each receiver channel.
- [`test_rx_pass_ppm`](test/host/test_rx_pass_ppm.c): `RX_PASS` on the PPM (pulse-position modulation) sum signal, bus 7, link 4.58 (`shared/outputs/rx_pass.c`): the line's bytes are the pin's edges, 2 bytes each, decoded by `protocols/ppmin` on the IOmcu, and the slots command the mapped PWM outputs.
- [`test_rx_pass_ppm_line`](test/host/test_rx_pass_ppm_line.c): The pass-through on the receiver line with the PPM sum signal as the bus (`shared/outputs/rx_port.c` on bus 7 with `rx_pass.c` as its listener): the pin's edges, 2 bytes each, arrive at their times through the page's hooks and are decoded and put on the bank in the main loop's order (the line's step, the pass-through's, the bank's).
- [`test_rx_pass_ppm_link`](test/host/test_rx_pass_ppm_link.c): The panel's end of `RX_PASS` on the PPM sum signal (`rx_pass_link.c`) against the IOmcu's page (`rx_pass.c`): only an IOmcu of link 4.58 or later is asked to pass bus 7, and every rule of the pass-through holds on it: ON writes the map and ENABLE, STOP and OFF end it with ENABLE 0 first, the panel's belief of what the IOmcu may feed (`may_on`, `fed_may`) is set by what was sent and cleared only by a read, and a map change while enabled follows the same rules as on S.BUS.
- [`test_rx_pass_scale`](test/host/test_rx_pass_scale.c): The S.BUS scale of the pass-through (link 4.56): the IOmcu's page (`shared/outputs/rx_pass.c`) decodes in the scale ENABLE bits 1 to 2 name and reads it back; the panel's end (`shared/bench/rx_pass_link.c`) takes the scale shown on RECEIVER, writes it only to an IOmcu of 4.56 or later, compares the read-back with the ask, and ends the ask when either changes.
- [`test_rx_pass_servo`](test/host/test_rx_pass_servo.c): A channel a receiver feeds takes its command from the receiver's frames alone: the SERVO page's HOLD, its sweeps, the bench's own commands and the role writer leave it as it is.
- [`test_rx_pass_shown`](test/host/test_rx_pass_shown.c): The pulses RAW DATA lists for the outputs a receiver feeds (`rxp_rows()`, `shared/ui/receiver/rx_pass_map.c`), against the IOmcu that drives them: one line of bytes goes to the IOmcu's receiver page (`rx_port.c`), its pass-through (`rx_pass.c`) and its output bank (`outputs.c`), and through the link's pages to the panel's two modules (`rx_link.c`, `rx_pass_link.c`) and the list.
- [`test_rx_pass_sumd`](test/host/test_rx_pass_sumd.c): The pass-through on SUMD with `sumd.c` against the same pass-through on the decoder as its description reads (`sumd_model.h`): one hostile stream into both, the whole page and the bank's outputs compared after every pass.
- [`test_rx_pick`](test/host/test_rx_pick.c): OUTPUTS' list for a receiver output (`rx_pick.c`): its box, a press on a channel, REVERSE and REMOVE, the SAFE-only rule, the guard after it closes, and a finger that leaves a row.
- [`test_rx_port`](test/host/test_rx_port.c): The `RX_CTL` and `RX_DATA` pages (`shared/outputs/rx_port.c`) on a fake line: the way in and back, every refusal of OPEN, the command frame's SEQ rules, the bytes into records and blocks and out through `RX_DATA` with the acknowledgement that releases them, a block lost to a full queue, the stops (STOP, ABORT, a lost heartbeat, a stop edge) that park the line and hold the page until CLOSE, a port that does not take its pin back, and the limits of the registers.
- [`test_rx_port_ppm`](test/host/test_rx_port_ppm.c): The `RX_CTL` page on bus 7, the PPM (pulse-position modulation) sum signal (`LINK_RX_BUS_PPM`, since 4.57): OPEN and REFORMAT take it, the registers that count UART faults read 0, and the line's edges, 2 bytes each, reach `RX_DATA` as records of whole edges.
- [`test_rx_port_prop`](test/host/test_rx_port_prop.c): The invariant of the receiver page's stop path across all three layers: every byte the line received before a stop is either readable through `RX_DATA` until CLOSE or counted (LOST for a byte lost on the line or to a lap of its ring, DROPPED for a record the queue could not hold), never silently gone.
- [`test_rx_port_yge`](test/host/test_rx_port_yge.c): The `RX_CTL` page beside the `YGE_PROG` page, each told what the other holds as `firmware/iomcu/src/iomcu.h`'s `ports_exclusive()` tells them: a held receiver line refuses every port of `YGE_PROG`, a `YGE_PROG` session refuses every port of `RX_CTL`, in each direction OPEN is refused with HELD and nothing is taken, and after the CLOSE of the one the other opens.
- [`test_rx_rate_shown`](test/host/test_rx_rate_shown.c): What RECEIVER shows of a fast bus: RATE against the rate sent, with the control task's pass at 5ms, 18ms and 25ms and the screen's at 20ms, 100ms and 250ms; LINE ERR 0 over 10s at 1000Hz; and the line under LIVE on an IOmcu before link 4.59 whose queue drops records.
- [`test_rxbus`](test/host/test_rxbus.c): The receiver bus interface (`rxbus.h`) and the S.BUS decoder behind it (`rxbus_sbus.c`): timeouts, character times and names per bus, the setting's AUTO value, frames at the gap, the failsafe and frame-lost flags, the newest frame's bytes, the counters and the resync.
- [`test_rxbus_auto`](test/host/test_rxbus_auto.c): The bus search (`rxbus_auto.h`) on its own: the order, the dwell at its limits, the frames that find a bus, the clock that runs only while the line is open on the bus asked, the silence that starts the search again, and the 32-bit clock's wrap.
- [`test_rxbus_ppm`](test/host/test_rxbus_ppm.c): The PPM (pulse-position modulation) sum signal behind the receiver bus interface (`rxbus_ppm.c`): the bus's table row, the pairing of the edge bytes, the frame's channels, the raw view as widths, the counters, the resync and the count of frames cut by it, and the reset.
- [`test_rxu_block`](test/host/test_rxu_block.c): The block queue of the receiver line (`protocols/rxuart/rxu_block.c`): the layout of a record and of a block, where a record that does not fit goes, the block being filled kept open while sealed blocks wait and sealed at an acknowledgement, the queue of `RXU_BLOCK_RING` sealed blocks, a full queue dropping and saying so, the acknowledgement of the oldest block, a late, repeated and wrong one, and the sequence number across its wrap.
- [`test_rxu_burst`](test/host/test_rxu_burst.c): The grouping of received bytes into records (`protocols/rxuart/rxu_burst.c`) into the block queue (`rxu_block.c`): the gap that ends a burst at 1us under, at and over, a burst of 56, 57, 112 and 113 bytes, the stamps across the timer's wrap, the idle close, a loss, the flags of a byte, and a record the queue refused.
- [`test_rxu_cfg`](test/host/test_rxu_cfg.c): The line formats of the receiver line and the divider that reads them (`protocols/rxuart/rxu_cfg.c`): each bus's baud and character format, the character time, the gap that ends a burst, the divider at 150MHz for every bus, and the refusals at the limits of the divider.
- [`test_rxu_edge`](test/host/test_rxu_edge.c): The edge reader of the PPM (pulse-position modulation) line (`protocols/rxuart/rxu_edge.c`), on rings the test fills the way the two DMA (direct memory access) channels do: the word channel first (bit 0 the level after the edge), then the stamp channel, the stamp channel's write position the head.
- [`test_rxu_line`](test/host/test_rxu_line.c): The receiver line's RP2350 driver (`protocols/rxuart/rp2350/rxu_line.c`) against a fake of the pico-sdk calls it makes (`fake_pico_rxu/`): what it leaves on the pad.
- [`test_rxu_pio`](test/host/test_rxu_pio.c): The PIO (programmable `input/output`) programs of the receiver line, run on the host (`protocols/rxuart/rp2350/rxu_line.pio`), and the reader that turns the words they push into bytes (`protocols/rxuart/rxu_ring.c`).
- [`test_rxu_ppm_pio`](test/host/test_rxu_ppm_pio.c): The PIO (programmable `input/output`) program of the PPM (pulse-position modulation) bus, run on the host (`rxu_ppm` in `protocols/rxuart/rp2350/rxu_line.pio`), and the readers that turn the words it pushes into slot widths: `protocols/rxuart/rxu_edge.c` and `protocols/ppmin`.
- [`test_rxu_ring`](test/host/test_rxu_ring.c): The reader of the receiver line's DMA (direct memory access) ring (`protocols/rxuart/rxu_ring.c`), on rings the test fills the way the two channels do: the word channel first, then the stamp channel, the stamp channel's write position the head.
- [`test_safe_press`](test/host/test_safe_press.c): A press that stops what the bench drives acts on the first press, whatever the router draws over it: the band's help bubble takes any press while it is open, and DISARM disarms through it.
- [`test_safety_gate`](test/host/test_safety_gate.c): The IOmcu's decision to arm and the panel's answer to a link that goes or comes, each on its own and then the two ends against each other.
- [`test_sbk_screen`](test/host/test_sbk_screen.c): The settings backup through the glass and the driver (`sbk_ctl.h`, `sbk_screen.h`): SETUP > SD CARD's SAVE SETTINGS and LOAD SETTINGS, the automatic copy at each save to the store, the alert of a copy that does not reach the card, the restore offer and its conditions, the 2s hold at 1999 and 2000ms, the lines a load refuses, a load refused while an ARM is queued or waits, a file whose first lines lie past the 256B the list takes them from, and an edit that keeps the size and first lines.
- [`test_sbk_states`](test/host/test_sbk_states.c): BACKUP's picture in each state of its list and of a load (`sbk_draw.c`), and its 2s hold that a finger slides off.
- [`test_sbus`](test/host/test_sbus.c): S.BUS, fed the byte streams a receiver and a noisy line produce.
- [`test_sbus_copy`](test/host/test_sbus_copy.c): A PWM output that copies one channel of an S.BUS line: a PWM slot of one channel on a bank channel the S.BUS slot renders.
- [`test_sbus_line`](test/host/test_sbus_line.c): The RP2350 pin driver of S.BUS out (`protocols/sbus/rp2350/out_sbus.c`), on a fake of the pico-sdk calls it makes: what it claims, what it leaves on the pad and when it refuses a frame.
- [`test_sbus_link`](test/host/test_sbus_link.c): The panel's half of the `SBUS_CTL` page (protocol 4.52, `sbus_link.c`) against the IOmcu's page code (`sbus_page.c`) behind a modelled bus.
- [`test_sbus_out`](test/host/test_sbus_out.c): The S.BUS output rendered by `shared/outputs/out_render.c`, over a fake of the `out_render_hw_*()` calls that records every frame it is handed.
- [`test_sbus_page`](test/host/test_sbus_page.c): The `SBUS_CTL` page (`shared/outputs/sbus_page.c`): the flags a write sets, the counts a read returns and every refusal.
- [`test_sbus_pio`](test/host/test_sbus_pio.c): The PIO (programmable `input/output`) program of S.BUS out (`protocols/sbus/rp2350/sbus_tx.pio`) run on the host, and the pad it produces read back as a UART.
- [`test_sbus_servo`](test/host/test_sbus_servo.c): One servo of an S.BUS line (`SBUS_CTL`'s SERVO register, `sbus_page.c`) with the IOmcu's own servo page and renderer: 8 channels on one S.BUS slot, the SERVO page's sweep, hold and resume and a position, with servo 3 named.
- [`test_scan_flow`](test/host/test_scan_flow.c): The scan flow (`scan_flow.h`) and the band's servo chip: a scanned line's notice, DUT NAME of a known servo, the refusal during a run, the mailbox, and the chip on the band.
- [`test_scan_input`](test/host/test_scan_input.c): A scan arrives while input is live: the scan flow (`scan_flow.h`) touches no input state.
- [`test_scan_line`](test/host/test_scan_line.c): The QR scanner's line framer (`scan_line.h`).
- [`test_scan_look`](test/host/test_scan_look.c): A scan's look-up on the card (`servo_look.h`) and its answer to the scan flow (`scan_flow_answer()`): the newest run's DUT NAME from a file the bench writes, and the cases that leave DUT NAME.
- [`test_scan_port`](test/host/test_scan_port.c): `shared/scanner`'s port: lines to the queue, frames to the sequencer, the rate the UART is asked to open at, the queue of 4 dropping its oldest, lost input (a flush or a UART error) dropping the open line and every byte up to 100ms of quiet, a line past 64 bytes, a stopped port, a new rate, the gap that drops a partial line, and NULL.
- [`test_scan_wire`](test/host/test_scan_wire.c): The scanner wired to the scan flow: a line of the port (`scan_port.h`) reaches `scan_flow` through `scan_flow_pull()` and `scan_port_take_line()`, as the panel's frame task moves it before `scan_flow_tick()`.
- [`test_scanner_codes`](test/host/test_scanner_codes.c): The stored setup code (`scanner_codes.h`) read as a QR code of version 1: the 3 finder patterns, the timing patterns, the dark module, and both copies of the format bits equal and a valid BCH code word. `tools/gen_scanner_codes.py` checks the same and the Reed-Solomon code words; this holds the C table the panel draws.
- [`test_scanner_pane`](test/host/test_scanner_pane.c): SETUP > SENSORS > SCANNER (`scanner_pane.h`) and SETUP CODE (`scanner_code.h`): the rows ON and OFF, TEST's 30s window, TEST during a run, Last scan and Taken as, ACTIVE SERVO's NONE inside and outside a run, Check again, the entry's state word, the factory reset's 2s hold, and the code drawn dark on white.
- [`test_screen_dim`](test/host/test_screen_dim.c): Dim after (`screen_dim.h`): the backlight dims after the minutes without a touch on an idle bench and never on a busy one; a touch wakes it; the press that wakes it reaches no screen, except a press on STOP, which stops the bench. The rule alone, and in front of the router as the panel's render loop puts it.
- [`test_screen_table`](test/host/test_screen_table.c): What each screen says of itself in its table (`ui_screen_t`), read through the router: its picture drawn anew when the router asks, where its home tag leads, whether it opens under the logic analyser image, that every screen but the menu has a table of its own, and that a press ends with the screen it began on.
- [`test_self_goto`](test/host/test_self_goto.c): The screens the panel opens by itself, and a contact on the glass (`ui_router_goto_self()`).
- [`test_sense_clip_alert`](test/host/test_sense_clip_alert.c): SETUP > SENSORS > Range warnings (`SET_SENSE_CLIP`): the setting's default, key and stored copy, and what it does to the link's range- limit events.
- [`test_sense_i228_setup`](test/host/test_sense_i228_setup.c): The INA228's shunt and maximum from SETUP to the page: the rule the rows name against the driver's for every shunt the page takes, a value edited with the INA3221 parts on `SENSE_MAP` reaching the real page, and what the operator reads when the page refuses it.
- [`test_sense_i2c`](test/host/test_sense_i2c.c): The IOmcu's sensor bus wire (`firmware/iomcu/src/sense_i2c.c`): the glue between core 1 and the I2C transaction queue, built from its firmware source over this suite's own `i2c_txq_block_*()` (the queue on the modelled bus of `i2c_txq_model.c`) and the timer of `sense_i2c_stub/pico/stdlib.h`.
- [`test_sense_i2c_share`](test/host/test_sense_i2c_share.c): The shared sensor bus of board 4 (`firmware/iomcu/src/sense_i2c.c` built with `SENSE_I2C_SHARED` 1): core 1's queue owns I2C0, and core 0's rail controller hands its transactions to it through one slot.
- [`test_sense_limit`](test/host/test_sense_limit.c): The `SENSE_LIMIT` page (`sense_limit.h`, protocol 4.27): a current limit per channel and the windows that passed it.
- [`test_sense_limit_link`](test/host/test_sense_limit_link.c): The panel's half of `SENSE_LIMIT` (`sense_limit_link.h`) against the IOmcu's page code (`sense_limit.c`).
- [`test_sense_link`](test/host/test_sense_link.c): The panel's half of the SENSE and `SERVO_SENSE` pages, against the IOmcu's half (`shared/outputs/sense_page.c`) and against an IOmcu that speaks protocol 4.6: what is sent and when.
- [`test_sense_link_view`](test/host/test_sense_link_view.c): The panel's half of the SENSE, `SERVO_SENSE` and `SERVO_WIN` pages: what the last reads hold and the accessors that hand it to the screens, the log and the band (`shared/bench/sense_link_view.c`).
- [`test_sense_map`](test/host/test_sense_map.c): The `SENSE_MAP`, `SENSE_WIN_A` and `SENSE_WIN_B` pages (`sense_map.h`, protocol 4.25) beside the SENSE page they share their state with.
- [`test_sense_map_link`](test/host/test_sense_map_link.c): The panel's half of the `SENSE_MAP` page (`sense_map_link.h`), against a model of the IOmcu's page as `link_pages_sense_map.h` states it (protocol 4.25), and SENSE's half with the INA3221 parts on the map (`sense_link_set_map()`).
- [`test_sense_page`](test/host/test_sense_page.c): The SENSE, `SERVO_SENSE` and `SERVO_WIN` link pages at the IOmcu.
- [`test_sense_parts`](test/host/test_sense_parts.c): Up to four INA3221 on the sensor bus (`sense_sched.h`, `sense_svc.h`, `sense_page.h`), against the parts of `fake_ina.h` and a clock the suite moves 1ms a tick.
- [`test_sense_ro`](test/host/test_sense_ro.c): SENSE on INA3221s another master sets up (`shared/sense`, `sense_i3221_cfg_t` .ro; board 4's rail controller owns the three at 0x40 to 0x42): through the service and the schedule over the fake bus of `fake_ina.h`, and the bus's guard on its own.
- [`test_sense_sched`](test/host/test_sense_sched.c): The sensor bus's sampling schedule (`sense_sched.h`), against the modelled INA228 and INA3221 of `fake_ina.h` and a clock the suite moves 1ms a tick.
- [`test_sense_svc`](test/host/test_sense_svc.c): The IOmcu's sensor service (`sense_svc.h`): core 1's step, against the modelled INA228 and INA3221 of `fake_ina.h`, a bus that opens and closes on pins, and a clock the suite moves 1ms a step.
- [`test_sense_trace`](test/host/test_sense_trace.c): The trace of CH1's 1ms samples (`sense_trace.h`), core 0's triggers and the console, over `sense_trace_rig.h`: the newest `SENSE_TRACE_PRE` records kept while idle; a trace from each trigger with its header, its records from before the trigger and its length; a trigger during a trace adding its line and moving the end, never back; the watch on a slot's pulse at `SENSE_TRACE_HOLD_MS` and one step either side; a trace the console never takes, dropped before its times wrap; a slewed command and the $D line that ends it; traces across the wrap of the millisecond tick and of the 0.1ms count; whole lines only, whatever room the console has; a console with no room for seconds, inside a trace and across its end, and one not connected.
- [`test_sense_trace_feed`](test/host/test_sense_trace_feed.c): The trace of CH1's 1ms samples (`sense_trace.h`), core 1's side, over `sense_trace_rig.h`: a ring that is a power of two; every CH1 sample and every CH1 bus voltage taken once, with its time and value, across a window's close, an emptied window, a set-up and a closed bus; no bus transaction and no clock read added to the tick, at most 2 records a call; a voltage kept only behind the sample of its tick; a ring full by exactly 0, 1 and many records, the dropped ones counted, named where they are missing and never waited for; a line for each gap in a trace; a mark kind that is no trigger; a count of dropped records that saturates; a schedule replaced at the tick count of the one before starts afresh, and one whose tick count wraps runs on.
- [`test_sense_trace_lines`](test/host/test_sense_trace_lines.c): The trace of CH1's 1ms samples (`sense_trace.h`), its lines and its counts, over `sense_trace_rig.h`: the pulse held to the frame; every line at its longest inside `SENSE_TRACE_LINE_MAX`; a clipped sample; trigger lines in the order of their times; a record that comes late, a core 1 that stays away and a trigger line that waits for core 1; records dropped with none kept after them, counted in the end line; and the shunt code back from every current `ina3221_current_ua()` gives.
- [`test_sense_trace_next`](test/host/test_sense_trace_next.c): The trace of CH1's 1ms samples (`sense_trace.h`), a trace's end and the next trace, over `sense_trace_rig.h`: the trigger queue full by 0 and 1; the console's stop, which writes what came before it, and its other characters; a changed set-up, a part going offline and a reset during a trace; a trace with no bus; a trigger past the end of a trace still being written; a start after a stop; a command, its slew and its end line that wait for the next trace; the pulse after the bank let go; a slot that changes hands.
- [`test_sense_trace_setup`](test/host/test_sense_trace_setup.c): The trace of CH1's 1ms samples (`sense_trace.h`), the set-up's records, over `sense_trace_rig.h`: a set-up record with the time of the tick it was seen in, and one that found no room; a stop on a full ring; a changed set-up and a state change under a backlog, each in its place among the samples; a command, a trigger and a slewed command's end after a changed set-up, in the next trace; records and samples dropped before or while a set-up record waits, counted after it; idle keeping no record from before a set-up.
- [`test_sense_txq`](test/host/test_sense_txq.c): The sensor bus on the I2C transaction queue (`shared/sense/sense_txq.c`), over the modelled bus of `i2c_txq_model.c`, through `sense_txq_rig.h`.
- [`test_sense_txq_svc`](test/host/test_sense_txq_svc.c): Core 1's sensor service (`sense_svc.h`) on the I2C transaction queue against the same service on the direct wire, tick by tick.
- [`test_sense_win_link`](test/host/test_sense_win_link.c): The panel's half of `SENSE_WIN_A` and `SENSE_WIN_B` (`sense_win_link.h`): the pages read whole while a part they carry is enabled, every `SENSE_WIN_LINK_READ_MS` and in turn; nothing sent to an IOmcu older than 4.25 or after `BAD_PAGE`; a window's channels handed out only from a page whose last read holds that window; and each channel's highest window current kept until taken.
- [`test_sense_windows`](test/host/test_sense_windows.c): The INA3221's CH1 windows from the part to the panel: the modelled part, the IOmcu's schedule and pages, and the panel's `sense_link`, run by `sense_chain.h` on one clock.
- [`test_sensors_carrier`](test/host/test_sensors_carrier.c): SETUP > SENSORS on the rbmod carrier: the INA3221 it solders at 0x40 (`ui_board.c`, `settings_sensors.c`, `sensors_rows.c`, `log_cols.c`).
- [`test_sensors_pane`](test/host/test_sensors_pane.c): SETUP > SENSORS' split pane (`sensors_pane.h`, `settings_screen.c`, `settings_draw.c`).
- [`test_servo`](test/host/test_servo.c): What the servo screen decides: where a touch on the dial points the horn, what the travel limit refuses, and the commands it produces. The SETTINGS overlay, the automatic test and the limit run have their own suites: `test_servo_settings.c`, `test_servo_test_panel.c` and `test_servo_limit_panel.c`.
- [`test_servo_active`](test/host/test_servo_active.c): The active servo (`servo_active.h`): set and cleared with no run active and refused with one, each source, a malformed id, the printed flag, and the serial counting each change and nothing else.
- [`test_servo_angle`](test/host/test_servo_angle.c): The angle source of the servo runs (`servo_angle.h`): the IMU's angle in AS5600 counts, the center each source's degrees are taken from, and the source's name.
- [`test_servo_angle_pick`](test/host/test_servo_angle_pick.c): The ANGLE SOURCE list (`servo_angle_pick.c`) on RUDDER and RUDDER AUTO, and the ANGLE row of TEST's and LIMIT RUN's cards: the READY rows ANGLE and the SETTINGS list's ANGLE SOURCE row open it on a SAFE bench, with a reading and without; the AS5600 and the IMUs the last scan found as its entries; what a pick sets; SEARCH FOR IMU switching the IMU on and scanning once Bluetooth LE runs; NO IMU FOUND and NO OTHER IMU FOUND; RUDDER AUTO's refusal of the IMU's yaw in 6-AXIS and its IMU YAW list; and the list following the IMU's view while it is open.
- [`test_servo_angle_pick_node`](test/host/test_servo_angle_pick_node.c): ANGLE SOURCE NODE on the SERVO screens (`servo_angle_node.c`): the angle nodes' entries of the ANGLE SOURCE list while ANGLE NODE is ON, what a pick sets, SEARCH FOR NODE, and the node's state on the READY rows ANGLE of RUDDER AUTO, TEST, LIMIT RUN and RUDDER.
- [`test_servo_arm`](test/host/test_servo_arm.c): The SERVO screen's commanded value against the bench's armed state: no input changes it while the bench is SAFE, and at every arm it is the rest the pins drive.
- [`test_servo_ask`](test/host/test_servo_ask.c): `servo_ask.h` on its own: the first move's pulse, the change of the angle round the circle and by axis, what a servo read differs in, the order of the families, and an ask's 30s over a clock wrap.
- [`test_servo_brownout`](test/host/test_servo_brownout.c): The automatic servo test's brown-out walk under its two settings, LOWEST VOLTAGE (the floor) and STEP, against the servo and supply models.
- [`test_servo_brownout_page`](test/host/test_servo_brownout_page.c): The brown-out walk's rows on TEST's SETTINGS list (`servo_test_list.c`): the BROWN-OUT heading and its line, the walk a run takes on the supply in force; its three rows (BROWN-OUT on or off, LOWEST VOLTAGE and STEP) with the keypads' bounds; the settings kept over a restart; and a run started from the screen that walks what they say.
- [`test_servo_center`](test/host/test_servo_center.c): The center run (`servo_limrun_cfg_t`'s `center_only`) on the rig of `servo_limrun_rig.h`: PULSE CENTER by the ramp, the pulse on until the servo rests, then every output off; and every end before it.
- [`test_servo_curve`](test/host/test_servo_curve.c): What the servo screen draws from a sweep's acknowledgements: the origin of a resume, a restart, a changed curve, hold and the far end's slew.
- [`test_servo_dial_runs`](test/host/test_servo_dial_runs.c): The M5Stack Dial's 1s hold while RUDDER AUTO or a limit run is under way on the SERVO screen (`servo_screen_dial_hold()`, `servo_drive_ready.c`): the hold ends the run in every phase, the phases in which the run itself holds the bench SAFE for its programmer session included, and the run arms nothing afterwards.
- [`test_servo_dial_sweep`](test/host/test_servo_dial_sweep.c): What the servo screen shows and sends while the IOmcu sweeps: the horn, the knob, a changed setting, SPEED's limit, and what it draws and replays across a pause: the acknowledged hold, feedback, the early resume and the link going.
- [`test_servo_drag`](test/host/test_servo_drag.c): The SERVO screen's drag filter: the dial's target follows the finger through a one-pole filter of `SV_DRAG_TAU_MS` (20ms), by the frame's own length, and the horn and the posted pulse both follow the target.
- [`test_servo_drive_ready`](test/host/test_servo_drive_ready.c): LIVE, SWEEP and RUDDER on the function screens' frame (`servo_drive_ready.c`): their READY rows over the output card, ARM that switches the servo's supply on first through the shared steps (`servo_start_seq.c`), DISARM that switches every output off, and the PD mini's HV warning and a rail fed from elsewhere, which ARM never switches past.
- [`test_servo_drive_supply`](test/host/test_servo_drive_supply.c): The SET row and the plot of LIVE, SWEEP and RUDDER (`servo_drive_ready.c`): SET V and SET A open SUPPLY's keypad inside its OUTPUT LIMITS, a typed set point passes SUPPLY's question and the HV warning as on SUPPLY, a programming port holding the supply refuses them, the rbmod carrier's programming port shows its fixed 5V and plots the PROG 5V, and a new reading repaints the plot and the line under the card alone.
- [`test_servo_end_ask`](test/host/test_servo_end_ask.c): LIMIT RUN's question on an end near the center, on the LIMIT RUN screen (`shared/ui/servo_run/servo_end_ask.c`): its buttons and what each press does, the supply while it stands, a PD mini's and the rbmod carrier's, and what the card says after it.
- [`test_servo_error_safe`](test/host/test_servo_error_safe.c): The SERVO screen's automatic test ends on an error with the bench SAFE.
- [`test_servo_family_pick`](test/host/test_servo_family_pick.c): The programmer each run writes with (`servo_pick.c`): LIMIT RUN's and RUDDER AUTO's SERVO, picked on the READY card's SERVO row from the choice list over the left column, each screen's own and saved. A pick survives a restart and a visit to the KST and HITEC tiles; a pick on one screen leaves the other's; the HITEC page's series moves neither; a pick is refused ARMED and off a programming port. The pick reaching a run, and the refusal while a run holds the screen: `test_servo_limit_hitec.c` and `test_servo_rauto_hitec.c`.
- [`test_servo_fed_gate`](test/host/test_servo_fed_gate.c): An output the receiver pass-through feeds is no output SERVO arms: the receiver is its only writer.
- [`test_servo_fine`](test/host/test_servo_fine.c): FINE CENTER's states (`servo_fine.h`).
- [`test_servo_gap`](test/host/test_servo_gap.c): A measurement sensor's dropouts during a run (`servo_gap.h`), and the automatic test riding through the output encoder's.
- [`test_servo_hub`](test/host/test_servo_hub.c): The SERVO hub through the router: its eight tiles in SETUP's grid, their names and lines in both languages, each tile's function screen, a grey tile's reason, the footer with no ARM and the profile's list, the hub as a SAFE bench, and a programmer's home tag back to the hub.
- [`test_servo_hv_on`](test/host/test_servo_hv_on.c): The HV warning before an OUTPUT ON past 6.0V: its hold's label, and its colour together with its press while the PD mini answers and while it does not.
- [`test_servo_id`](test/host/test_servo_id.c): A labelled servo's id (`servo_id.h`): the serial at the edges of each base-36 digit and at ZZZZZ, the next id, the prefix at 1, 17 and 18 characters and at each of its rules, an id split at its last "-", a serial of 4 and of 6 characters, the folder, and the count of a walk of Servos with its 6 highest ids.
- [`test_servo_knob`](test/host/test_servo_knob.c): What the servo screen does with the knob and with a drag that loses its release: the knob's turn, its withdrawal, and the drive restored after an arm or a stop.
- [`test_servo_label_rows`](test/host/test_servo_label_rows.c): The SERVO LABEL list (`servo_label_rows.c`): one row opens it from every SERVO list that carries DUT NAME, and the home tag goes back there; SERVO ID's choice list of NONE, the card's ids and TYPE ID, and its picks; TYPE ID's keyboard, whose id runs as a scan does; NEW ID's value, request and locks; ID PREFIX's keyboard. The bench is `servo_bench_rig.h`; the card's side is a fake of `servo_label_io_t`.
- [`test_servo_letgo`](test/host/test_servo_letgo.c): What the servo screen does with the answers of a sweep that was let go and with a sweep it refuses: stale pauses, resumes said twice, undo.
- [`test_servo_limit`](test/host/test_servo_limit.c): The limit search, run against a modelled servo on a modelled surface.
- [`test_servo_limit_hitec`](test/host/test_servo_limit_hitec.c): The SERVO screen's limit run on a Hitec servo (`shared/ui/servo_run/servo_limit_seam.c`, `servo_limit_panel.c`, the Hitec run seam `hitec_panel_run.h`): the LIMIT RUN settings' SERVO row, the card's lines, the refusals before a start, a D series run that programs 0xB2 and 0xB0 through the seam, a STOP that ends a run with every output off, and the 5.0V every run session asks.
- [`test_servo_limit_hitec_stop`](test/host/test_servo_limit_hitec_stop.c): The panel's STOP at any moment of a limit run's sessions with a Hitec servo (`hitec_limit_panel_rig.h`).
- [`test_servo_limit_panel`](test/host/test_servo_limit_panel.c): What the SERVO screen's limit run decides: ARM + START in LIMIT RUN's footer, what refuses it, its report, every source that aborts it, and the knob moving nothing while it runs.
- [`test_servo_limrun`](test/host/test_servo_limrun.c): The limit run, against a modelled servo whose travel its registers set.
- [`test_servo_limrun_abort`](test/host/test_servo_limrun_abort.c): The limit run's aborts and protections, against the modelled servo.
- [`test_servo_limrun_any`](test/host/test_servo_limrun_any.c): SEARCH ONLY on a PROG PORT with a servo that no programmer reads: the run's own steps (`servo_limrun_rig.h`).
- [`test_servo_limrun_ask`](test/host/test_servo_limrun_ask.c): LIMIT RUN's asks (`servo_ask.h`) on the rig of `servo_limrun_rig.h`, as `test_servo_rauto_ask.c` has RUDDER AUTO's.
- [`test_servo_limrun_error`](test/host/test_servo_limrun_error.c): The limit run's errors switch an ARMED bench to SAFE.
- [`test_servo_limrun_gaps`](test/host/test_servo_limrun_gaps.c): The limit run riding through the output encoder's gaps (`servo_gap.h`).
- [`test_servo_limrun_hitec`](test/host/test_servo_limrun_hitec.c): The limit run on a Hitec servo (`servo_limrun.h`, "Servo families"), against a modelled servo whose travel its end points set.
- [`test_servo_limrun_near`](test/host/test_servo_limrun_near.c): The limit run's ends near the center, against the modelled servo.
- [`test_servo_limrun_ramp`](test/host/test_servo_limrun_ramp.c): The limit run's moves by the ramp (`servo_ramp.h`).
- [`test_servo_limrun_ready`](test/host/test_servo_limrun_ready.c): LIMIT RUN's READY card (`servo_ready.c`, `servo_limit_ready.c`) and its list (`servo_lists.c`): every text of the start gate belongs to exactly one row, in both languages; on each bench state the gate's text is on its row and no row shows another row's; a row is red whenever one of its texts refuses the hold; the rows ARM + START does itself read amber only while SAFE, a dead rail among them where the hold's supply feeds it; a tap on the grey hold names the first red row; SERVO off a PROG PORT names why; the supply row shows SUPPLY's SET A where the PD mini feeds the servo and a tap types it; the list holds MODE, SERVO, SERVO PULSES, CURRENT and PROG WAIT.
- [`test_servo_limrun_report`](test/host/test_servo_limrun_report.c): The limit run's report and words, against the modelled servo.
- [`test_servo_limrun_rows`](test/host/test_servo_limrun_rows.c): LIMITnnn.CSV, the limit run's judged positions: one row a position a search judged, written before the report under one number, read back with LOGS' reader.
- [`test_servo_limrun_same`](test/host/test_servo_limrun_same.c): LIMIT RUN without an ask gives the outputs it gave before the asks existed: over runs with random servos, pulse ranges, stops and disturbances, every pulse, every switch of the bench and the supply, every step of the programmer and both files are the ones whose digests are recorded here.
- [`test_servo_limrun_seq`](test/host/test_servo_limrun_seq.c): LIMIT RUN's HOLD 2s: ARM + START on the SERVO screen and the programmer (`servo_limit_panel.c`, `servo_limit_ready.c`, `servo_ready.c`, `servo_start_seq.c`): on the rbmod carrier one hold switches PORT PWM and PROG 5V, reads them back, arms and starts the limit run; the read-back's 1000ms and ARMED's 500ms, each failure with every output off and its part named; the PD mini switched on where it feeds a dead rail, its rail rising after the PD mini reads ON, a rail that stays dead; refused where the rail is fed from elsewhere or its set point is past 6.0V; a row turning red under the hold that drops it; a press on the hold that stops the steps; a finger on the hold that opens nothing; the settings the hold fired on; a failed run's end SAFE with the ports' 5V and the PD mini off; the ARM row SAFE while a session holds the bench SAFE; the steps' failure band gone with its screen.
- [`test_servo_link`](test/host/test_servo_link.c): The panel's half of the SERVO screen on the link (`shared/outputs/` `servo_link.c`), against a far end that answers each frame, refuses it or stays silent, over a `link_port_t`.
- [`test_servo_link_bank`](test/host/test_servo_link_bank.c): The receiver pass-through's ARM on the link (`servo_link.c`, `servo_cmd_t`.bank): for the standard outputs whatever the SERVO target is, with the profile's rate and endpoints in the order that never lets a fast rate carry wide pulses.
- [`test_servo_link_moved`](test/host/test_servo_link_moved.c): `servo_link_hold_sweep()`: what stands on the bench once a drive was refused because its target moved (`shared/outputs/servo_link.c`).
- [`test_servo_link_restart`](test/host/test_servo_link_restart.c): The servo tester's programming port after the IOmcu restarts (`shared/outputs/servo_link.c` with `shared/bench/prog_link.c`).
- [`test_servo_link_sbus`](test/host/test_servo_link_sbus.c): The SERVO screen's commands onto an S.BUS slot (`servo_link_sbus()`): a position goes to the channel of the servo ID the command names, a command that names none to every surface, an ID past the run to none, and a release settles the whole run.
- [`test_servo_list_guards`](test/host/test_servo_list_guards.c): When SERVO's lists, pages of rows and PORT list open and stay open: the run card's SETTINGS by the footer's rule, a page closed as the bench goes live, and no list or PORT pick while a finger holds a press elsewhere on the screen.
- [`test_servo_lists_rows`](test/host/test_servo_lists_rows.c): The rows of SERVO's SETTINGS lists as the list reads them: the hub's profile keys and FRAME RATE's list, RESET, RUDDER's ENC CENTER and ANGLE SOURCE, RUDDER AUTO's SERVO and SERVO PULSES with the reason each gives while it takes no press, LIMIT RUN's and RUDDER AUTO's CURRENT (SUPPLY's SET A) and PROG WAIT, and a list refused at the hub.
- [`test_servo_live_zero`](test/host/test_servo_live_zero.c): LIVE's ZERO row (`servo_drive_ready.c`): the zero MEASURED reads from, taken by a tap with a reading on show.
- [`test_servo_log_figures`](test/host/test_servo_log_figures.c): What the SERVO screen hands a SERVO run's log for each row: the commanded pulse, as COMMANDED shows it, and the encoder's angle, as MEASURED shows it (`servo_screen_log_pulse()`, `servo_screen_log_angle()`).
- [`test_servo_meter`](test/host/test_servo_meter.c): What the servo screen repaints when the meter changes or a window comes: the row, the line, the plot, the link loss and the point of each window.
- [`test_servo_move`](test/host/test_servo_move.c): One servo move judged from its current (`servo_move.h`), sample by sample.
- [`test_servo_name`](test/host/test_servo_name.c): The names of a labelled servo's files (`servo_name.h`): every kind's name built and read back at 000 and 999, names that are no run (_1000, _99, a trailing .bak, another file of the folder), any case, the report of a run, the kind of each writer, and `Servos/<id>` read back with a space in the id.
- [`test_servo_node_drive`](test/host/test_servo_node_drive.c): What LIVE, SWEEP and RUDDER need of a servo node port before ARM drives it (`servo_node_drive.h`), its readings, and the READY rows and ARM of a node target (`servo_node_ready.c`): every check at its place in the order, the readings' 300ms, the sweep's rate floor, SYNC across boards, the SOURCE BENCH tap and the TARGET lock.
- [`test_servo_node_free`](test/host/test_servo_node_free.c): LIMIT RUN and RUDDER AUTO started on the SERVO screen on a port of a paired servo node in APP MODE: the 2s hold on the panel is the only one, by the node's own policy and grant (`node_core_far.h`).
- [`test_servo_node_gap`](test/host/test_servo_node_gap.c): The commands of a SERVO run on a node slot (`SRV_CMD`) absent while the node stays ARMED: the panel's controller and session (`srv_node.h`, `servo_node_link.h`) over a link whose writes take a given time, the node's own policy and command judgement (`node_srv_policy.c`, `node_srv_win.c`) and the IOmcu's bank (`outputs.c`) behind them.
- [`test_servo_node_limrun`](test/host/test_servo_node_limrun.c): LIMIT RUN as a servo node port runs it (`servo_node_runs.c`): each switch of the bench waits `SNR_BENCH_MS` (12000ms) for the node's card, and the meter's silence is the node stream's 300ms, both at their boundary, on `servo_limrun_rig.h`'s bench, programmer and meter.
- [`test_servo_node_line`](test/host/test_servo_node_line.c): The angle about a hinge line from the angle node's gravity (`servo_node_line.h`): its rest, its mean, its zero and its sign.
- [`test_servo_node_link`](test/host/test_servo_node_link.c): LIVE, SWEEP and RUDDER on a servo node port (`servo_node_link.h`) over the scripted node of `srv_rig.h`: the ARM through the bench's one state, no CMD before the node's ARMED nor after any end, the CMD's cadence and age, the pulse on the node channel's range, the card's waits, the sweep's rate floor and its curve.
- [`test_servo_node_prep`](test/host/test_servo_node_prep.c): `servo_node_prep.h` against the node's IOmcu (`node_iomcu_rig.h`) and a node that takes each request @c far.lat ms after it was asked.
- [`test_servo_node_prep_back`](test/host/test_servo_node_prep_back.c): `servo_node_prep.h`'s way back when it does not follow at once, or is not taken (`servo_node_prep_rig.h`).
- [`test_servo_node_prep_cut`](test/host/test_servo_node_prep_cut.c): `servo_node_prep.h` where a step's answer never comes, on a node whose first eight slots are taken, and with a note that names nothing (`servo_node_prep_rig.h`).
- [`test_servo_node_run`](test/host/test_servo_node_run.c): A servo node run's rules beyond the CMD's cadence (`servo_node_link.h`) over the scripted node of `snl_rig.h`: the ARM's roles through the bench's one state, the render and Dial watches, the command ring's sweep stops, a sweep's replacement and restatement, the pulse range of a new command or session, the touch check of a node ARM, the 100ms refresh of a held output and the target's ARMED state.
- [`test_servo_node_runs`](test/host/test_servo_node_runs.c): TEST, LIMIT RUN and RUDDER AUTO with a servo node port as the SERVO screen's target (`servo_node_runs.c`): TEST's hold handed to SERVO NODE > TEST on that port alone, LIMIT RUN's and RUDDER AUTO's gates and rows for a node port, the sequence's wait for the node's card, and a LIMIT RUN on the port's windows ended by the guard (`servo_node_run.h`) with every node output off.
- [`test_servo_node_source`](test/host/test_servo_node_source.c): ANGLE SOURCE NODE on the SERVO screens: the angle node's reading takes the IMU's place in the runs (`shared/ui/servo/servo_screen_int.h` `enc_src()`), with the node's own AXIS, SIGN, zero, filter settle and settle rule.
- [`test_servo_node_start`](test/host/test_servo_node_start.c): LIMIT RUN and RUDDER AUTO on a servo node port with the node set up through the writes OUTPUTS makes, judged by its IOmcu's own rules, from the screen's START to the servo (`node_run_rig.h`).
- [`test_servo_node_steps`](test/host/test_servo_node_steps.c): A single-servo run of the SERVO screen on a servo node port (`servo_node_run.h`): the windows as the run's meter, the gap rule of decision 4d, the node's stall rule and the panel's own stall judgment, and every end with what it switches off, each at its boundary.
- [`test_servo_node_tags`](test/host/test_servo_node_tags.c): The READY rows' tags with a servo node port or the receiver as the reason: every line that can refuse a function of SERVO there shows a tag that fits the row's 20 cells, in English and German, and the row keeps the whole line for the alert band.
- [`test_servo_node_target`](test/host/test_servo_node_target.c): The servo node's ports S1 to S9 in SERVO's PORT list and as the stored target (`servo_node_target.h`): listed while SERVO NODE is ON, picked only from a linked board 4 node, refused under the TARGET lock and while a programmer holds the setting, and a stored node target that ARM refuses and never turns into a local output.
- [`test_servo_order_at`](test/host/test_servo_order_at.c): The target a SERVO command carries (`servo_cmd_t`.at): the one of its press, and for an ARM that of its hold's beginning, on the whole SERVO screen.
- [`test_servo_orig`](test/host/test_servo_orig.c): The records of what servos held before a failed run (`shared/servo/servo_orig.c`).
- [`test_servo_orig_rand`](test/host/test_servo_orig_rand.c): The records of what servos held before a failed run (`servo_orig.c`), under runs, RESTOREs, typed values, DISMISS and restarts drawn at random, beside a model that knows which servo is which and what each one held.
- [`test_servo_page`](test/host/test_servo_page.c): The SERVO link page at the IOmcu: the frame rate and the sweep.
- [`test_servo_port_button`](test/host/test_servo_port_button.c): The PORT button over SERVO's output card: the choice of OUTPUTS and PROG PORT 1 to 4 over the left card on every function screen but the programmers', a pick as `SET_SERVO_TARGET`, and the TARGET lock that greys it and names itself in the alert band. With no output bound as SERVO PWM, the OUTPUTS entry opens OUTPUTS. The carrier's refusals and its pick are `test_prog_choice`'s.
- [`test_servo_power_view`](test/host/test_servo_power_view.c): The plot of what feeds the servo (`svs_power_view()`), the same on every SERVO function screen: LIVE, SWEEP and RUDDER on the SET row, KST and HITEC under their READY rows, TEST under the caps button, LIMIT RUN under its state lines, RUDDER AUTO right of ZERO and RESET MAX. Its legend reads volts, amps and watts in their traces' colours; a new reading repaints the plot and the rail line alone; on the rbmod carrier's programming port it and the rail line read the PROG 5V, `NO READING` and `--V --A` without a window, never the PD mini's values.
- [`test_servo_print_row`](test/host/test_servo_print_row.c): SERVO LABEL's PRINT row (`servo_label_rows.c`): two taps from every list that carries DUT NAME; each lock with its reason; a tap hands `print_ctl` the active servo's id and DUT NAME, 23 characters each with spaces; PRINT against PRINT AGAIN for a new, a picked, a scanned, a typed and a printed servo, and a printed servo picked again after another (the session's last 8 ids); the job's phase and progress, its verdict and every error's text on the row and the band; a print that ends while the list is shut keeps its verdict for the next visit. The bench is `servo_bench_rig.h`; the controller's view is handed in as the panel's glue does.
- [`test_servo_profile_live`](test/host/test_servo_profile_live.c): A SERVO function screen's lists as the bench goes live under them (`servo_lists.c`, `servo_settings_panel.c`): the profile a function opens (from LIVE's type pill, the RANGE row of LIMIT RUN's and RUDDER AUTO's READY cards, TEST's OUTPUT row) closes with every editor over it, its keypad, its choice list and its warning, and a value OK'd in the frame the bench arms is refused. LIMIT RUN's CURRENT keypad closes with its list, TEST's list's own keyboard and keypad with TEST's. The hub drives nothing: its profile takes an OK on an armed bench. The bench is `servo_bench_rig.h`.
- [`test_servo_rail`](test/host/test_servo_rail.c): The servo screen's tag row, the READY card's rail line and LIVE's current row under the supply and the INA3221 as the meter.
- [`test_servo_ramp`](test/host/test_servo_ramp.c): The ramp of a run's moves (`servo_ramp.h`).
- [`test_servo_rauto`](test/host/test_servo_rauto.c): AUTO end points (`servo_rudder_auto.h`): the run's flow.
- [`test_servo_rauto_ask`](test/host/test_servo_rauto_ask.c): RUDDER AUTO's asks (`servo_ask.h`) on the rig of `servo_rauto_rig.h`.
- [`test_servo_rauto_effect`](test/host/test_servo_rauto_effect.c): AUTO end points (`servo_rudder_auto.h`): which register moves which side, and writes held to their effect.
- [`test_servo_rauto_filter`](test/host/test_servo_rauto_filter.c): AUTO end points (`servo_rudder_auto.h`) on the IMU through its low-pass (`imu.h`): the surface of `servo_rauto_rig.h` read by an `imu_t` at 10Hz, the run fed the filtered angle, the IMU's still time and the settle allowance `imu_filter_settle_ms()` gives.
- [`test_servo_rauto_guard`](test/host/test_servo_rauto_guard.c): AUTO end points (`servo_rudder_auto.h`): the guards and the error paths.
- [`test_servo_rauto_hitec`](test/host/test_servo_rauto_hitec.c): AUTO on RUDDER on a Hitec servo (`shared/ui/servo_run/servo_rudder_auto_panel.c` through `servo_limit_seam.c` and the Hitec run seam `hitec_panel_run.h`): a D series servo landed within the tolerance, a D series side whose writes do not move it ending the run after 2 writes, a classic servo's 8-bit cells kept within what the servo takes, and the D series save and reboot inside a write's session, READY's SERVO and SUPPLY rows on both families, and the 5.0V every session asks.
- [`test_servo_rauto_kst`](test/host/test_servo_rauto_kst.c): AUTO on RUDDER through the SERVO screen and the programmer (`shared/ui/servo_run/servo_rudder_auto_panel.c`, `shared/servo/servo_rudder_auto.c`): a run on a KST servo on the programming port that programs both end points to the target, the pulse write and the backup before the first write, one session a write, a STOP ending it with every output off, and the refusals before a drive.
- [`test_servo_rauto_margin`](test/host/test_servo_rauto_margin.c): AUTO end points (`servo_rudder_auto.h`): the margin in the pulse length.
- [`test_servo_rauto_panel`](test/host/test_servo_rauto_panel.c): RUDDER AUTO's box: RUDDER AUTO's screen shows it in place of LENGTH, the drive buttons and the state lines, RUDDER's shows those; the box's places, ARM + START in the footer's middle slot; a hold that cannot begin says why and drives nothing; the rows show their settings; every string fits its field in both languages, the lines wrapped beside the side view, the sequence's steps and failures among them; the targets the side view draws. The run on a servo is `test_servo_rauto_kst.c`'s.
- [`test_servo_rauto_ramp`](test/host/test_servo_rauto_ramp.c): AUTO end points: its moves by the ramp (`servo_ramp.h`).
- [`test_servo_rauto_same`](test/host/test_servo_rauto_same.c): RUDDER AUTO without an ask gives the outputs it gave before the asks existed: over runs with random servos, linkages, stops and disturbances, every pulse, every switch of the bench and the supply, every step of the programmer and both files are the ones whose digests are recorded here.
- [`test_servo_rauto_search`](test/host/test_servo_rauto_search.c): AUTO end points (`servo_rudder_auto.h`): the limit search that opens every run (`servo_rudder_auto_search.c`).
- [`test_servo_rauto_seq`](test/host/test_servo_rauto_seq.c): RUDDER AUTO's HOLD 2s: ARM + START on the SERVO screen and the programmer (`servo_rudder_auto_panel.c`, `servo_ready.c`, `servo_start_seq.c`): on the rbmod carrier one hold switches PORT PWM and PROG 5V, reads them back, arms and starts; the read-back's 1000ms and ARMED's 500ms on the screen, each failure with every output off and its step named; the PD mini switched on where it feeds the servo; a tap that stops the sequence; READY's rows where the rig's bench gives them a value or a fix.
- [`test_servo_rauto_settle`](test/host/test_servo_rauto_settle.c): AUTO end points (`servo_rudder_auto.h`) on an IMU that creeps after each step, as the BWT901CL in 6-AXIS did on the bench of 2026-11-17 (RUDDR044, IMU filter 1, 100Hz): the settle rule of `servo_settle.h`.
- [`test_servo_rauto_verify`](test/host/test_servo_rauto_verify.c): AUTO end points (`servo_rudder_auto.h`): the verify pass after programming.
- [`test_servo_ready`](test/host/test_servo_ready.c): RUDDER AUTO's READY card (`servo_ready.c`, `servo_rudder_auto_ready.c`): every text of the start gate belongs to exactly one row, in both languages; on each bench state the gate's text is on its row and no row shows another row's; the hold refuses on the first red row and names it in the alert band; the rows ARM + START does itself read amber; the states sit on tags of one left edge; a tap on PORT opens the port list; every label and state fits its column; a press on a row ends on its release or a cancel; a tap on a red ZERO row names itself; the sequence's calls name each step and each failure and switch every output off.
- [`test_servo_ready_line`](test/host/test_servo_ready_line.c): The READY card's first line (`servo_ready_line.c`) on every SERVO function with a START: it says READY only where a press on START begins the hold, and else how many reasons there are and which one a tap mends.
- [`test_servo_ready_tags`](test/host/test_servo_ready_tags.c): The READY rows' tags (`servo_ready_tag.c`, `k_tags`): every text that can reach a row's state fits the row's 20 cells after its tag, in English and in German; the table's tags fit, and it holds only texts longer than a row; a red row shows the tag and keeps the whole text for the alert band.
- [`test_servo_repaint`](test/host/test_servo_repaint.c): The SERVO screen's moving horn as the frames draw it.
- [`test_servo_report_width`](test/host/test_servo_report_width.c): The servo test report's tables against the text viewer's row: 92 cells of the 10 x 20 face (`TEXT_VIEW_CELLS_NORMAL` in `shared/ui/include/files/text_view.h`).
- [`test_servo_restore`](test/host/test_servo_restore.c): SERVO's question after a programming port let go of a live output at its own set points: the operator's set points from before the session back onto it, YES or NO (`supply_screen_restore_offer()`, `servo_screen_asks_restore()`).
- [`test_servo_rudder`](test/host/test_servo_rudder.c): The control surface's geometry (`servo_rudder.h`): the trailing edge's travel L x sin(theta) and its inverse, the deflection from a zero wrapped at 180°, and the largest deflection each side.
- [`test_servo_rudder_flap`](test/host/test_servo_rudder_flap.c): RUDDER's side view of the surface (`servo_rudder_flap.h`): the places in RUDDER's area, the trailing edge at 0, ±45 and ±90°, an angle past ±90° held there, the whole flap inside the area at every degree from -90 to +90, and the drawing's colours and bounds.
- [`test_servo_rudder_panel`](test/host/test_servo_rudder_panel.c): SERVO's RUDDER task: the fifth tab, the readout in ° and mm, LENGTH, the buttons that drive 1000us, CENTER and 2000us only while ARMED, ZERO and RESET MAX, the angle source's state line, the knob, leaving to SAFE, the TARGET row the buttons drive, the guide's page and the strings in their fields.
- [`test_servo_rudder_steps`](test/host/test_servo_rudder_steps.c): SERVO's RUDDER task: the step keys -10us and +10us (`servo_rudder_panel.c`), on the card while SETUP > PANEL's Rotary knob is OFF or the knob does not answer; a tap moves the pulse 10us, a hold repeats at the shared rate (`ui_key_repeat()`), the pulse is held to TRAVEL and the pulse range as 1000us and 2000us are, nothing moves while SAFE, and the pulse stays after the release.
- [`test_servo_rudder_zero`](test/host/test_servo_rudder_zero.c): SERVO's RUDDER task: the AS5600's zero kept across a restart (`servo_rudder_panel.c`, `SET_RUDDER_ZERO_DEG` and `SET_RUDDER_ZERO_KEY`), dropped with another source; an IMU zero never saved.
- [`test_servo_run`](test/host/test_servo_run.c): The automatic test as the servo screen starts and reports it: the start line, the caps, the refusal and the encoder's angle columns.
- [`test_servo_run_api`](test/host/test_servo_run_api.c): `servo_run.h` with RUDDER AUTO and LIMIT RUN on the bench's own port, called without a SERVO screen (`servo_rauto_kst_rig.h`, `servo_run_rig.h`).
- [`test_servo_run_ask`](test/host/test_servo_run_ask.c): `servo_run.h`'s asks before a write (`servo_ask.h`), the family read from the servo, and what a result holds, on the bench's own port (`servo_run_bench_rig.h`).
- [`test_servo_run_carrier`](test/host/test_servo_run_carrier.c): `servo_run.h` on the rbmod carrier's PROG PORT 1 from SAFE with PORT PWM and the ports' 5V off, called without a SERVO screen (`servo_run_carrier_rig.h`): a SERVO screen entered, a release and a stop in the start's steps.
- [`test_servo_run_carrier_end`](test/host/test_servo_run_carrier_end.c): STOP RUN at any moment of a run of `servo_run.h`'s on the rbmod carrier's PROG PORT 1 (`servo_run_carrier_rig.h`).
- [`test_servo_run_carrier_stop`](test/host/test_servo_run_carrier_stop.c): The panel's STOP at any moment of a run of `servo_run.h`'s on the rbmod carrier's PROG PORT 1 (`servo_run_carrier_rig.h`).
- [`test_servo_run_center`](test/host/test_servo_run_center.c): `servo_run.h`'s CENTER on the bench's own port, and the warning of a TEST with ANGLE SOURCE NODE (`servo_run_bench_rig.h`).
- [`test_servo_run_code`](test/host/test_servo_run_code.c): `servo_run.h`'s reason codes: every reason of every engine has one, a person's under `SERVO_RUN_C_FAULTS` and an error's not, and no two reasons of one engine share a code but the ones that say the same.
- [`test_servo_run_family`](test/host/test_servo_run_family.c): `servo_run.h` with the family read from the servo, on the Hitec bench (`hitec_limit_panel_rig.h`): a classic servo behind a label that names Hitec.
- [`test_servo_run_faults`](test/host/test_servo_run_faults.c): `servo_run.h` with RUDDER AUTO and LIMIT RUN on the bench's own port: every fault in the start's steps and in every phase of a run (`servo_run_bench_rig.h`).
- [`test_servo_run_fine`](test/host/test_servo_run_fine.c): `servo_run.h`'s FINE CENTER on the bench's own port, with the modelled KST servo and its programmer (`servo_run_bench_rig.h`).
- [`test_servo_run_gaps`](test/host/test_servo_run_gaps.c): The SERVO screen's runs and the output encoder's gaps, as the panel hands the readings over (`servo_screen_encoder()`).
- [`test_servo_run_log`](test/host/test_servo_run_log.c): The panel's automatic log beside a servo run: the runs of `servo_run.h` on the rbmod carrier (`servo_run_carrier_rig.h`), with `main.c`'s `log_follow_runs()` modelled a pass every 10ms by `log_cadence_held()` and `log_cadence_wanted()`, from what `servo_screen_on_held()` tells.
- [`test_servo_run_node`](test/host/test_servo_run_node.c): `servo_run.h` with RUDDER AUTO and LIMIT RUN on a servo node port, called without a SERVO screen, judged by the node's IOmcu (`servo_run_node_rig.h`).
- [`test_servo_run_node_end`](test/host/test_servo_run_node_end.c): STOP RUN and another SERVO screen at any moment of a run of `servo_run.h`'s on a servo node port (`servo_run_node_rig.h`).
- [`test_servo_run_node_prep`](test/host/test_servo_run_node_prep.c): `servo_run.h` with `node_prep` on a servo node nobody set up (`servo_run_prep_rig.h`): one hold sets the port up, runs, and gives it back.
- [`test_servo_run_node_row`](test/host/test_servo_run_node_row.c): The bench under a start on a servo node port, from the 2s hold to the end of CENTER's row: the panel's link to its IOmcu, a fault on the band, the node and its IOmcu, each lost for 100ms or for good (`servo_run_prep_rig.h`).
- [`test_servo_run_node_stop`](test/host/test_servo_run_node_stop.c): The panel's STOP at any moment of a run of `servo_run.h`'s on a servo node port (`servo_run_node_rig.h`).
- [`test_servo_run_node_test`](test/host/test_servo_run_node_test.c): `servo_run.h` with TEST on a servo node port, which is SERVO NODE > TEST's run, called without a screen of either (`srvn_test_sim.h`, `servo_run_rig.h`).
- [`test_servo_run_node_words`](test/host/test_servo_run_node_words.c): `servo_run.h` with `node_prep` where a servo node port cannot be set up, or does not go back as it was (`servo_run_prep_rig.h`): the reason a person reads, the code beside it, and the bench after it.
- [`test_servo_run_pd_off`](test/host/test_servo_run_pd_off.c): `servo_run.h` with RUDDER AUTO and LIMIT RUN on the bench's own port: STOP RUN and another SERVO screen at any moment of the read session, whose CONNECT cycles the PD mini (`servo_run_bench_rig.h`).
- [`test_servo_run_power`](test/host/test_servo_run_power.c): The servo's power after LIMIT RUN (`shared/ui/servo_run/servo_run_power.c`): the OFF a run asks however it ends, what the page says of it by the readings, and the next start, whose own hold switches it on again. The bench is `kst_limrun_rig.h` with a PD mini or a supply from elsewhere; the rbmod carrier's PROG 5V is in `test_prog5v_leave.c`, a servo node's port in `test_servo_node_start.c`, RUDDER AUTO in `test_servo_rauto_kst.c`.
- [`test_servo_run_row`](test/host/test_servo_run_row.c): `servo_run_center_next()`: what one hold covers over several ports, on the rbmod carrier with a servo at PROG PORT 1 to 3 (`plane_batch_run_rig.h`).
- [`test_servo_run_search`](test/host/test_servo_run_search.c): A run that reads the maker from the servo, KST first and HITEC D next, with the errors of the panel's control task: on a rail of its own, on a PD mini and on the rbmod carrier's PROG 5V (`hitec_limit_panel_rig.h`, `kst_far.h`).
- [`test_servo_run_stop`](test/host/test_servo_run_stop.c): `servo_run.h` with RUDDER AUTO and LIMIT RUN on the bench's own port: the panel's STOP at any moment of a run that writes the servo (`servo_run_bench_rig.h`).
- [`test_servo_run_test`](test/host/test_servo_run_test.c): `servo_run.h` with TEST on the bench's own outputs, called without a SERVO screen (`servo_bench_rig.h`, `servo_run_rig.h`).
- [`test_servo_runlog`](test/host/test_servo_runlog.c): The run log of a bench ARMED from SERVO (SERVOnnn.CSV): the motor run's columns, with voltage, current, power, charge and energy taken from the supply's readings (`log_rail_t`) and the other columns from the bench.
- [`test_servo_runlog_cols`](test/host/test_servo_runlog_cols.c): A SERVO run's own columns (`log_writer_servo_row()`): the commanded pulse and the measured angle before `source`, each written only from a figure whose source is the row's, and voltage and current from the INA3221's window while an INA3221 channel is the servo rail's meter.
- [`test_servo_sbus`](test/host/test_servo_sbus.c): The SERVO screen on an S.BUS line: the S.BUS rows of LIVE's and SWEEP's lists only while the surface pins are bound as S.BUS or S.BUS FAST and TARGET is OUTPUTS; the servo ID of a command (settings S.BUS servo 1 to 8) and none for any other output; the frame counts on the heading's line in both languages.
- [`test_servo_scan`](test/host/test_servo_scan.c): `servo_scan_decide()`: a scanned line against the active servo (`servo_active.h`, PLAN-B 3.3).
- [`test_servo_settings`](test/host/test_servo_settings.c): What the SERVO screen's SETTINGS overlay decides: the profiles and the warning that applies a heli type or a rate above 60Hz, the note on the rate in force and the target, and the supply's PD MINI row on LIVE: its set point redrawn, its ON past 6.0V only through the HV warning.
- [`test_servo_settings_holds`](test/host/test_servo_settings_holds.c): SERVO's SETTINGS while a programmer session holds its port: the session owns its settings until LEAVE, so the footer's SETTINGS opens no page and names the hold.
- [`test_servo_settings_rows`](test/host/test_servo_settings_rows.c): The settings each SERVO function screen sets on itself (`servo_lists.c`, `servo_test_list.c`, `servo_test_ready.c`, `servo_drive_ready.c`): the profile opens in place from the type pill of LIVE, SWEEP and RUDDER, from the RANGE row of LIMIT RUN and RUDDER AUTO, from TEST's OUTPUT row and from LIVE's SETTINGS, on the row the tap names and on a SAFE bench only; TEST's RANGE row opens TEST's list on RANGE, the setting SWEEP's list sets; DWELL TIME is one setting on SWEEP and TEST; DUT NAME and REPORT are the hub's on TEST, DUT NAME on LIMIT RUN and RUDDER AUTO; TEST's LOG row switches USER LOGS and is refused under a run, and the lists of LIMIT RUN and RUDDER AUTO set the same setting. The bench is `servo_bench_rig.h`.
- [`test_servo_settle`](test/host/test_servo_settle.c): The settle rule's window (`servo_settle.h`).
- [`test_servo_source`](test/host/test_servo_source.c): Which meter measures the servo rail (`servo_source.h`): the conditions on their own, against facts written by hand, and through the whole chain of `sense_chain.h`: the modelled INA3221, the IOmcu's schedule and pages, and the panel's `sense_link`.
- [`test_servo_source_angle`](test/host/test_servo_source_angle.c): The SERVO screen's runs with ANGLE SOURCE IMU: the IMU's angle handed in as AS5600 counts (`servo_angle_enc()`), as the panel does it.
- [`test_servo_source_node`](test/host/test_servo_source_node.c): The SERVO screen's runs with ANGLE SOURCE NODE: the angle node's angle handed in as AS5600 counts (`servo_angle_enc()`), as the panel does it (`panel_ang_angle()`), named after the node with its own AXIS and SIGN.
- [`test_servo_start_seq`](test/host/test_servo_start_seq.c): ARM + START's steps (`servo_start_seq.h`): the order PORT PWM, supply, read-back, ARM, ARMED, run; the read-back's 1000ms and ARMED's 500ms either side of the limit; the part each failure names; a part already on not asked again; STOP; the step numbers; a step's time judged before what it reads; the checks judged on a reading after the parts; a rail read low judged at the read-back's end; the part a refusal names; FAILSAFE CLEAR first where the IOmcu's failsafe is latched, its 500ms either side of the limit, and a supply in the failsafe refused at once.
- [`test_servo_state_reset`](test/host/test_servo_state_reset.c): Each file that holds a part of the SERVO screens' state clears it at the screen's start (`svs_reset()`), and the ends of a run, a sweep and a hold clear theirs.
- [`test_servo_store`](test/host/test_servo_store.c): Servo configuration files on the card for a programmer named by a stem (`shared/logfile/servo_store.c`), with the Hitec programmer's stem HITEC and, in one case, the KST programmer's stem KST: names, the proposed name, saving without replacing, the sorted list and loading, over a directory held in memory.
- [`test_servo_supply`](test/host/test_servo_supply.c): What the servo screen does with the supply's output and set points when a run ends, the screen is left or a hold is asked.
- [`test_servo_sweep`](test/host/test_servo_sweep.c): The sweep: a servo driven through a square, a sine or a triangle.
- [`test_servo_sync`](test/host/test_servo_sync.c): Synchronising two servos on one surface, run against a modelled pair.
- [`test_servo_take`](test/host/test_servo_take.c): A labelled servo's numbering, `servo_take()`, over a card held in memory: Servos and `Servos/<id>` made on the way, each kind counted on its own from 000 to 999, the report sharing its CSV's number, a gap not filled, a file written since the walk stepped over, a kind at 999 full while the others count, a card without room, without a card, and a walk that fails.
- [`test_servo_target`](test/host/test_servo_target.c): The pins the servo screen says it drives: the target row, the target line and the port's pulse.
- [`test_servo_test`](test/host/test_servo_test.c): The automatic servo test against the servo model and the supply model: the run.
- [`test_servo_test_enc`](test/host/test_servo_test_enc.c): The automatic servo test with the output encoder.
- [`test_servo_test_judge`](test/host/test_servo_test_judge.c): The automatic servo test against the servo model and the supply model: the judging of a move and of a reading.
- [`test_servo_test_list`](test/host/test_servo_test_list.c): TEST's SETTINGS list (`servo_test_list.c`): the live line of each heading, the rows that lock and the reason each gives, HV SERVO's value and step, and SAVE and DISCARD. The screen and its fixtures are `servo_rig.h`, the bench `servo_bench_rig.h`.
- [`test_servo_test_panel`](test/host/test_servo_test_panel.c): What the SERVO screen's automatic test decides: TEST's ARM + START hold, the ways a run ends, its faces, and a run on the servo rail's meter.
- [`test_servo_test_ready`](test/host/test_servo_test_ready.c): TEST's HOLD 2s: ARM + START and its READY card (`servo_test_ready.c`, `servo_ready.c`, `servo_start_seq.c`): every text of TEST's gate belongs to exactly one row; from SAFE one hold arms the bench and starts the run; ARMED has 500ms and a refused ARM ends with every output off, naming ARM; a press on the hold during the steps ends them; the run takes the settings the hold fired on; a second finger opens nothing under the hold; a refused hold names its row; a PD mini off on a rail fed from elsewhere refuses the hold, naming PD MINI; a step past 6.0V starts from SAFE only through the HV warning; and TEST's SETTINGS list opens on SAFE only, closes as the bench arms, locks the rows that do not apply and puts the stored values back on DISCARD. A row outside the card has no state; the METER and PD MINI rows name the panel's model; PD MINI shows SUPPLY's SET A and a tap types it through SUPPLY's keypad and question, never under the steps, a run or a held supply; a port's PORT PWM off reads amber on SAFE and red on ARMED; ARM reads ARMING while the steps wait; a tap on a row takes its fix (the port list, the list at STEPS, the HV warning) or names it in the band, and does nothing under a run or the steps; a row that turns red under the hold drops it and under the steps ends them, every output off; a press outside the hold or beside another is not the hold's. The bench is `servo_bench_rig.h`.
- [`test_servo_test_replay`](test/host/test_servo_test_replay.c): The automatic servo test against recorded runs on the bench.
- [`test_servo_test_win`](test/host/test_servo_test_win.c): The automatic servo test on the INA3221's CH1 windows: the endings and the files, by hand.
- [`test_servo_test_win_chain`](test/host/test_servo_test_win_chain.c): The automatic servo test on the INA3221's CH1 windows, through the chain.
- [`test_servo_test_win_read`](test/host/test_servo_test_win_read.c): The automatic servo test on the INA3221's CH1 windows: what a window reads, by hand.
- [`test_servo_trim_keypad`](test/host/test_servo_trim_keypad.c): SERVO > SETTINGS > TRIM's keypad, on the hub's list: a tap on TRIM opens a signed keypad of -200 to +200us; OK puts the value on the 5us steps of "-" and "+" and sends the pulse at once, as a step does, with the dial untouched; a value past the range is refused; CANCEL, the home tag and a STOP change nothing.
- [`test_servo_two_drags`](test/host/test_servo_two_drags.c): Two fingers on SERVO's LIVE task: one on the dial and one on SPEED, each drag its own contact's. A second finger leaves the first one's drag running; a DOWN with a drag's own track id ends that drag, whose release went missing, and no other.
- [`test_servo_two_drags_sweep`](test/host/test_servo_two_drags_sweep.c): A dial drag and a second finger on SWEEP's task: SWEEP pressed by another finger takes the horn from the drag, so the dragging finger's travel after it commands no position and leaves the sweep running, and a change of SPEED restates the sweep.
- [`test_servo_workbench`](test/host/test_servo_workbench.c): SERVO's function screens as a workbench: what each shows, the home tag's levels, the run cards' lines, the caps button and the knob on each screen.
- [`test_setlist`](test/host/test_setlist.c): The settings list (`ui_setlist.h`) with a host of its own: SETUP's geometry without headings (64px rows at a 70px pitch, keys of 56 x 48px), the 40px pitch of a heading, a key's step and its repeat, a drag that scrolls and steps nothing, the keypad and the host's `typed()` and `range()`, a custom row's step, tap and choice list, RESET of the list's own settings only, SAVE's states, the leave warning with STAY and DISCARD, and a locked row.
- [`test_setting_keypad_eq`](test/host/test_setting_keypad_eq.c): Every value the "-" and "+" keys reach on a row that opens a setting's keypad, typed on the keypad: the stored float equals the stepped one bit for bit.
- [`test_settings`](test/host/test_settings.c): The settings model: schema, clamping, stores, observers and the theme.
- [`test_settings_backup`](test/host/test_settings_backup.c): The settings files on the card (`shared/settings/settings_backup.c`) over a folder in memory: SAVE SETTINGS' file, the rotation of the automatic copies, a full card, a card that takes no file, no card, the list, the CRC-32 it takes of each file up to `SF_FILE_MAX` bytes and the newest copy, a read, and a request that waits while the card's job lock is held by FILES or a write of the Wi-Fi page.
- [`test_settings_carrier`](test/host/test_settings_carrier.c): SETUP on a board that solders its pins, the rbmod carrier (`shared/settings` `settings_fix()`, `shared/ui` `ui_board.c`).
- [`test_settings_file`](test/host/test_settings_file.c): The settings as a text file (`shared/settings/settings_file.c`): every setting and string out and back, the header and its versions, the lines a load refuses with their codes and line numbers, and what a load puts in force.
- [`test_settings_folders`](test/host/test_settings_folders.c): SETUP > SD CARD's two log folders: a row each under the two switches, a tap on it opens the keyboard in folder mode, OK sets the folder as an edit, a refused OK and CANCEL keep the folder in force, SAVE keeps it, and the warning on leaving names both strings.
- [`test_settings_gesture`](test/host/test_settings_gesture.c): SETUP under touch: scrolling, key repeat and the gestures the tracker feeds the router.
- [`test_settings_grid`](test/host/test_settings_grid.c): The number rows' grid: every row walked from end to end with the +`/-` keys lands on its max, its min and its default to the bit, and each step changes the text the row shows.
- [`test_settings_keypad`](test/host/test_settings_keypad.c): SETUP's keypad: a tap on a number's value opens it; OK sets the value through `settings_set()`, the call a "-" or "+" step ends in, so SAVE keeps what a step would have kept; a value outside the range, or one the steps never reach, is refused with the keypad open, the second with its reason in place of the range until the next key; a value between two steps is stored on the nearer and a notice names it; CANCEL, the home tag and STOP change nothing. The helper every setting's keypad uses (`ui_setting_keypad.h`) is held here too.
- [`test_settings_leave`](test/host/test_settings_leave.c): The stored copy of the values, DISCARD and the warning on leaving SETUP.
- [`test_settings_lend`](test/host/test_settings_lend.c): `settings_lend()`: values a run reads in front of the person's own, which no save, reset or edit touches meanwhile.
- [`test_settings_nvs`](test/host/test_settings_nvs.c): The panel's settings in NVS (`settings_nvs.c`) with the power cut after every write of a save that moves the port numbers.
- [`test_settings_panes`](test/host/test_settings_panes.c): SETUP's split panes (`settings_panes.c`): SENSORS and WIRELESS, each call handed to its own pane, a category without one and a pane out of range answered with nothing; a power node view that changes repaints SETUP, the same view does not.
- [`test_settings_pins_hub`](test/host/test_settings_pins_hub.c): The sensor bus pins, the PD mini's pins and the hub of tiles.
- [`test_settings_rows`](test/host/test_settings_rows.c): SETUP's layout at 1024 x 600: the rig's figures held to the screen's, every target at least `UI_TAP_MIN`, six whole rows in the pane, every row's name, help line and value inside its row in both languages, every row reached by a scroll, a list of more than two panes ended by a heading and its rare rows, the shortest list with no scroll and no bar, the longest scrolled to its last row, and the warning's answers clear of the alert band.
- [`test_settings_sbus`](test/host/test_settings_sbus.c): The two S.BUS scales: `sbus_in_scale` (the RECEIVER screen's, in no category) and `sbus_out_scale` (the SERVO list's S.BUS scale row), their keys, ranges and order, which is `protocols/sbus`'s `sbus_scale_t`.
- [`test_settings_screen`](test/host/test_settings_screen.c): The SETUP screen: keys, the SAVE and RESET buttons, save failures and held values.
- [`test_settings_sensors`](test/host/test_settings_sensors.c): SETUP > SENSORS' settings: the INA3221 parts' rows of the schema, a shunt's 0 below 5.0mOhm, the seeds from the one INA3221 of 0.21, the map the rows make (`settings_sensors.h`), and which rows SETUP lists (`sensors_rows.h`).
- [`test_settings_stall`](test/host/test_settings_stall.c): The AUTOMATIC TEST's Stall threshold (`SET_SERVO_STALL_A`): 1.50A as shipped, and a stored value loads as stored.
- [`test_shapes`](test/host/test_shapes.c): The shapes of the panel's screens (`ui_shapes.c`): a card has its top left and its bottom right corner cut, a key four round ones, a neutral key an edge in the light theme, a choice of a few one raised part and no cyan face, a plot's line its width, and the marks stay clear of the corners.
- [`test_shot`](test/host/test_shot.c): The screenshot: the 1000ms hold on the band's empty part, and the capture and its one picture.
- [`test_shot_file`](test/host/test_shot_file.c): A screenshot on the card: the folder made, the next number, the name rules and every failure leaving no file of the real name.
- [`test_shot_popup`](test/host/test_shot_popup.c): The screenshot's gate and its popup against the bench, the screen and the card.
- [`test_slider_fingers`](test/host/test_slider_fingers.c): The slider's drag and its contacts (`ui_slider.c`): a drag is the contact's that began it, a second finger leaves it running, and a value set from outside during a drag re-anchors it at the finger.
- [`test_sprog`](test/host/test_sprog.c): The servo programmers' frame (`sprog.c`): the presses, the row holds and their due, the step keys' repeat, STOP from any contact, the tabs and the editors' results, on the fake brand of `sprog_rig.h`.
- [`test_sprog_draw`](test/host/test_sprog_draw.c): The servo programmers' frame (`sprog_draw.c`): the flow of the rows, the head, the notes and their pager, the lists of 2 to 7 entries, the files list, the rows' controls and the hold page, on the fake brand of `sprog_rig.h`.
- [`test_sprog_page`](test/host/test_sprog_page.c): The servo programmers' frame's page builder (`sprog_page.c`): the lines and their room, the groups that fold into "and n more", the fit at the 28px pitch and the parts of a page too long for one, on the fake brand of `sprog_rig.h`.
- [`test_srv_accept`](test/host/test_srv_accept.c): The panel's own ACCEPT ask and its rail packet ask (`srv_accept.h`) over the scripted node of `srv_rig.h` and the bench's one state (`bench_pair.h`, `srv_pair.h`).
- [`test_srv_bond`](test/host/test_srv_bond.c): The panel's bond with the servo node (`shared/ui/node_link/srv_bond.c`).
- [`test_srv_log`](test/host/test_srv_log.c): The servo node's log (`shared/ui/node_link/srv_log.c`): when RSRVnnn.CSV runs, its header and rows, its gaps, the logger's word, and LOGS reading the file back (`shared/logfile`).
- [`test_srv_node`](test/host/test_srv_node.c): The servo node's controller on the panel (`srv_node.h`): the servo role's handler on the rcnode central, over a scripted host stack and node.
- [`test_srv_node_bond`](test/host/test_srv_node_bond.c): The servo node's controller on the panel without and with a bonded link (`srv_node_bonded()`, `srv_node.c`), over the scripted node of `srv_rig.h`.
- [`test_srv_node_held`](test/host/test_srv_node_held.c): A person's completed 2s hold for an ON or a set point as the panel's controller gives it to the node (`srv_node_held()`, `srv_node_go.c`), the requests that carry its number (`srvn_req.h`), and a run's end that did not arrive, over the scripted node of `srv_rig.h`.
- [`test_srv_node_off`](test/host/test_srv_node_off.c): An OFF the servo node does not take (`srv_node.h`, `SRV_OFF_LATE_MS`), over the scripted node of `srv_rig.h`.
- [`test_srv_node_pw`](test/host/test_srv_node_pw.c): The servo node's controller (`srv_node.h`): the rail packet asked for while SERVO NODE wants it, once a link, and a node that refuses it; a rail trip on the frames owes SAFE and every OFF and drops the ONs owed; SERVO NODE's requests (`srvn_req.h`) handed to the controller as its own calls; TEST's ARM written with SURFACE only.
- [`test_srv_node_tun`](test/host/test_srv_node_tun.c): The page tunnel in the servo node controller's write scheduler (`srv_node.c` with `srv_tun.h`), over the scripted node of `srv_rig.h`: a `SRV_TUN` goes in a KEEPALIVE's place, stamped with its flags and clock at the send, only while the panel passes and the stream runs; the KEEPALIVE's cadence holds while batches run at a 60ms and a 100ms write time; a STOP keeps a queued batch back; the link's end mid- batch.
- [`test_srv_node_win`](test/host/test_srv_node_win.c): The servo node's controller on the panel with the channel stream (`srv_node.h`, `srv_win.h`): WINREP, the KEEPALIVE with the panel's clock, the stream's loss while ARMED, and the channel writes of the SERVO NODE screens, over the scripted node of `srv_rig.h`.
- [`test_srv_pair`](test/host/test_srv_pair.c): The servo node's controller as the bench's one state sees it (`shared/ui/node_link/srv_pair.c` with `srv_node.c` on the scripted node of `srv_rig.h`): an ARM asked of the controller by another caller is dropped before it goes and handed to the pair, the pair's own ARM goes once with its roles, `SRV_ACCEPT` goes once and is dropped by a stop or a SAFE, the frame's events reach the pair once, and a local stop (the link to the local IOmcu lost while ARMED) owes the node its `SRV_STOP` first.
- [`test_srv_thr`](test/host/test_srv_thr.c): The panel's THROTTLE and BENCH subscription to the servo node (`shared/ui/node_link/srv_thr.c`) through its controller (`srv_node.c`) on the scripted node of `srv_rig.h`, and the panel's writes judged by the node's own throttle rules (`firmware/node/main/servo_ble/node_srv_thr.c`, `node_srv_policy.c`).
- [`test_srv_tun`](test/host/test_srv_tun.c): The panel's end of the servo node's page tunnel (`shared/ui/node_link/srv_tun.c`): writes of up to 18 frames, answers by tag, the 1000ms limits, BUSY, DROPPED, CLOSED, a NACK, a STOP and the link's end.
- [`test_srv_win`](test/host/test_srv_win.c): The servo node's channel stream on the panel (`shared/ui/node_link/srv_win.c`): the slices of a long notification joined, and the model the SERVO NODE screens read.
- [`test_srv_win_page`](test/host/test_srv_win_page.c): The panel's joiner of a long STREAM notification (`shared/ui/node_link/srv_win.c`) on `RCNODE_T_SRV_PAGE` (`rcnode_sub.h`), 14 + 2n bytes: its length taken from the register count in byte 10, at n = 0, at the most one slice holds (13, 40 bytes), one past it (14, 42 bytes), at the most (32, 78 bytes), and with a corrupt count: over 32, or a count that names fewer bytes than the notification carries.
- [`test_srvn_bus`](test/host/test_srvn_bus.c): SERVO NODE > BUS's model (`srvn_bus.c`): the rows per binding, the skips of READ ALL 9 (a BEC, its state not known, a throttle, no switch, no programming port), and the sequence against a model of the two programmers and the node's ports: one port on at a time, KST then HITEC D, the ports on at the start switched off first, the waits at `1999/2000ms` (the feed), `999/1000ms` (a port's OFF) and `29999/30000ms` (a step), LEAVE on the press, every STOP, link loss and late end with all off, a second port on beside the one read ending it with all off, SERVO's target put back, and a wrap of the ms clock.
- [`test_srvn_bus_tab`](test/host/test_srvn_bus_tab.c): SERVO NODE > BUS's tab (`srvn_bus_tab.c`, `srvn_bus_draw.c`) through the router, against `srvn_test_sim.h`'s model of the node and the KST and HITEC models fed as the control task feeds them: READ ALL 9 after its 2s hold, refused with its reason (no snapshot, a programmer not idle, the node not SAFE, a STOP, no rail state, board 3, the target locked); the question before it switches node ports off, its CANCEL and its hold; LEAVE on the press with 2 and 3 contacts down; a STOP and the link's end with all off; SERVO NODE left; SERVO's target put back; the foot row's KST, HITEC, ESC WIRE and YGE; the rows drawn.
- [`test_srvn_draw`](test/host/test_srvn_draw.c): SERVO NODE's drawing (`srvn_draw.c`, `srvn_tabs.c`) through the router onto the host framebuffer: every tab and the channel view of each channel, in the states the node reports (ARMED, SAFE, an ARM asked, the rail off, starting, at its set point and tripped), with values stale, without a window, without a link, with the source list open and with a hold running. Each picture differs from the one before its change and paints the panel. The node is `render_srvn.c`'s servo node(9x); its views are posed as the screenshots are.
- [`test_srvn_glog`](test/host/test_srvn_glog.c): SERVO NODE's GRAPH and LOG tabs through the router: the traces fed from the view's packet ring at 20 and 10 packets a second, a lost window as a break, the traces cleared when the node goes; GRAPH's span, quantity, scale, RESET PEAKS and tiles; the log started by ARM and ended by SAFE, START LOG and STOP LOG (on the press, also as a second finger over a held hold), USER LOGS off, the card's word ending a log, GRAPH gated until a file is closed; and the layout: every part in the body, a finger tall, none over another.
- [`test_srvn_graph`](test/host/test_srvn_graph.c): SERVO NODE's traces (`shared/ui/servo_node/srvn_graph.c`) and the stream's packet ring (`srv_win_next()`).
- [`test_srvn_model`](test/host/test_srvn_model.c): What SERVO NODE reads from the node's view (`srvn_model.h`): the freshness of the figures, the rail's state, the powered and live channels, the gates and their texts, the node's refusals in words in both languages, the fault's words, the footer's line and the stream's rate for the screen's state.
- [`test_srvn_off`](test/host/test_srvn_off.c): SERVO NODE's OFFs (`srvn_gate.c`, `srvn_screen.h`) through the router: each goes out on the press also while the node is linked and sends no frame, and names its reason without a link; leaving then sends SAFE unless the node was seen SAFE; an OFF always fits the queue and undoes the ONs in it; an OFF, a trip, a STOP and an OFF pressed on the node end the running holds.
- [`test_srvn_screen`](test/host/test_srvn_screen.c): SERVO NODE (`srvn_screen.h`) through the router: the hub's ninth tile opens it, grey without a node; the tabs; every ON a 2s hold that sends nothing on an early release or without its gate; every OFF on the press, also as a second finger over a held hold; a lower set point at once, a raise while the rail is on after its hold; the source list while SAFE only; the node's refusals and a trip in the alert band; leaving sends SAFE; the stream's rate; the layout: every part inside the body over the footer, the buttons a finger tall, and no two parts of one view overlapping.
- [`test_srvn_test`](test/host/test_srvn_test.c): SERVO NODE > TEST's engine (`srvn_test.c`, `srvn_test_report.c`): the run against `srvn_test_sim.h`'s model of the node that takes the run's requests, at its limits: the default channel list (switch, no BEC, no throttle); the rail at the step under 3000ms and the error at 3000ms; 50mV from the step; SAG LIMIT 0.50V with a sag of 0.49V and 0.50V and SAG LIMIT OFF; a stall on one channel ending the whole run, the node's stall stop and the panel's own two windows past the node's rule; late window gaps at `149/150ms`, a second at 9999ms and 10000ms, a gap of 300ms; the node's card closed and its 11000ms; PREP's 3000ms; the sources as they were after the run; NOT MEASURABLE, FAIL and the brown-out walk; the files' lines in their order, the rows a full ring drops, the report's ABORTED line for every end. The tab is `test_srvn_test_tab.c`'s.
- [`test_srvn_test_ends`](test/host/test_srvn_test_ends.c): SERVO NODE > TEST's engine at the edges the review found (`srvn_test.c`, `srvn_test_report.c`), against `srvn_test_sim.h`'s model of the node: the 9-channel CSV header whole; windows stamped before a phase, POWER or a step's set point; a command lost on the way; the sag of a step cut short; brown-out voltages not reached and BACK's level at its voltage; the stall row against a negative current, a window without samples and a lost packet; the render watchdog's states; a 0mV reading; the ports outside a run switched off before the shared rail changes.
- [`test_srvn_test_link`](test/host/test_srvn_test_link.c): SERVO NODE > TEST's engine (`srvn_test.c`) through the panel's node controller (`srv_node.h`) and a link whose writes each take a given time: the rail, the ports, the stall rule and the commands of a run reach the model of `srvn_test_sim.h` when the node takes them.
- [`test_srvn_test_tab`](test/host/test_srvn_test_tab.c): SERVO NODE > TEST's tab (`srvn_test_tab.c`, `srvn_test_draw.c`) through the router, against `srvn_test_sim.h`'s model of the node: START after its 2s hold, STOP TEST on the press with 2 and 3 contacts down, the refusals with their reason, the choices kept while a run goes, the HV hold, the lists, the commands' mailbox, the files and errors handed to the panel, and no RSRV log beside a run.
- [`test_srvn_test_words`](test/host/test_srvn_test_words.c): The state line of SERVO NODE > TEST's card over a whole run, read back from the pixels (`srvn_test_tab_rig.h`): the step's voltage, the phase and the port that moves.
- [`test_start_clear`](test/host/test_start_clear.c): The panel's CLEAR (`start_clear.c`), and what waits for it.
- [`test_start_reason`](test/host/test_start_reason.c): Why the panel started (`start_reason.h`): the word and the log line of every reason, which starts raise an alert, both languages, and the line owed to the card: no card at first, a card that refuses it, a card taken out in between, the reason kept over the restart for the radio, and the alert that waits for the splash and for another alert.
- [`test_stop_hold`](test/host/test_stop_hold.c): The band's STOP, stop and reset, on the render side: a touch on an unlatched STOP is a stop and nothing more, a hold of 2s on a latched one asks for the reset once, an early release shows the hint and asks nothing, and the latched button reads STOPPED - HOLD 2s TO RESET, red in a light frame, with the armed chip reading STOP. Through the router, as the panel feeds it.
- [`test_stop_latch`](test/host/test_stop_latch.c): The panel's STOP, its stop and its reset: one touch latches it, a hold of 2s on one unbroken contact asks for the reset, and the reset machine walks LATCHED, `HOLD_DONE`, ASKING, CONFIRMED, RESUMED, `CLEAR_WRITTEN` and UNLATCHED. The machine's states and times: which hold counts, the 500ms floor from the STOP, the events' age and the clock's wrap. What the reset waits for and gives back is in `test_stop_latch_confirm.c`.
- [`test_stop_latch_confirm`](test/host/test_stop_latch_confirm.c): The reset of the panel's STOP from the IOmcu's confirmation on: the heartbeat is given back only once every served page and this end read off, CLEAR is written once after it, `LINK_FAULT_HEARTBEAT` stays hidden until the line is trusted again, and the STOP's alerts leave the band with the reset. The machine's states and times are in `test_stop_latch.c`.
- [`test_storage`](test/host/test_storage.c): The panel's SD card mount (`firmware/panel/components/storage/storage.c`) over the ESP-IDF calls of `storage_stub/esp_fake.h`.
- [`test_storage_swap`](test/host/test_storage_swap.c): A card taken out, swapped or put in while the panel runs (`firmware/panel/components/storage`), over the slot of `storage_stub/storage_fake.c`.
- [`test_sumd`](test/host/test_sumd.c): SUMD (Graupner HoTT), fed the byte streams a receiver and a noisy line produce.
- [`test_supply`](test/host/test_supply.c): Host unit tests for the supply model and a supply run's CSV rows.
- [`test_supply_boot`](test/host/test_supply_boot.c): The IOmcu's start-up switches a PD mini left on off before anything else.
- [`test_supply_cycle_esc`](test/host/test_supply_cycle_esc.c): The PD mini over a session of programming over the ESC signal wire: `esc_port.c` (`ESC_WIRE`), `esc_link.c` and `esc_prog.c` on the supply of `supply_cycle_rig.h`.
- [`test_supply_cycle_hitec`](test/host/test_supply_cycle_hitec.c): The PD mini over the Hitec programmer's power cycles, both series, and SERVO left at any time of them: `hitec_panel.c`, `hitec_prog.c`, `hitec_link.c`, `hitec_port.c` and the servo of `hitec_sim.h` on the supply of `supply_cycle_rig.h`.
- [`test_supply_cycle_kst`](test/host/test_supply_cycle_kst.c): The PD mini over the KST programmer's power cycles, and SERVO left at any time of them: `kst_panel.c`, `kst_prog.c`, `kst_link.c`, `kst_port.c` and the servo of `kst_sim.h` on the supply of `supply_cycle_rig.h`.
- [`test_supply_cycle_yge`](test/host/test_supply_cycle_yge.c): The PD mini over a session of programming for YGE ESCs: `yge_port.c` (`YGE_PROG`), `yge_link.c` and `yge_prog.c` on the supply of `supply_cycle_rig.h`.
- [`test_supply_hold`](test/host/test_supply_hold.c): The SUPPLY page's hold of the panel's OFF for a programming port's write (`shared/outputs/supply_page.c`, protocol 4.31).
- [`test_supply_keep`](test/host/test_supply_keep.c): A programming port's ON that an error leaves to the port (`supply_link_keep()`, for an IOmcu older than link 4.31): the panel's half of the SUPPLY link page asks what the page held at its last read, writes no OFF over it and does not refuse it again until the port lets go; and nothing is left to a port the link cannot name.
- [`test_supply_layout`](test/host/test_supply_layout.c): SUPPLY at the 1024 x 600 sizes: OUTPUT OFF is a finger tall, in the footer's middle slot, acts where it is drawn and lies above the alert band; every control a finger taps is `UI_TAP_MIN` tall from its first row to its last; a finger that misses OUTPUT OFF changes nothing; no text of LIVE, TABLE, the SETTINGS list, the keypad or the question reaches the alert band, in English or German at the longest texts.
- [`test_supply_link`](test/host/test_supply_link.c): The panel's half of the SUPPLY link page, against the IOmcu's half.
- [`test_supply_link_again`](test/host/test_supply_link_again.c): The write that asks the IOmcu for a failed save again (`supply_link_again()`), against the IOmcu's half of the SUPPLY page: the page's own wiring, once a press, with the settings' wiring refused, and only with the output off and no port on the page.
- [`test_supply_on_grey`](test/host/test_supply_on_grey.c): SUPPLY's OUTPUT ON is green only where its press begins a hold: with no reading of the PD mini, or a programming port holding the supply, it is grey, the press puts the reason in the alert band and no ON is asked. OUTPUT OFF stays red and acts on the press either way.
- [`test_supply_own`](test/host/test_supply_own.c): The supply's owner, its commands and the ports that hold it (`supply_own.h`), by themselves: no screen, no link.
- [`test_supply_page`](test/host/test_supply_page.c): The SUPPLY link page at the IOmcu.
- [`test_supply_pdmini`](test/host/test_supply_pdmini.c): SUPPLY's SETTINGS list, the PD mini's rows under their heading: enable, TX, RX and baud. A change applies at once and SAVE keeps it; no row takes a press while the output is on or an ON is on its way, while a programming port holds the supply or while the bench is ARMED, so a mistaken pin cuts no live supply, and the band says why. The list opens with the output off only and closes when it goes on. A reset of the supply's category leaves the wiring. The stored keys load unchanged. The SIMULATED line opens the list at the PD mini's heading.
- [`test_supply_refused`](test/host/test_supply_refused.c): The way out a refused supply ON names (`supply_link_refused_by()`) against the IOmcu that refused it and the panel's STOP (`failsafe_rig.h`).
- [`test_supply_screen`](test/host/test_supply_screen.c): What the supply screen decides: the switch's hold and tap, the set points and their snapping, and what a stop, a touch loss and a leave leave behind. The task strip, the settings, the home tag and the redraws are in `test_supply_screen_*.c`.
- [`test_supply_screen_draw`](test/host/test_supply_screen_draw.c): The supply screen's trace and redraws, a press that lost its release and the header's pins: where a run's trace starts and stops, and that no stale pixel stays in either buffer.
- [`test_supply_screen_home`](test/host/test_supply_screen_home.c): The supply screen's drags, the home tag and the supply held by a programming port: what each ends, answers or draws dimmed.
- [`test_supply_screen_tasks`](test/host/test_supply_screen_tasks.c): The supply screen's footer SETTINGS and the list it opens, and its question: the caps and the start values, a change to a live output, and the keypads.
- [`test_supply_stop_fingers`](test/host/test_supply_stop_fingers.c): SUPPLY's stops act on the press, whatever other fingers hold: OUTPUT OFF and PROG 5V OFF switch off as the contact comes down, the only contact on the glass with track id 1, 2 or 3, or a further one while one contact holds the screen's press and others rest on the glass. A slide off the button and a touch loss ask nothing more and take nothing back. The press held stays its contact's; a drag on a set point's track under OUTPUT OFF ends there.
- [`test_supvan_frame`](test/host/test_supvan_frame.c): `protocols/supvan`'s frames: the 16-byte command against the station report's layout; the answer joiner with H0's 61-byte `RETURN_MAT` answer split 20 + 20 + 21 and fed one byte at a time, leading noise, a length out of range that resyncs, two answers in one piece and the report's 26-byte 0xF0 answer; the status bits one by one and the order of their errors; H0's idle and printing status answers; the material record's offsets in H0's answers before and after the print, its shortest length and the roll limits at both ends.
- [`test_supvan_job`](test/host/test_supvan_job.c): `protocols/supvan`'s job against the simulated printer (`sv_sim.h`): the whole PRINT sequence in order with its parameters, the fragments' spacing and the pause; the stream the printer joins; QUERY alone; the label counter's verdicts (295 to 294, 295 three times, 294 on the second read, a changed UID, a count that jumps); the roll's checks; busy for 4.9s and 5.1s; a start refused; the clock's wrap.
- [`test_supvan_job_ends`](test/host/test_supvan_job_ends.c): `protocols/supvan`'s job against the simulated printer (`sv_sim.h`) where it ends early: each of the 7 error flags before START and during step 11; no answer at each step; a write refused and a write lost; an abort at each of steps 4 to 11 sends `STOP_PRINT` once, and none before START or in step 12; the link down at each step, with and without its return inside 5s, and both counter verdicts after it; `STOP_PRINT` refused, lost and cut by the link.
- [`test_supvan_page`](test/host/test_supvan_page.c): `protocols/supvan`'s pages: the 40 x 30mm label's 224 columns as 3 print buffers of 84, 84 and 56 columns, byte for byte against `test/host/fixtures/supvan/label-bufs.bin`, with the page flags on the first and the last; 1, 84 and 85 columns; the checksum's 256-byte block at its edge; the data frames of label.lz against label-dataframes.bin; the captured commands of label-frames.bin against `sv_cmd_build()`, BULK and `BUF_FULL` with the stream's frame count, length and speed; the frame count at 1, 500, 501 and 255 frames; the speed byte at each threshold.
- [`test_tca9554`](test/host/test_tca9554.c): The TCA9554 `I/O` expander's register codec (`shared/sense/tca9554.c`), as the Waveshare ESP32-S3-Touch-LCD-1.85 uses it: P0 the touch reset, P1 the display reset, P2 the microSD card's chip select.
- [`test_text`](test/host/test_text.c): The string tables: every language complete, every format converting what the English converts, every string inside the field it is drawn in, every pin named "GPIO 13", and the language following `SET_LANGUAGE`.
- [`test_text_buf`](test/host/test_text_buf.c): The text buffer of the viewer and the editor: loading at the limits and refusing past them, line ends of every kind, the BOM, tabs and wrapping, UTF-8 units against `gfx_utf8_next()`, the cursor, typing through the gap to the cap, the edits that join or split line ends, the index after random edits against a fresh load, and serialising what was loaded.
- [`test_text_formats`](test/host/test_text_formats.c): The format strings of `ui_text.def` against their declared fields, as the panel shows them: formatted with the widest arguments their callers pass.
- [`test_text_hl`](test/host/test_text_hl.c): The highlighter: each rule at its edges, the units against the report formats of `ui_text.def`, the servo test's report in English and German line by line (passed, failed and aborted runs), an ESC profile of record as JSON, CSV, and the span room running out.
- [`test_text_hl_limrun`](test/host/test_text_hl_limrun.c): The highlighter on the limit run's report and on the KST files the programmer writes and a person edits.
- [`test_textkey_cursor`](test/host/test_textkey_cursor.c): The cursor of the file-name keyboard: typing at it, DEL before it, "<-" and "->" one character at a time, the most a name takes, CLR and an empty name, a tap in the field, the window of a long name, the start before the extension, the bottom row and its face, and the keyboards that keep no cursor.
- [`test_textkey_editor`](test/host/test_textkey_editor.c): The text keyboard's editor mode: four rows of keys fill the area with no digit row, the bottom row is ENTER, SPACE, "<-", "->" and DONE, every key answers what it was, the four layers type every printable character, the digits one key away, and a second contact is ignored.
- [`test_textkey_see`](test/host/test_textkey_see.c): The text editor's see-through keyboard: SETUP > PANEL's Keyboard see-through, its three steps, its default, what a save and a restart keep and what a stored value off the list becomes; and the keyboard drawn see-through, the share of what is behind that shows through its keys and gaps, its labels opaque, its corners those of the opaque keys.
- [`test_tmp1075`](test/host/test_tmp1075.c): The TMP1075's codec and its two reads (`shared/sense/tmp1075.c`), against a modelled part (`fake_ina.h`).
- [`test_tone`](test/host/test_tone.c): The tone detector (`protocols/phase_tap/tone.c`) against synthetic phase taps.
- [`test_tone_link`](test/host/test_tone_link.c): The panel's half of the TONE page (protocol 4.8) against a small model of the IOmcu's half that follows `link_pages_tone.h`, and against an IOmcu that speaks protocol 4.7.
- [`test_tone_page`](test/host/test_tone_page.c): The TONE link page at the IOmcu (`shared/outputs/tone_page.c`).
- [`test_tone_pio`](test/host/test_tone_pio.c): The phase tap's PIO (programmable `input/output`) program, run on the host (`protocols/phase_tap/rp2350/tone_cap.pio`).
- [`test_tone_svc`](test/host/test_tone_svc.c): The tone service core 1 runs for the phase tap (`protocols/phase_tap/tone_svc.c`).
- [`test_touch_hold`](test/host/test_touch_hold.c): One finger over failed reads (`shared/touch/touch_hold.c`), alone and through the touch nodes' gesture (`shared/dial`, `nui_touch_step()`).
- [`test_touch_loss`](test/host/test_touch_loss.c): Host unit tests for `touch_loss`: numbered touch streams and the arm watch.
- [`test_touch_map`](test/host/test_touch_map.c): Host unit tests for touch coordinate mapping and event tracking.
- [`test_touch_merge`](test/host/test_touch_merge.c): The glass's contacts and a touch injector's, merged (`shared/touch`, `touch_merge.h`), and what the merge must never do: hide or delay a STOP pressed on the glass, or keep touch healthy while the injector is silent.
- [`test_touch_merge_multi`](test/host/test_touch_merge_multi.c): Several injected contacts beside the glass's (`touch_merge.h`): their track ids, the five GT911 slots the two sources share, a finger and an injected contact on the same pixel, the order they lift in, the injected contact cut for a finger on the glass, and the band's 60px rows.
- [`test_tps55285_codec`](test/host/test_tps55285_codec.c): The TPS55285 register codec (`protocols/tps55285`), held to TI SLVSI72A.
- [`test_tps55285_i2c`](test/host/test_tps55285_i2c.c): The I2C event adapter of the TPS55285 target model (`protocols/tps55285/tps55285_i2c.c`).
- [`test_tps55285_target`](test/host/test_tps55285_target.c): The TPS55285 target register model (`protocols/tps55285`), held to TI SLVSI72A sections 6.3 and 6.5 and section 7.
- [`test_ui_press`](test/host/test_ui_press.c): The press of a screen and its record of what is drawn (`ui_press.h`, `ui_cache.h`).
- [`test_ui_problem`](test/host/test_ui_problem.c): The number of an error's problem (`ui_problem.h`): the text of every row of `ui_problems.def`, its values filled in, gives a number in both languages; a line no problem names gives none; the most words win; the alert band has room for every alert with its number; the message line of the ESC wire and YGE pages has room for its texts with theirs.
- [`test_ui_wrap`](test/host/test_ui_wrap.c): `ui_wrap.h` at its limits: a text that fits one row, a text that is exactly one row wide, a break at the last space, a word wider than the row, runs of spaces between rows, the most rows drawn, a row longer than the 63 bytes of the row buffer, and no text; a file's name cut to its cells with its last number and its end kept.
- [`test_upd_c6`](test/host/test_upd_c6.c): SETUP > UPDATES > SINGLE UPDATES' C6 RADIO row (`upd_c6.c`), the page opened from OPTIONS first: the hold at 1,999ms and at 2,000ms, once; a short press's hint on the band; a tap on the grey hold naming why on the band, for every state and reason, the restart wait's own; the refusal under an update naming the update; a state change under the finger ending the hold unfired; sliding off; one press at a time with the page's IOmcu hold and BACK; the versions' line and the button's label in both languages inside the row, at every state.
- [`test_upd_coproc`](test/host/test_upd_coproc.c): The IOmcu's update on SETUP > UPDATES: an offer opens UPDATES at step 2 (IOMCU) once per offer, only on the menu of a SAFE bench with the radio down and no panel install; SKIP THIS STEP and the home tag decline the offer UPDATES showed and no other; a replaced offer takes the new versions and ends a hold under way; an offer under the fault screen stands; a START the control task spends leaves step 2 open; an IOmcu of another protocol major is offered as any other.
- [`test_upd_dev`](test/host/test_upd_dev.c): SETUP > UPDATES > SINGLE UPDATES' wireless devices (`upd_dev.c`), SINGLE UPDATES opened from OPTIONS first: the WIRELESS DEVICES entry opening the page, BACK and the home tag closing it, the page covering SINGLE UPDATES; on the page, for DIAL FIRMWARE, POWER NODE FIRMWARE and BALANCE NODE FIRMWARE each: the hold at 1,999ms and at 2,000ms, once, for an update and for a reinstall; a short press's hint on the band; a tap on the grey hold naming why on the band, for every grey state; a state change under the finger ending the hold unfired; one press at a time across the rows, and on SINGLE UPDATES with BACK and the C6 row; the label of every phase of a running update, the node rows asking for the BOOT hold; the entry's summary and label; CANCEL UPDATE as a plain tap in every phase before END, grey with its reason from END on, absent with no update; the line and the labels inside their fields in both languages; the power node's row and UPDATES' step naming the display node while its image is the display node's, and a board no image is for reading NO FIRMWARE with its reason; a node's rc in its line, in the entry's count and beside the tag of UPDATES' step.
- [`test_upd_fetch`](test/host/test_upd_fetch.c): UPDATES' words for an image fetched on demand (`upd_fetch.c`): the control's label in each state the panel reaches, the card's line for each place the image comes from, the failure lines with their codes, and the reasons of a card read and of the checks.
- [`test_upd_layout`](test/host/test_upd_layout.c): UPDATES, SINGLE UPDATES, the start-up reminder, the IOmcu's update progress, PANEL UPDATE, the bus-fault screen and the splash at the 1024 x 600 sizes: every control a finger tall and acting where it is drawn, nothing under the alert band where the band shows, the longest German texts and the fullest lists inside their places.
- [`test_upd_prn`](test/host/test_upd_prn.c): The PRINTER FILES row on UPDATES' devices' page (`upd_prn.c`): the hold at 1,999ms and at 2,000ms, once; its hint after a short press; grey while a fetch runs or another update is on its way, a tap naming why on the band; a state change under the finger ending the hold unfired; one press at a time with the device rows; the line and the label of each phase inside their fields in both languages; the row under the device rows and over the note.
- [`test_upd_run`](test/host/test_upd_run.c): The update run across its two restarts (`upd_run.c` over `fw_run.c`): the run note in a store in memory that survives each simulated start, the driver and UPDATES' steps fed as the panel feeds them once a frame.
- [`test_upd_screen`](test/host/test_upd_screen.c): SETUP > UPDATES, the start-up reminder and the download's progress: what each button asks for and when it may, the hold, the reminder's answers across a restart, when it opens and when it yields, the start-up check's window across a millis wrap, every result's text, and every view inside its canvas in both languages.
- [`test_upd_settings`](test/host/test_upd_settings.c): UPDATES' settings list: the footer's SETTINGS opens it while no check or download runs, its rows switch the reminder and the releases, and only SAVE writes them.
- [`test_upd_single`](test/host/test_upd_single.c): SETUP > UPDATES > SINGLE UPDATES (`upd_single.c`): OPTIONS' row Single updates opens the page, BACK and the home tag close it, an unsaved option asks first; the home tag closes the devices' page, then the page, then leaves UPDATES; leaving UPDATES and a lost touch end every hold unfired; no check and no download starts from the page, and a job that starts elsewhere closes nothing; UPDATES itself takes no press where the IOmcu hold, the C6 RADIO row and the devices' entry stand on the page; the IOmcu hold's rectangle at its edges and the other rows' rectangles; one press at a time across the IOmcu hold, the C6 RADIO row, the devices' entry and BACK; the page and the devices' page inside their canvas in both languages.
- [`test_upd_usb`](test/host/test_upd_usb.c): UPDATES' rows for the servo node and the angle node (`upd_usb.c`): a node that is not bound has no row; a bound and linked node has its row with the version it reported, as MAJOR.MINOR.PATCH; a bound node that is silent, or whose version is not known, has a row with "-"; the servo node(9x) is named by its own name once its board is read, the servo node by the plain name before; the rows stand in the order servo node, angle node; the tag and the address line are the same for both; the texts of both languages; a view of NULL, an id out of range and a reset change nothing they should not; a node that changes while UPDATES is open is drawn anew in both framebuffers, and the same view again draws nothing; a version text that does not fit its buffer stays terminated; a bound node adds a row to UPDATES' list and the rows stand 50px apart with one, 44px with two, the last over the footer; a tap and a 3s press on any row change nothing; the list draws inside its canvas in both languages; a node's name, tag and address line fit their columns in both languages.
- [`test_upd_wiz_view`](test/host/test_upd_wiz_view.c): SETUP > UPDATES' steps (`upd_wiz_view.c`, `upd_wiz_card.c`): in each current step only its control, SKIP THIS STEP, CHECK and OPTIONS take a press, on a 16px grid over the body; the rows take none; every step's 2s hold fires its own latch at 2.00s and not at 1.99s, once; a grey hold says why on the band and fires nothing; a hold slid off, or whose step changes under it (link lost, ARMED, a newer release found), ends unfired; SKIP passes the step and the next becomes current, SHOW SKIPPED STEPS brings it back; SKIP on the IOmcu's step declines the offer UPDATES shows; a newer release moves the current step back to PANEL; CANCEL UPDATE stands only while a device's transfer runs and is grey from END; a device's phases on the hold's face; a failed attempt's reason on the card with the hold live; a check started beside a device's transfer leaves the device's ask and CANCEL UPDATE on the card; a failed install on the card with its retry and OPTIONS live; the last card names the steps not connected, not updatable (a device OFF on WIRELESS among them) and skipped under one of its three headings; the last card carries no wait for an IOmcu update that has ended, and the restart owed after a C6 reinstall keeps the C6's step current; the WI-FI button only while no step blocks; OPTIONS grey while a check or an update runs; STOP and ARMED during each step; a second finger starts nothing and STOP is not shadowed; every state inside its canvas in both languages; the rows' and controls' rectangles.
- [`test_upd_wizard`](test/host/test_upd_wizard.c): SETUP > UPDATES' step model (`upd_wizard.c`), the order of the steps: the current step as the lowest that blocks and a running update as current whatever its number, PANEL's check under it included; a bound device OFF on WIRELESS, or ON while Bluetooth LE cannot link it, never waiting; a failed install leaving PANEL FAILED; the last card's three headings; a newer panel release making PANEL current again from step 4 and reading LATER on the linked steps; PENDING blocking; ABSENT waiting only in a run; SKIP passing a step until the mask clears; a failed attempt keeping its step current with its result; the warning for an older carried image; NULL and zeroed inputs.
- [`test_upd_wizard_map`](test/host/test_upd_wizard_map.c): SETUP > UPDATES' step model (`upd_wizard.c`), each view's mapping: every IOmcu section state, every C6 row with every reason and every device row with every link state mapped to one step state, tag and reason; the device feed telling a device that is not bound from one that is bound and not connected; a C6 that named no version; a held step naming its reason on every step.
- [`test_update_sig`](test/host/test_update_sig.c): What the WI-FI question and PANEL UPDATE say about the release signature, and the second hold of a build that enforces it.
- [`test_value_state`](test/host/test_value_state.c): The output value's state (`ui_value_gate.h`) against every control that changes a value on MOTOR & ESC and on SERVO.
- [`test_vibe`](test/host/test_vibe.c): The balance node's demodulator and index comparator (`shared/vibe/vibe_demod.c`, `vibe_edge.c`), on synthetic signals (`vibe_synth.h`).
- [`test_vibe_clock`](test/host/test_vibe_clock.c): A sensor's sample clock timed against the host's (`shared/vibe/vibe_clock.c`): the nominal rate before a span, the measured rate of a clock 5% fast and 5% slow with jittered stamps, a sample's time, a gap, refused marks and the wrap of the sample count.
- [`test_vibe_dig`](test/host/test_vibe_dig.c): The digital accelerometer's path (`shared/vibe/vibe_dig.c`), end to end on a synthetic ADXL345 (`adxl_synth.h`): the part's clock 5% fast and slow, marks stamped late by up to 30µs, 16mg of noise, the LSB at 0.
- [`test_vibe_frame`](test/host/test_vibe_frame.c): The balance node's ADC stream (`shared/vibe/vibe_frame.c`) and the index with its polarity found (`vibe_index_*`, `shared/vibe/vibe_edge.c`).
- [`test_vibe_peak`](test/host/test_vibe_peak.c): The 1x found in the vibration (`shared/vibe/vibe_peak.c`): a tone between bins, the 1x beside a stronger blade-pass and a stronger 2x, a band that holds no peak, noise alone, the band around an rpm on a clock 5% off, a blade-pass above half the rate, a line counted twice, ties and drift.
- [`test_vibe_solve`](test/host/test_vibe_solve.c): The balance corrections (`shared/vibe/vibe_solve.c`), against known imbalances and through the demodulator.
- [`test_vibe_three`](test/host/test_vibe_three.c): The three-run method (`shared/vibe/vibe_three.c`): exact magnitudes of known rotors, the guard cases, and a Monte Carlo comparison of the three-run method (magnitudes, a strip on each blade of a two-blade propeller) with the two-run method (vectors against an index) and the four-run method (magnitudes, trials at 0, 120 and 240 degrees) at the same measurement noise.
- [`test_wa_api`](test/host/test_wa_api.c): The Wi-Fi page's file API (`wa_api.h`) over a card in memory (`fm_fake.h`): every reason with its word, status and texts; the status answer; a folder's pages at 0, 1, 47, 48, 49 and 999 entries, forward and back by the key at the page's edge; INFO of a file and a folder with its time as INFO shows it; and the query's refusals, before any card call. The file answer is `test_wa_api_file.c`'s.
- [`test_wa_api_file`](test/host/test_wa_api_file.c): `/api/file` of the Wi-Fi page's file API (`wa_api.h`) over a card in memory (`fm_fake.h`): a text file sent byte for byte with its ETag, line ends, BOM and line count; the viewer's limits at their edges (1MiB, 65,536 line ends, a NUL at byte 4,095 and 4,096); the rules' refusals; and a card that fails, goes or is swapped, and a radio that goes off, part way through a load.
- [`test_wa_api_write`](test/host/test_wa_api_write.c): The writes of the Wi-Fi page's file API (`wa_api.h`) over a card in memory (`fm_fake.h`): PUT of a file new and replaced, its limits at their edges (1MiB, 65,536 line ends, a NUL at byte 4,095 and 4,096), If-Match with the ETag a read gave and with a stale one, If-None-Match: *, a card pulled and the bench switched to ARMED part way; MKDIR, RENAME and its move, DELETE with their refusals; and the answer's JSON (JavaScript Object Notation).
- [`test_wa_cookie`](test/host/test_wa_cookie.c): A wrong code in a cookie counts once (`wa_code_check_cookie()`): what a browser repeats without anyone typing leaves the radio on, and new values and the entry still reach `WA_GUESS_MAX`.
- [`test_wa_edit`](test/host/test_wa_edit.c): The Wi-Fi page's editor (`edit.js`) against the panel: the page carries it and its texts, and the fixtures `check_wa_edit.py` runs the page's own script on under node.
- [`test_wa_fetch`](test/host/test_wa_fetch.c): The panel asking GitHub for its newest release, and fetching it.
- [`test_wa_fetch_channel`](test/host/test_wa_fetch_channel.c): The release a check offers, on each of RELEASES' two channels.
- [`test_wa_fetch_dev`](test/host/test_wa_fetch_dev.c): The panel fetching one device's image of its own release (DEVICE, `wa_run_device()`): the C6 radio's, the M5Stack Dial's or a sensor node's application, for an update that asked for it.
- [`test_wa_fetch_sig`](test/host/test_wa_fetch_sig.c): The release signature a download fetches after the image.
- [`test_wa_fetch_size`](test/host/test_wa_fetch_size.c): TESTING's release list at the size GitHub sends it, and past the bound.
- [`test_wa_fetch_task`](test/host/test_wa_fetch_task.c): A release job's task that outlives the radio.
- [`test_wa_guard`](test/host/test_wa_guard.c): Which requests the Wi-Fi page answers (`wa_guard.h`).
- [`test_wa_hl`](test/host/test_wa_hl.c): The Wi-Fi page's highlighter against the panel's: the tables and the colours the page carries, and the fixtures `check_wa_hl.py` runs the page's own scripts on.
- [`test_wa_kept`](test/host/test_wa_kept.c): HOTSPOT PASSWORD and ACCESS CODE in the Wi-Fi session (`wa_session.h`): the rule at 7, 8, 63 and 64 characters, a refused character, RANDOM after a value, a store with no key, FORGET, the code check with a kept code of every length, the 16 wrong ones, the cookie's form, and the value in no answer of the page or the file API.
- [`test_wa_mdns`](test/host/test_wa_mdns.c): The panel's name on the home network, rcbench-XXXX.local.
- [`test_wa_page`](test/host/test_wa_page.c): The Wi-Fi page as a browser receives it.
- [`test_wa_page_de`](test/host/test_wa_page_de.c): The Wi-Fi page in German with one German entry NULL.
- [`test_wa_read`](test/host/test_wa_read.c): A body read held to its time limit on a connection that trickles (`wa_read.h`).
- [`test_wa_scan`](test/host/test_wa_scan.c): The home network scan: its list, and the scan session under it.
- [`test_wa_send`](test/host/test_wa_send.c): Sending one card file to the browser a piece at a time.
- [`test_wa_session`](test/host/test_wa_session.c): When the panel's Wi-Fi runs, what it keeps, and who its page answers.
- [`test_wa_text`](test/host/test_wa_text.c): The text the Wi-Fi page reads from a browser and writes back.
- [`test_wa_walk`](test/host/test_wa_walk.c): Listing the card for the Wi-Fi page.
- [`test_wa_zip`](test/host/test_wa_zip.c): The whole card as one ZIP archive, written while it is sent.
- [`test_wall_clock`](test/host/test_wall_clock.c): The panel's wall clock (`shared/clock`): whether the clock holds a real date, whether a file's FAT stamp says anything, the time zones SETUP offers and their row in the settings model, the console line of an NTP answer, the one request a join makes, the radio that request holds up past a session that lingers (`wa_session.h`, `wa_lingers()`), and the slow clock's line at start.
- [`test_widgets`](test/host/test_widgets.c): The reusable instrument widgets: the plot's scales, and the two press contracts that decide whether a finger can spin a motor by accident.
- [`test_wifi_gate_line`](test/host/test_wifi_gate_line.c): WI-FI's waiting line names the supplies that are on (`supply_refusal_gate()`) and is drawn anew when one of them changes.
- [`test_wifi_kept`](test/host/test_wifi_kept.c): WI-FI's HOTSPOT PASSWORD and ACCESS CODE: the buttons of the radio-off view, the view of each, the keyboard at 7, 8, 63 and 64 characters, BACK TO RANDOM with no typing, the home tag's levels, what a screenshot may take, and the rows and lines with a 63-character value inside the body.
- [`test_wifi_layout`](test/host/test_wifi_layout.c): WI-FI at the 1024 x 600 sizes: every control is a finger tall, acts where `wifi_spots.h` says it is drawn and nowhere beside it; nothing of any view, keyboards included, reaches the alert band, in English or German; the longest texts stay inside their cards and buttons; an SSID of 32 characters shows whole in the list, the rows, the joining line and the keyboard's title; a full list of 16 networks and an empty one; PANEL UPDATE's failed write naming its reason.
- [`test_wifi_screen`](test/host/test_wifi_screen.c): WI-FI and PANEL UPDATE: what the screens ask for, and when.
- [`test_wire_set`](test/host/test_wire_set.c): The rules over the programmer families (`shared/outputs/wire_set.c`), on the facts the real ports answer (<name>`_port_facts()` of `kst_port.c`, `hitec_port.c`, `esc_port.c` and `yge_port.c`).
- [`test_wireless_ang`](test/host/test_wireless_ang.c): SETUP > WIRELESS > ANGLE NODE (`wireless_ang.h`): the entry's rows, its settings, its state words, SCAN FOR NODE, BOUND NODE, the live angles with their hinge quality, NODE BATTERY, CALIBRATION, ZERO and CLEAR ZERO.
- [`test_wireless_bal`](test/host/test_wireless_bal.c): SETUP > WIRELESS > BALANCE NODE (`wireless_bal.h`): the entry's rows, its settings, its state words, SCAN FOR NODE, BOUND NODE and NODE BATTERY.
- [`test_wireless_imu`](test/host/test_wireless_imu.c): SETUP > WIRELESS > IMU (`wireless_imu.c`, `imu_view.h`): the scan and the bind through SEARCH, the live rows, ZERO, CLEAR ZERO, CALIBRATE's 2s hold, LAST ERROR, and the hub without an IMU tile.
- [`test_wireless_pane`](test/host/test_wireless_pane.c): SETUP > WIRELESS > DIAL (`wireless_pane.h`): the entry's rows, its state words, SCAN FOR DIAL and BOUND DIAL.
- [`test_wireless_pnode`](test/host/test_wireless_pnode.c): SETUP > WIRELESS > POWER NODE (`wireless_pane.h`, `wireless_pnode.c`): the entry's rows, its settings and their defaults, its state words, SCAN FOR NODE, BOUND NODE, NODE BATTERY, NODE INA228 and NODE SHUNT.
- [`test_wireless_pnode_cfg`](test/host/test_wireless_pnode_cfg.c): SETUP > WIRELESS > POWER NODE's NODE NAME and INA228 ADDRESS (`wireless_pnode.c`), the node's own settings written over the link, and BOUND NODE showing the node's name.
- [`test_wireless_printer`](test/host/test_wireless_printer.c): SETUP > WIRELESS > PRINTER (`wireless_printer.c`): the entry and its rows with no printer, a bound one idle, a roll read, NO LABEL and a job in work; SEARCH fed by the controller's own scan lists only the A4:93:40 printers and a tap binds one; UNBIND let go at 1.9s keeps the bind, held to 2s clears it; scan, bind and unbind refused while a job or a device update runs, the scan also while ARMED; Read printer and Test label with their locks; the QUERY when the entry opens; the tick's band notices; a BIND reads the roll at once unless it is known, after a request in work, never while ARMED; SEARCH marks a bound address SETUP holds in small letters.
- [`test_wireless_printer_drv`](test/host/test_wireless_printer_drv.c): SETUP > WIRELESS > PRINTER's printer files (`wireless_printer_drv.c`, `wireless_printer.c`, `wl_search.c`): the Driver row's value for a file in force on the card or built in, a refused card file and an id no file loads; the driver list in its order, its pick into `prn_drv`, its notices and RESCAN FILES, its 8 rows with RESCAN FILES last; the refusals while a job, a scan or an update runs; SEARCH fed by the controller's scan over an index naming each printer's file, BIND keeping that file in `prn_drv`, and NO PRINTER FILE MATCHES with the devices heard; the Roll row's list for a file of `roll source fixed`.
- [`test_wireless_role`](test/host/test_wireless_role.c): NODE ROLE on the node entries of SETUP > WIRELESS (`wireless_node.h`): the row's value, its list of the roles the node's image runs, the band's reasons for a tap without a list, a pick refused while the role's entry has another node bound, the ROLE command queued, and the node's move to the role's entry once its INFO names the role, held while ARMED or an arm waits, and read from the view taken last.
- [`test_wireless_srv`](test/host/test_wireless_srv.c): SETUP > WIRELESS > SERVO NODE (`wireless_srv.h`): the entry's rows, its setting, its state words, the node's live rows, ARM NODE and SAFE NODE.
- [`test_witmotion`](test/host/test_witmotion.c): WitMotion serial protocol.
- [`test_wl_search`](test/host/test_wl_search.c): SEARCH (`wl_search.h`), the scan and bind screen of SETUP > WIRELESS, for each of its three devices: the Dial, the power node and the balance node.
- [`test_workbench`](test/host/test_workbench.c): The workbench pieces every device screen shares: the task strip under the band (`ui_workbench`) and the output card's TARGET row (`ui_target_row`).
- [`test_yge_card`](test/host/test_yge_card.c): The card's side of programming for YGE ESCs (`yge_card.c`): the backup saved under the next number with the type code as its tag, a list in pages, a load, what each says of a card that is not there, full or refusing, and how a save's answer reaches the model.
- [`test_yge_console`](test/host/test_yge_console.c): The bench console's `yge` command, `shared/outputs/yge_console.c`, on the `YGE_PROG` page: each operation reaches the page in the frame a panel sends, ENTER carries the key, its limits hold, and no command of it writes to an ESC.
- [`test_yge_link`](test/host/test_yge_link.c): The panel's half of the `YGE_PROG` pages, `shared/bench/yge_link.c`: what it sends to whom, and when.
- [`test_yge_link_fetch`](test/host/test_yge_link_fetch.c): The read copy through the panel's half of the `YGE_PROG` pages: fetched by blocks of `YGE_DATA` and held against `LINK_YP_READ_CRC`; a copy with another CRC fetched again, 3 fetches in all, then given up until the page names another copy; a table of 40 entries in 2 blocks; no request while it comes; none kept over a free page or a lost link.
- [`test_yge_panel`](test/host/test_yge_panel.c): The screens of programming for YGE ESCs (`yge_panel*.c`) on the whole bench of `yge_panel_rig.h`: the CONNECT page with SUPPLY's values and the port it names, its 2s hold released at 1999ms and held to 2000ms, BY HAND in the strip, BOOT WAIT's keypad at its limits; the tabs and their rows, CHECK rows in the warning colour, raw rows read-only; the list on a choice and the keypad on a number refusing a value outside the writable set; the line that names a CHECK field with its new value; and the row in the registry.
- [`test_yge_panel_node`](test/host/test_yge_panel_node.c): MOTOR & ESC > PROGRAM's YGE page on a servo node port (the hooks of `shared/ui/prog_esc/esc_wire_node.c` in `yge_panel.c` and `yge_panel_edit.c`): the PORT row's node entries after the local ports, the pick, the OPEN's node port the model takes, and a CONNECT that sends nothing while a reason holds.
- [`test_yge_panel_screens`](test/host/test_yge_panel_screens.c): Programming for YGE ESCs as drawn and as said, in both languages: every stage's page on a canvas with the colour that carries its meaning, every tab, editor and page, and every message, refusal, session result, card answer, state and line in words.
- [`test_yge_panel_stages`](test/host/test_yge_panel_stages.c): The stages of programming for YGE ESCs' screens (`yge_panel*.c`) on the bench of `yge_panel_rig.h`: a stop parks the line and leaves CLEAR STOP and PIN BACK; ABORT acts on the press with another finger down; a link that goes closes the editors and the pages; another writer's pin is released through a page held 2s; BY HAND waits for POWER IS ON; a frame at rest changes no revision; and every text of the session fits its field in English and German.
- [`test_yge_panel_walk`](test/host/test_yge_panel_walk.c): Programming for YGE ESCs on what the operator meets beside the straight way, on the bench of `yge_panel_rig.h`: a card that answers late, under an open keypad, under a write or after the write was given up; a file list with pages; settings that were not read, and a table that is read-only, as IDENTITY says them; the current limit typed; more changes than LEAVE's page has lines; ENTER AGAIN, SWITCHED and BY HAND, and a STOP that comes and goes under its hold; a button or a row that goes while a finger is on it; and what BACK says where it cannot leave.
- [`test_yge_panel_write`](test/host/test_yge_panel_write.c): Writing with programming for YGE ESCs' screens (`yge_panel*.c`) on the bench of `yge_panel_rig.h`: WRITE n VALUES greyed with no write possible and a press on it doing nothing; its 2s hold released at 1999ms and held to 2000ms; the first write saving the backup to `BENCH/YGE/CONF` before any frame, the card missing keeping it in RAM; a read-only table with no WRITE; READ AGAIN and LEAVE over edits not written, each a page held 2s; LEAVE without edits a tap; and a file loaded into the draft.
- [`test_yge_port`](test/host/test_yge_port.c): The `YGE_PROG` and `YGE_DATA` pages, `shared/outputs/yge_port.c`: the port's way to the line and back, every refusal of OPEN and ENTER, the switched entry in its order, BY HAND at 60000ms and 60001ms, a read, a write, LEAVE, and the frames and windows the pages do not take.
- [`test_yge_port_gate`](test/host/test_yge_port_gate.c): The `YGE_PROG` page with the safety gate and `PROG_SUPPLY` beside it, as `firmware/iomcu/src` calls them: an ARM asked during the hold is refused and none arms the bank at the CLOSE; the link silent for 199ms leaves the session and for 200ms cuts it, also in a write; the heartbeat lost cuts it; an error switches `PROG_SUPPLY` off, whose ON the hold refuses.
- [`test_yge_port_stop`](test/host/test_yge_port_stop.c): The `YGE_PROG` page when something ends a session, `shared/outputs/yge_port.c`: a stop, an abort and a lost link in each state, a stop and a lost link in a write, CLOSE and LEAVE while writing, every error switching the supply off, a supply gone under the session, and an IOmcu restart freeing the port.
- [`test_yge_prog`](test/host/test_yge_prog.c): Programming for YGE ESCs on the panel's half of the pages, `shared/bench/yge_prog.c` and `yge_prog_file.c`: CONNECT as OPEN, ENTER and READ with every refusal that sends nothing; BY HAND; ARM refused while the port is held, and the band's port; a stop latched lets only CLOSE, LEAVE and ABORT through; the first write of a session saves the backup first, without a card keeps it in RAM, and a card silent 10000ms sends nothing; a draft the guard refuses sends nothing; a file loaded against the read copy.
- [`test_yge_prog_base`](test/host/test_yge_prog_base.c): A draft of programming for YGE ESCs carries the read copy it was made from (`shared/bench/yge_prog.c`, `yge_prog_file.c`): a draft of an earlier read is refused on the panel; one the panel has not yet seen to be stale goes with its own read number and CRC and the IOmcu refuses it, with no frame to the ESC; a loaded file's draft ends with the next read copy.
- [`test_yge_prog_ends`](test/host/test_yge_prog_ends.c): How a session of programming for YGE ESCs ends, as the model (`shared/bench/yge_prog.c`) says it: each way the link ends a request (refused, NACK, no answer, restarted, dropped), each result of the page (no line, a session error, BY HAND run out, the pin not back), a stop or an ARM between two steps of CONNECT, a command that never reaches the link's task, READ and CLOSE on their own and their refusals, the link's state in place of a good word, and NULL taken everywhere.
- [`test_yge_supply_hold`](test/host/test_yge_supply_hold.c): A YGE write and the panel's SUPPLY OFF on boards 1 and 2 (MAIN BENCH): the `YGE_PROG` page of `shared/outputs/yge_port.c` on the simulated ESC of `oy_sim.h`, its supply the PD mini of the SUPPLY page (`shared/outputs/supply_page.c`), as `firmware/iomcu/src/iomcu_yge.c` hooks it there (`supply_page_port_view()`, `supply_page_port_set()`) and `main.c` tells the page each pass (`ports_tell_supply()`, `supply_pass()`).
<!-- /suites -->

## Open items

### MOVE SERVO on the rbmod carrier

MOVE SERVO and FIND STOP are refused on the rbmod carrier:
`hitec_prog_move_gate()` (`shared/bench/hitec_move.c`) asks for a PD mini
that answers the HITEC page with its output on and a reading, and the
carrier's fixed 5V reaches the page as on or off only. The carrier measures
that rail on INA3221 0x40 CH3 ([Carrier](docs/Carrier.md)); the current
judge of a pass does not read it. The storyboard `hitec-rbmod` shows MOVE
SERVO on the carrier all the same: its views come from a host rig whose
fixed 5V carries a reading (`g_fixed_reads` in `test/host/hitec_prog_rig.h`),
which no firmware gives. `test_hitec_move` holds the refusal.

**Next evidence or work:** the gate and the current judge of
[MOVE SERVO](docs/HitecMove.md) take INA3221 0x40 CH3 on the carrier, with
the stall level of the session's current limit; the refusal row of
`docs/HitecMove.md` and `move_servo_is_refused_on_the_carriers_fixed_5v`
change with it; then `hitec-rbmod` is drawn without `g_fixed_reads`.

### The control page under measurement

The paths a session has to provoke rather than pass through are the failsafe clear, a STOP
mid-throttle, the link unplugged while ARMED, an IOmcu reset while ARMED, a panel in ARMED
with the IOmcu unpowered and then powered, the first switch to ARMED after a STOP, and a
switch refused for each of its five reasons (a servo release still owed, the servo frame
rate not known, the throttle's pulse range still owed or not taken by the IOmcu (refused
read, inverted pair, refused write, another pair stored), the heartbeat not reported trusted
within 300ms, a NACK from the IOmcu).

The arm latch and the panel's stop on a lost link are host-tested in `test_safety_gate`, the
refusal for an owed pulse range in `test_endpoints_link`.

**Next evidence or work:** a session with both boards that provokes them one at a time, and writes down what the band
said. For the reset: a motor channel on GPIO 0, a scope on GPIO 0 and GPIO 3, ARMED at 70%,
the RUN pin held low for 100ms; pulses must not return on GPIO 0 until ARM is held again.

### Output driver timing

No timing has been seen on an instrument. What a host test cannot reach: every bit timing,
the DMA ring that plays a PPM frame, the PIO turnaround from a bidirectional DShot frame to
its reply, the low rest of a stopped bidirectional DShot pin and its release 500µs to 1000µs
before the first frame on a real ESC, the DShot frame rate and gaps on a pin with the
due-time grid, and whether an ESC other than the one AM32 2.21 ESC on a
tester's bench (#172) answers.

**Next evidence or work:** an oscilloscope, a servo, and an ESC that does bidirectional DShot. [What is
unconfirmed](docs/DShot.md#what-has-not-been-confirmed-on-a-wire).

### The flash save costs CAN frames

Measured on the bring-up module: eight erase-and-program windows printed 19,174 to 19,186us,
and the XL2515's overrun count climbed from 2 to 8 while nine saves were taken. A frame at
1Mbit/s is about 130us and the controller holds two, so 19ms is about 150 frame times, or
seventy times over the 260us the two buffers hold, with nobody emptying them; the bus
reports no error, because the frames arrived and nobody collected them. A lost request is
sent once more after LINK_HOST_RETRY_MS (50ms) to a 4.37 IOmcu
([A lost answer](docs/Link.md#a-lost-answer)). Lost twice, or lost on an older IOmcu, it
costs the panel LINK_HOST_TIMEOUT_MS (1000ms) of waiting, and that silence latches this
end's 200ms failsafe: `FAULT 01`.

The store reduces erase frequency, as described above. A flash window can still exceed the
260us held by the two buffers. The recorded 19ms window combined an erase and a page program
in the single-sector store. Neither operation was measured separately. The program
is the window every save still pays, and 256 bytes against the erase's 4,096 puts it one to
two orders of magnitude below 19ms on serial NOR flash, or roughly 200 to 2,000us against a
260us budget.

**Next evidence or work:** a board: the page program and erase windows from the console lines, the overrun count across
sixteen saves, the heartbeat after a window, and a power cut mid-save.

### Betaflight logs are listed nowhere

The log viewer opens `.csv` and, as text, a report (`ATESTnnn.TXT`, `LIMITnnn.TXT`) only.
Nothing in the tree decodes a Betaflight blackbox log, so `.bfl` is neither offered on the
card nor named on the screen.

**Next evidence or work:** a BFL decoder, and the suffix back in `CARD_SUFFIXES` and in the viewer's empty-card line.

### IOmcu board file

The build uses `pimoroni_pico_plus2_rp2350` (RP2350B, 16MB flash); the bring-up module is a
Waveshare RP2350-CAN (RP2350A, 4MB flash).

**Next evidence or work:** a board header for the module, or a `-DPICO_BOARD` in CI. The IO board carries two RP2354B
(the RP2350B die with 2MB of flash in the package), a main and a measurement IOmcu (project,
2026-09-30); the draft pin map uses 44 and 32 of their 48 GPIO (general-purpose
input/output) each ([Pins](hardware/docs/Pins.md)). The tree builds an image for each
of its 4 IOmcu boards; the IO board's two are not written. With 2MB, `firmware/iomcu/partitions.json` needs a
2MB layout: two slots of about 1012KiB, the store and the unused last 8KiB; the image guard
in `firmware/iomcu/CMakeLists.txt` takes the slot size from that file: [IO (input/output)
board research](hardware/docs/Research.md#consequence-of-the-rp2354bs-2mb-flash).

### The console's USB-C socket

UART0 (universal asynchronous receiver-transmitter 0) is the primary console and
USB-Serial-JTAG (the ESP32-P4's built-in USB (Universal Serial Bus) serial and debug bridge)
the secondary (`firmware/panel/sdkconfig.defaults`); which of the board's two USB-C sockets
reaches which is not traced.

**Next evidence or work:** read off the board's schematic.

### S.BUS receiver

Built: the inverted 8E2 line at 100 kbaud is read by a PIO program, and two receivers have
been read on a bench ([Receivers on hardware](#receivers-on-hardware)).

**Next evidence or work:** the latency from the frame to the pulse.

### Bus servo outputs: S.BUS only

Step 5 of the servo tester (#223): Feetech SCS/STS and Dynamixel 2.0 serial
servos, S.BUS and S.BUS2 output, and JETI EX Bus channel output, each from its
published specification. S.BUS output is built and host-tested
([S.BUS output](docs/Link.md#sbus-output)). The rest is not started. A "ditec" bus servo on the project's list is unconfirmed,
possibly Hitec; a Hitec bus is taken up only if one is specified. S.BUS2
telemetry slots and configuration over EX Bus stay not planned.

**Next evidence or work:** the specifications, a servo of each, and a decision on the order.

### Measurement front end

Round 1 of [the component research](hardware/docs/Research.md) ran from 2026-09-28 to
2026-09-30 and selected 49 parts. The motor monitor is the INA228 and the servo supply three
TPS55285, which the project keeps although round 1 refutes one at 4.0A continuous from the
pack floor (project, 2026-09-30). The 20 output ports take a channel each of 7 INA3221. Round
2 selects the parts round 1 left open and is planned in the research page. No schematic
exists. [The IO board specification](hardware/docs/IOBoard.md) is a draft.

**Next evidence or work:** [hardware record](hardware/STATUS.md).

### Monostable

Not on any board.

**Next evidence or work:** hardware.

### Rotary knob

An MT6701 magnetic angle sensor at 0x06 on the knob's own I2C bus, IO30 (SDA) and IO31 (SCL)
of the 12-pin header P3, which nothing else uses; read as 0x03, 0x04 and 0x03 again, one
byte each (14 bits; a poll whose two 0x03 bytes differ is no reading), after a probe while
it has no reference; the reader, the mapping to the throttle and the horn and the settings
are built and tested on the host (`test_knob`). The panel refuses an address taken on its
buses: the GT911 touch controller's 0x5D and 0x14, which the touch bus holds, and the
I2C-reserved 0x00 to 0x03 and 0x78 to 0x7F (`shared/bench/include/panel_i2c.h`,
`test_panel_i2c`).

The turn direction is the datasheet's. The sensor's I2C registers carry no magnet status.

**Next evidence or work:** an I2C bus scan with the sensor on IO30 and IO31, then a turn on a bench screen, and Rotary
knob ON with no sensor fitted: panel, touch and link stay up.

### Touch injector in the panel build

`RCBENCH_TOUCH_INJECTOR` defaults to ON, so every panel build, releases included, probes
0x14 once at start-up for an injector (`testbench/touch-injector`), told from the glass by
its product ID `9INJ`, not by its address: a GT911 at 0x14 with another product ID is the
glass, mirrored and turned, when nothing answers at 0x5D, and is not read beside it
(`touch_merge_role()`, `test_touch_map`); `-D RCBENCH_TOUCH_INJECTOR=OFF` leaves the code
out, and CI builds that as the extra panel build. Nothing at start-up: 0x14 is not read or
probed again until the next start. An injector that answered is merged with the glass,
detached after 1000ms silent and probed every 1000ms; the merge is tested on the host
(`test_touch_merge`, `test_touch_merge_multi`).

The injector runs up to 5 contacts at once (`test_inj_multi`); when the glass and the
injector together have more than 5, an injected contact is cut until the injector lifts it,
and its UP carries `TOUCH_FLAG_NO_TAP`. The injector's I2C driver half, `touch_inject.c`,
runs on the panel only and has no host test. A device answering at 0x14 on the touch bus
with the product ID `9INJ` is accepted as touch input (SECURITY.md).

**Next evidence or work:** a panel with an injector attached, and one without.

### Touch ownership on the panel

The router gives each contact one owner from its press to its release, and a contact that
leaves the screen body by the status band is released at its last point in the body; tested
on the host through the tracker. That release, and the one the tracker makes for a contact
more than 120px from its previous report, is marked (`TOUCH_FLAG_NO_TAP`) and activates no
control except OUTPUT OFF. STOP, DISARM and STOP TEST in TEST's footer act on the
press; a press the router keeps from the screen (band, STOP, home tag, chip, alert band)
releases the screen's contacts the same way, so a dial or slider drag ends at it and the
dial's filter commands nothing after it (`test_nav_stop`).

A press on a control that stops what the bench drives (DISARM, OUTPUT OFF, a stick run's
ABORT, STOP TEST, STOP RUN) reaches the screen under the alert band and with a chip's help
box open, and closes either; ARM and OUTPUT ON there start no hold (`test_safe_press`).
SETUP's keys, PROGRAMMER's controls and LOGS's buttons and rows act on a tap: a release by
the contact that pressed, inside the control, no more than 8px from the press in x and in y;
a swipe matrix of 3528 swipes down SETUP's key columns changes no setting
(`test_settings_gesture`). The track id the GT911 gives a lone finger on successive touches
is not measured: the host cases assume the same id each time, which is the condition under
which a latched drag takes a later contact for its own.

Not measured either: the GT911's report interval on the panel, and how often it leaves a
moving contact out of a report.

**Next evidence or work:** a log of the id of 20 successive lone touches, then the sequences of the ownership cases in
`test/host/test_nav_contact.c` and `test/host/test_nav_drag.c` replayed by a touch injector
under a camera; on a SETUP list, swipes down the `-` column at three speeds with every value
read before and after, a tap and a 1s hold.

### The automatic servo test's threshold

0.13.0 ran on the bench with the PD mini, from a tester, on three servos: the MS24 (moving
0.16 to 0.18A) passed; the MG90S (holding 0.001A, moving 0.04 to 0.077A) and the 1102HB
(holding 0.015 to 0.029A, peaking at 0.039 to 0.044A) moved but read FAIL, every move late,
because movement was a reading 0.10A from the level before the command. The threshold is per
step, max(0.020A, 3 x the idle noise), and a move with no movement is unseen, not late.
Replays of the MG90S's and the 1102HB's CSVs in the host suite (`test/host/fixtures/`) give
PASS, 41 and 41 moves timed at 771 to 989ms, and NOT MEASURABLE, 21 of 46 moves timed (those
to the low end) and none late.

A move has 3000ms plus the meter's lag to arrive: 3300ms on the PD mini. With SETTLING TIME
at 500ms the IDLE readings can still carry the move to the center, which raises the
threshold (0.026A on the 1102HB at 5.00V). The PD mini's travel times are an upper bound;
the command's delay from the panel to the pin is inside every one and is not measured.

**Next evidence or work:** a bench run on this build with the MG90S and the 1102HB, and a measurement of the
current-sensing path's timing and accuracy before using it to judge TRAVEL TIME.

### The PD mini

The driver, the IOmcu's SUPPLY page and PIO UART, and the panel's half of the page are
tested on the host against a modelled module. The protocol is the vendor's sheet and the
bench station's notes (#223); its timings are the vendor's Python driver's, not measured.
Not measured either: whether a live module goes to ERR when its input sags under the set
point, which the switch-off on 2 low input reads assumes; and whether its button or AUTO OUT
switch it on while the UART is attached, which the state read before a wiring change
assumes.

**Next evidence or work:** a bench run against the module: identify, set points read back, ON and OFF, a heartbeat
stop, a pulled cable, the input lowered under a live set point in 0.5V steps.

### IOmcu core 0's stack

`stack_check.py --iomcu` measures 1748 bytes for the deepest chain and 528 for one interrupt
on the 4096-byte stack, 1564 bytes above the 256-byte margin. The figures are those of the
image CI builds with arm-none-eabi-gcc 14.2.1, and `stack_check.py --iomcu --check-doc`
holds them. The depth is a lower bound: 338 calls through a register are not followed. The
stack has no guard (`PICO_USE_STACK_GUARDS` is off). Not measured on hardware. An image
built with another option set is measured only when CI builds it.

**Next evidence or work:** a high-water mark read on a board; a decision on stack guards.

### The panel on the board: frame times, stacks, internal RAM

The model of a frame's PSRAM traffic, the task table and the console lines that measure each
on a sample are in [Performance](docs/Performance.md). The lines come with the build option
`RCBENCH_PERF_LOG`, ON by default, at most one line a frame: a rate line every 300 frames
(5.0s at 60.4fps), a window line on the frame after it, and the stack scan every 6th rate
line on a frame with the bench SAFE and the supply's output off. Measured on a station run:
SERVO > LIVE ARMED at 60.4fps at rest and 39 to 45fps sweeping in NORMAL, 30.2fps sweeping
at 180°, VSYNC 60.38Hz.

Not measured on the 7-inch ESP32-P4 board: the effective PSRAM bandwidth (`PROBE_CLEAR_US`
in `tools/frame_cost.py`), the window line's DRAW, WAIT and TURN per screen, the stack
scan's time, each task's high-water mark, and the internal RAM free at start-up and in each
Wi-Fi mode. The bench frame (`frame`, `sim`, `supply`) has no CI ceiling until the bandwidth
is measured.

**Next evidence or work:** a sample's console over every screen of the table of the board and every Wi-Fi mode.

### OpenYGE wire facts

Sixteen session unknowns (U1 to U16) and five frame checks (T1 to T5) require a capture or a
read with YGE's PC tool: transmit level, turnaround, address, write response, storage, parameter
meanings and source conflicts, write spacing, sequence echo, rpm scale, CRC (cyclic redundancy
check) seed, frame length, legacy header, `status2`.

**Next evidence or work:** a YGE ESC, YGE's USB adapter and a logic analyser;
[list](docs/OpenYGE.md#8-open-measurements).

### The bench in a browser

Serving the interface to a browser on another machine is open; a browser on the panel is not
planned. The panel runs Wi-Fi through the board's ESP32-C6 and an HTTP (Hypertext Transfer
Protocol) server for the card's files and the firmware upload ([Screens:
Wi-Fi](docs/Screens-setup.md#wi-fi)); no page shows the bench's numbers or takes a control. The
server's task runs on core 0 beside the UI (user interface) loop; the internal RAM free at
run time and the frame time during a page's request are not measured
([Performance](docs/Performance.md#internal-ram)). The safety line is a heartbeat, and a
remote client cannot hold one: a browser that stops answering is indistinguishable from one
whose user is idle.

**Next evidence or work:** a read-only client (numbers, plots and logs out; ARM, throttle and STOP stay at the panel),
and before any code, a written answer to how a remote session proves it is still present.

### No ESC reports its kV

The ESC screen shows the rated kV, what the motor turns per volt, and the ratio of the two
as EFF, an estimate documented as such in [Screens](docs/Screens-bench.md#eff-is-an-estimate). The rated value is
`SET_MOTOR_KV`, whatever the operator entered, and zero draws the field empty.

**Next evidence or work:** an ESC that reports its kV. No setting the bench reads over the link
carries one; BLHeli_32's parameters are not published.

### The heartbeat has no hardware backstop

The wire from the panel's heartbeat pin to the IOmcu's GPIO 3 is fitted on the bring-up
bench. What is not fitted is the retriggerable monostable the wire is supposed to pass
through, so firmware at both ends is the only thing gating the outputs. The wire covers a
panel that stops beating while the IOmcu is healthy: the monitor sees no edge for
HEARTBEAT_MAX_GAP_MS (150ms) and the loop switches to SAFE. Uncovered is a panel that stops
beating while the IOmcu cannot act: nothing then removes the outputs. That is what the
monostable does, retriggered by the panel's edges and needing no firmware.

A healthy panel beside a misbehaving IOmcu is covered by neither, and by no hardware in this
design.

**Next evidence or work:** the monostable specified in [Safety](docs/Safety.md), on a board. `testbench/WIRING.md`
carries the specification and deliberately no part numbers.

### The control task has no test of its own

Touch, STOP, the ARMED state, the outputs, the link and the heartbeat run in a task on the
core that does not draw. Nothing exercises it deliberately: its files, `main.c`,
`panel_link.c`, `panel_poll.c`, `panel_services.c`, `panel_supply.c`, `panel_arm.c`,
`panel_art.c` and `panel_update.c` (the IOmcu's update), are not in the host suite. The
`runlog` task beside it (`panel_log.c`), which owns every write to the card, is in the same
position. The rules it drives are in `shared/safety/arming.c` under `test_arming`, the link-loss
stop, the wait for the far end's word on the heartbeat and the 300ms after which a disarm
nobody takes ends its request, or the end of that pass's disarm exchange (up to 1000ms) if later
(`disarm_hold_ends()`), included. The numbering and the eviction of the render
loop's touch queue are `touch_put_begin()` and `touch_put_next()` in
`shared/safety/touch_loss.c`, under `test_touch_loss`.

**Next evidence or work:** a session with both boards: press ARM, drag the throttle while the screen is busy, press
STOP, unplug the link, and confirm the heartbeat's period on a scope at the panel's
heartbeat pin. Both cores share PSRAM bandwidth with the display's scan-out, and a scan-out
that runs short is an underrun ESP-IDF's DPI driver logs. The control task touches no frame
buffer, which is the reason to expect it is clear, not evidence that it is.

### Screen rotation 180° on the board

The PPA copy of a turned frame is tested on the host with a fake engine (`test_gfx_turn`).
On SERVO LIVE sweeping, ARMED, a station run read `TURN` 3.8 to 4.8ms and 30.2fps at 180°,
against 39 to 45fps in NORMAL: with the copy every frame takes two panel frames. Not
measured: 180° at rest, and the fallback after a PPA timeout. The host copies 77,093px a
frame on average on SERVO LIVE sweeping and 192,911px on MOTOR & ESC LIVE ARMED.

**Next evidence or work:** a station check: 180° on SETUP > PANEL turns the picture on the next frame; touch lands
under the finger at the 4 corners and on STOP; STOP and DISARM work turned; the console's
fps and `TURN` on SERVO LIVE at rest and sweeping, NORMAL against 180°; 180° kept over a
restart.

### The clock on the board

The NTP request and its console line are not measured on the board. The RTC timer counts the
32.768kHz crystal Y3; its drift is at most about 30ppm, measured over 65min. On the internal
RC oscillator, the fallback, the drift is not a fixed figure: 584ppm over 2h04min in one
run, under 15ppm over 1h51min in another. The boot line naming the crystal is not measured,
nor the start-up time the crystal adds (about 183ms from ESP-IDF's counts); how long an
answer takes is not measured beyond one bench log, 7.2s after the address. A cell in the
board's RTC battery holder BAT1 keeps no time: the ESP32-P4 keeps its RTC timer on VBAT only
from deep sleep, which the panel never enters.

### Settings save disturbs the picture

`settings_save()` writes NVS while the panel scans. The scan-out reads PSRAM by DMA (direct
memory access) with no bounce buffer, and the DSI host's interrupt runs during the write
(`CONFIG_LCD_DSI_ISR_CACHE_SAFE`), so the picture is expected to stay; not measured.

**Next evidence or work:** a photo of the home screen after a settings save and after a board drawing's keep, with the
console's lines beside it.

### Stick programming's beep timing

The engine, ESC STICK on MOTOR & ESC > PROGRAM and the simulated ESC are tested on the host
only. A run counts the beeps from the phase tap while its capture runs, else from an INA3221
channel that watches SUPPLY, and is refused with neither; the PD mini's current, read every
100 to 152ms, is no source. The phase tap has heard one ESC, a Flycolor FlyDragon Lite 40A at
7.6V: short beeps of 127.9ms at 2090Hz and long beeps of 383.7ms at 1866Hz, no beep lost. On
2026-11-11 runs counted from the tap and stored item 5 twice and item 3 on that ESC; no run has
counted from an INA3221 channel. The defaults (BEEP MIN 200ms, LONG 500ms) do not fit that ESC; its
profile states the two lengths (`beep_ms` 128, `long_ms` 384), and a run on it takes BEEP MIN
64ms, LONG 256ms and LONG MAX 768ms from them, and GAP MIN 64ms, half the short beep, under the
default 200ms. GROUP GAP stays the setting's 700ms; a pause between groups of 700ms or less, or a
gap inside a group over 700ms, ends the run with TIMEOUT.

A recording of the same ESC on 2026-11-11 shows its 12321 melody, about 808ms, before every
pass of its item loop and none in a value loop, 146 to 150ms between the beeps of a group and
3.23s between groups. A run whose order rule does not know the melody never selects items 1 and
2: the melody stands between items 10 and 1, and the run ends with TIMEOUT after 180s. The
profile sets `loop_marker`, and the run lets that one sound pass in the item loop; this is held
on the host by `test_esc_stick_marker`, not by a run on the ESC.

The ESC's tones after a selection are not decoded, so DONE does not say the ESC stored
anything.

**Next evidence or work:** one stick run of the FlyDragon from the phase tap at the default
settings, checked afterwards with the ESC's program card; one run that selects item 1 or 2,
over the melody; the gaps between its beeps and
between its groups, for `gap_ms` and `group_gap_ms`; one run from an INA3221 channel in the
ESC's supply line.

### The German interface

The tables, the fonts and the fit check are built and tested on the host, and the 872 German
screenshots are rendered by the panel's code. An alert already on the band, and the title of
a keypad or choice already open, keep the language they were raised in until replaced.

**Next evidence or work:** a beta tester's pass over every screen in German on a panel.

### Comment gaps of the existing tree

The comment rule ([CONTRIBUTING.md](CONTRIBUTING.md#comments)) holds new files, changed
lines and the `@file` block of a changed file. The other gaps are listed: the Doxygen
warnings in `tools/doc_check_baseline.txt`. Python docstrings have no listed gaps: `ruff check .`
passes every D rule. A C file without a `@file` block is one line there, `file has no @file block`;
Doxygen reports nothing inside such a file, so its other gaps are not listed until the block
is added.

**Next evidence or work:** documentation of the listed files.

## Constraints

- The XL2515 module's crystal is 16MHz; `test_can_timing` pins it. An 8MHz
  part caps the bus at 500kbit/s.
- No 5V transceiver is in the path: the SIT65HVD230 is a 3.3V part. A 5V
  transceiver on RP2350 bank 0 needs a 2.2kΩ series resistor on RO, because
  the 3.3V rail comes up after the 5V rail on a module build.
- The panel's CAN pins, GPIO21 and GPIO22, are CAN's alone. The console is
  UART0 with USB-Serial-JTAG as secondary.
- The motor monitor is the INA228 (project, 2026-09-30). The latest recorded stock check is
  2026-09-01: JLCPCB held 29 with a presale count of -477, and Digi-Key held 0. The INA238 takes the same footprint, and DEVICE_ID (register
  0x3F: 0x2281 or 0x2381) says which is fitted.
- The monostable window is 150ms.
- The panel's DSI (Display Serial Interface) host scans the frame buffers
  out of PSRAM by DMA (direct memory access), about 74MB/s at 60Hz, with
  no bounce buffer, and its interrupt runs during a main-flash operation
  (`CONFIG_LCD_DSI_ISR_CACHE_SAFE`). An underrun is logged by ESP-IDF's DPI
  (Display Pixel Interface) driver and not recovered. Whether a settings
  save or a second core's PSRAM traffic causes one is not measured.
- The link is CAN on the RP2350-CAN module and the rbmod carrier, and a UART (universal
  asynchronous receiver-transmitter) at 1Mbaud inside a servo node. There is no RS485
  transceiver, direction circuit or turnaround in the design.
- Every stop latches; nothing switches back to ARMED on its own. On the IOmcu a start,
  200ms of link silence, a distrusted heartbeat and a refused ARM set an arm
  latch that only a CLEAR releases. On the panel a STOP, an ARM = 1 sent while ARMED that
  the IOmcu refuses, and a link that goes quiet while
  ARMED or during an arm latch a stop. Hold STOP for 2s and complete the
  reset to clear that latch; the reset leaves the bench SAFE. Two things
  switch the panel to SAFE without that latch: 500ms without touch, after which the
  heartbeat resumes when touch answers again, and a switch to ARMED the IOmcu
  refuses at the hold, after which the heartbeat keeps running. Neither switches the bench to ARMED;
  the next switch to ARMED is a hold.

## Not planned

- **Configuration over JETI EX Bus.** The specification restricts remote
  configuration to JETI products and does not document it.
- **Parameters of ESCs with BLHeli_32 firmware.** The information is not published; the rights holder
  declined in August 2026. [Details](docs/BLHeli32.md).
- **Futaba S.BUS2 telemetry slots.** Answering in the 325µs slot without
  colliding with the receiver's own sensors is out of scope.
- **A web browser on the panel.** The leanest headless Chromium build is
  over 100MB against an application slot of 7,936KiB; and the
  multi-process sandbox and the JIT (just-in-time compiler) need processes,
  an MMU (memory management unit) and a POSIX layer, none of which exist
  here. The PSRAM holds the two frame buffers of 1,228,800 bytes each and
  two more of that size for screen rotation, and the DSI host scans one out
  at about 74MB/s. A cut-down HTML renderer would compete with the screens
  for that PSRAM bandwidth ([Performance](docs/Performance.md#the-constraint)).
  The other direction, a browser elsewhere reading this interface, is in the
  [open items](#open-items).
- **A ramp on the physical throttle.** `Ramp limit` (5 to 300%/s, default
  55) sets the slew on the panel's own throttle bank, which is the modelled
  bench: `telemetry_sim_step()` reads it and nothing else does, and only
  while the link is down. An IOmcu that is answering is sent the raw
  command on the CONTROL page, `outbind_to_chan_cfg()` writes no
  `LINK_CC_SLEW` for any channel, and a pin bound as a throttle steps to what
  the slider asked for on the next 1ms pass. The bank ramps a throttle
  upward only: a command below the actual value is applied on the pass it
  arrives, and STOP and a switch to SAFE bypass the slew, so a ramp on the wire
  would slow the rise and nothing else. The slider is delta-only, the preset
  row is not drawn and a nudge is 1% per press, but a drag applies the
  finger's travel across the track to the whole span and the command slot
  keeps only the latest position, so a swipe across the track inside one
  50ms poll is a 0 to 100% step at the pin. What bounds the rise is finger
  travel between two 50ms writes, and an ESC's own ramp underneath it.
  Decided 2026-09-10.

Every protocol is implemented from its published specification or, where
none is published, from captures of the wire on hardware the project owns
(the programming protocols of KST and Chaservo servos and of Hitec's classic servos). Nearly every
open implementation of these protocols is GPL (GNU General Public License) or
AGPL (GNU Affero General Public License) against this repository's MIT
(Massachusetts Institute of Technology) licence; the permissive exceptions
(PX4's receiver decoders under BSD (Berkeley Software Distribution), MIT
reference code for SRXL2, JETI EX Bus, DShot and DroneCAN) are read for
confirmation only. The source material of the OpenYGE protocol was supplied as GPL code and is
kept outside the repository; the specification in
[docs/OpenYGE.md](docs/OpenYGE.md) is what any implementation is written from.

## Order of work

| Step | State |
| --- | --- |
| 1. Foundation: tree, ported modules with tests, tools and CI, link codec, heartbeat, IOmcu skeleton, screens | done |
| 2. The CAN link | done 2026-08-28 |
| 3. Measured numbers: ESC telemetry or bidirectional DShot, and the current sensor | extended DShot telemetry fills `bench_state` with the ESC's own voltage, current, power, speed and temperature; on one AM32 2.21 ESC on a tester's bench the voltage read correct and the current read 72A at idle, which looks like an ESC with no current sensor (#172). The bench's own current sensor is selected and not fitted. YGE ESCs are programmed over their telemetry wire ([YGE ESC programming](docs/YgeProgramming.md)) |
| 4. Recording: the logger, and the viewer reads what the bench wrote | done |
| 5. Outputs: the control page from the panel, then PWM, then the sum-signal protocols | drivers built and host-tested; no timing seen on an instrument. SETUP > OUTPUTS configures a slot |
| 6. Receiver buses, one decoder at a time | S.BUS, SUMD, CRSF, EX Bus and PPM received and decoded; S.BUS, SUMD and PPM read from receivers on a bench |
| 7. Programming: ESCs with BLHeli_S and AM32 firmware, Hitec D-series servos | ESCs: AM32, Bluejay, BLHeli_S and ESCape32 settings are read and written over the signal wire ([ESC signal wire](docs/EscWire.md)); SimonK is not supported. Hitec servos: read, write, servo files, backups and RESTORE on SERVO > HITEC ([Servo programmer for Hitec servos](docs/HitecProgrammer.md)) |

The next step is to measure output signals with an instrument. Host tests
exercise the protocol timing, but a moving servo alone does not verify the
frame period. The procedures and equipment are described in
[`testbench/`](testbench/README.md); the measurement bench is being assembled.
The following hardware task is the monostable specified in
[Safety](docs/Safety.md), which is not fitted on any board.
