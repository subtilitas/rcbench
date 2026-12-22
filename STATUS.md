# Where rcbench stands

This page records the implementation, remaining work and design decisions.
`tools/check_docs.py` and `tools/coverage.py` check the suite list, coverage
table, compile table and links against the source tree. The directory sketch
is an orientation guide; it is not a checked file inventory.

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
| Current, voltage, cells, rpm (revolutions per minute), temperature | | yes |
| Accelerometer and index pulse, one timebase (sensors not fitted) | | yes |
| Balancing arithmetic, plots, verdicts | yes | |
| Power path, current limiting, protection | | yes |
| CAN | TWAI, the ESP32-P4's CAN controller | XL2515 over SPI (Serial Peripheral Interface) |

**Link.** Classic CAN at 1Mbit/s. A 29-bit identifier carries priority, op,
page, offset and count; a frame carries up to four registers; the transport
does no reassembly; the IOmcu transmits only when asked. Worst-case
payload 52kB/s against 12 to 30kB/s of expected traffic. Protocol version
4.59. A request whose answer is lost is sent once more after 50ms.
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
quiet while the bench is ARMED. STOP works as an emergency stop: one touch
latches it, ARM and every ON are refused while it stands, and a hold of 2s
on one unbroken contact resets it once the IOmcu reports everything off;
the bench stays SAFE. One state machine carries the reset out, host-tested
on its own and over the wire with an IOmcu that confirms and one that never
does ([STOP as an emergency stop](docs/Stop.md), `test_arming_owner`, `test_rx_cancel`, `test_stop_latch`,
`test_stop_hold`, `test_safety_gate`). The RP2350's watchdog resets an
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
modulation), PPM, DShot, bidirectional DShot). The switch to ARMED, clamping, slew and the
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
entry of `NULL` shows the English. The servo test's TXT report is in the language its run
started in; its CSV stays English. `render_ui.py --fit` draws every view in both languages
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
key (`shared/ui/ui_setting_keypad.c`, `test_settings_keypad`, `test_esc_stick_panel_keypad`,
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
lines listed with line number, key and code. A panel that starts on the defaults offers the
newest file over the menu. The file is text format 1, every schema setting and every string
(the IMU, Dial and node bindings among them), without the Wi-Fi secrets
(`shared/settings/settings_file.c`, `settings_backup.c`, `shared/ui/sbk_ctl.c`;
`test_settings_file`, `test_settings_backup`, `test_sbk_screen`: every setting and string
round trip, format versions, refused lines, rotation, the offer's conditions, no card, a full
card, the hold at 1999 and 2000ms). [Reference](docs/Screens.md#sd-card-the-settings-backup).

### CSV (comma-separated values) and number parsing, log viewer

Built and tested against the fixture corpus; every report, `ATESTnnn.TXT` beside its CSV or
without it, `LIMITnnn.TXT` and the `SERVOnnn.TXT` of 0.21.0 and older, is listed by its
number after its run's CSV and opens in the text viewer FILES hosts, by the rule FILES
labels a report by (`log_select_lists()` in `shared/ui/log_select.c`,
`test_logview_report`); FILES' OPEN on each in ROOT, USER and BENCH opens it in the same
viewer, a CSV file there on LOGS' tab (`test_files_open`); the viewer
(`shared/ui/text_view.c`) shows a file of up to 1MiB with the bench's words in colour,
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
keyboard (`shared/ui/motor_logname.c`, `test_motor_logname`): dimmed with its reason, the
keyboard over ARM, closed by the home tag and by the bench leaving SAFE, one request per OK.
The panel's record of the log and the rename on the logger task under the card's job lock
(`firmware/panel/main/panel_log.c`, `panel_log_rename.c`) are not host-tested; not run on a
panel.

### File manager: FILES

Built and tested on the host (`shared/ui/files_screen.c`, `files_draw.c`, `files_events.c`,
`shared/files/fm_req.c`; `test_fm_req`, `test_files_screen`, `test_files_ops`,
`test_files_open`, `test_files_layout`, `test_files_rescan`): two panes over the SD card,
COPY, MOVE, RENAME, DELETE (a run's CSV with its report), NEW folder and empty text file,
INFO, paging of 48 entries, entries not listed counted; writes only while SAFE with no log
file open (`fm_gate()`), the bench's folders, the servo programmer's record and the files
the logger writes refused by `fm_rules.c`; a copy stops before its next 16KiB chunk on
CANCEL, ARMED or a run that starts logging. Opens from LOGS and from SETUP; OPEN hands a CSV
file in LOGS' three folders to LOGS and opens a text file, a report among them, in the
read-only text viewer. The name keyboard of RENAME, NEW and the screenshot popup edits at a
cursor (`shared/ui/ui_textkey_cursor.c`; `test_textkey_cursor`, `test_files_ops`): `<-` and
`->`, a tap in the field, typing and DEL at the cursor, a window of 48 characters that
follows it, RENAME of a file starting before the last full stop.

A labelled servo's folders (`test_fm_servo`, `test_files_open`, `test_wa_api`,
`test_wa_api_write`): `Servos` and each id folder in it are the place SERVO, with no RENAME,
MOVE or DELETE, DELETE also when empty; a folder that is no id and every file inside stay
free; `limit run_000.csv` to `servo run_999.csv` and their reports are runs and reports in an
id folder only; OPEN on a CSV there opens LOGS, read from that folder, in the import view
(LOGS' presets follow main's names). DELETE of a servo run's CSV takes its report along. A file the
logger has open in an id folder is busy as `log_marks_busy()` reads the marks; the marks of a
servo folder's runs come with the filing slice.

The requests run on the panel's task `cardjob` (`firmware/panel/main/panel_files.c`), not
host-tested; after each job the logger forgets its folders' numbering
(`log_series_forget_all()` in `shared/logfile/log_take.c`, `test_log_take`), so its next
take walks the folder; not run on a panel: the copy rate (logged on the console after each
copy), the stack left on `cardjob` and the times of files the panel writes are not measured.
The text editor (`shared/ui/text_view_keys.c`, the keyboard's editor mode in `ui_textkey.c`;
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

[Files](docs/Screens.md#files).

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
answer, REPLACE's ETag from `/api/info`; the editor's text box, its overlay, OVERWRITE's
pointer events and fill, and the browser's leave question are not run by any test.

The page is 64,045 bytes in English on an empty card; its load time on a panel is not
measured, and it is not run in a browser by any test. Not measured: the range, the time of
an erase and a write, what the glass shows during an erase, the free internal heap with the
radio and the display up, a scan and the C6's firmware version.
[Wi-Fi](docs/Screens.md#wi-fi), [migration](docs/FirstRun.md#1-flash-both-boards).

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
download's screen (`shared/ui/upd_screen.c`, `shared/ui/upd_remind.c`, `test_upd_screen`),
and SINGLE UPDATES, opened from OPTIONS: BACK, the home tag, leaving, one press at a time
and the rows' rectangles (`shared/ui/upd_single.c`, `test_upd_single`). The panel side is
`wifi_access_fetch_*()` over esp_http_client in `firmware/panel/components/wifi_access/`.
Not run on a panel or against GitHub: the API request of RELEASES on TESTING, the TLS
(transport layer security) handshakes, the durations of the check and the download, and the
free internal heap while a TLS connection runs are not measured.

[Updates](docs/Screens.md#updates).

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

Built and tested on the host (`shared/ui/ui_help.c`, the router's guide in `ui_router.c`;
`test_help_router`, `test_help_pages`): "?" in the band opens numbered marks and a dock with
up to 5 controls a page, 3 rows each. The menu has 4 pages. SERVO has 12 pages over its
tasks and OPTIONS' pages with 47 items (`shared/ui/servo_guide.c`), SUPPLY 3 with 12 items
on LIVE and the settings list's 2 with 7 (`shared/ui/supply_guide.c`, `ui_setlist.c`);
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
list's 2 (`shared/ui/motor_guide.c`; `test_help_motor`); none unless the bench is SAFE, as
either dock covers part of DISARM. ESC STICK has 2 pages on its list and 2 on a profile, the
note that says why RUN does not start among them (`shared/ui/esc_stick_guide.c`;
`test_help_stick`); none while a run is under way or its result shows. The other screens have
none yet. PREV and NEXT stand in the band, in the home tag's place, the
same on every page.

### Screenshot

Built and tested on the host (`shared/ui/ui_shot.c`, `shot_gate.c`, `shot_hold.c`,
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

Built and tested on the host (`shared/ui/screen_dim.c`; `test_screen_dim`):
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
the light 20% duty gives. [PANEL: Dim after](docs/Screens.md#panel-dim-after).

### Motor & ESC (electronic speed controller) screen

Built; reads `bench_state` from the link or the simulator. ARM, DISARM, STOP and the
throttle are written to the IOmcu's control page at every 50ms poll while the link is up;
switching to ARMED writes CLEAR on its own, then ARM, THROTTLE and MOTOR_POLES in one frame,
and a NACK to either leaves the panel SAFE. The throttle changes only while ARMED: while
SAFE, the slider, its `-1` and `+1` steps and the rotary knob are refused and the value is
0%, which every switch to SAFE returns it to; both bench screens read the value's state
(OFF, ARMING, LIVE, LEAVING) from `ui_value_gate.h` (`test_motor_arm`, `test_value_state`;
host suite only).

MOTOR & ESC and SUPPLY end in the common footer (`shared/ui/ui_footer.c`): the screen's name
with what it drives, the 2s hold, and OPTIONS, which opens the settings list
(`shared/ui/ui_setlist.c`, SETUP's category list as a widget) only while the screen drives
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
of SAFE keeping the grant and 30000ms ending it (`test_node_srv_grant`), the run's ARMs as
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

RUDDER (`shared/ui/servo_rudder_panel.c`, `shared/servo/servo_rudder.c`) shows the angle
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
box, the targets dashed (`shared/ui/servo_rudder_flap.c`; `test_servo_rudder_flap`,
`test_rudder_flap_view`; host suite only).

ANGLE SOURCE sets where the servo test, the LIMIT RUN and the run log take the angle from,
the AS5600, or the IMU or the angle node in AS5600 counts from count 0
(`shared/servo/servo_angle.c`, `test_servo_angle`, `test_servo_source_angle`,
`test_servo_source_node`). RUDDER AUTO
(`shared/servo/servo_rudder_auto.c`, `shared/ui/servo_rudder_auto_panel.c`) programs a KST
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
Its READY card (`shared/ui/servo_rudder_auto_ready.c`, `shared/ui/servo_ready.c`) gives
each check of the start gate one row, and the footer's HOLD 2s: ARM + START runs
`shared/servo/servo_start_seq.c`: PORT PWM, PROG 5V or the PD mini, the read-back within
1000ms, ARM, ARMED within 500ms, the run; a failed step names itself in the alert band
and switches every output off (`test_servo_start_seq`, `test_servo_ready`,
`test_servo_rauto_seq`, `test_prog5v_servo`; host suite only).
LIMIT RUN has the same READY card from `shared/ui/servo_limit_ready.c`, ten rows, nine from
`lim_blocked()`'s checks and ANGLE, which names the angle source and refuses nothing, and the same hold; the run ends SAFE, the PROG 5V kept
(`test_servo_limrun_ready`, `test_servo_limrun_seq`; host suite only).
LIVE, SWEEP and RUDDER show READY rows in the output card's place (PORT, SUPPLY, ARM; ZERO
on LIVE, ANGLE and ZERO on RUDDER), and their ARM runs the same steps where PORT PWM, PROG 5V or the PD
mini reads off: never the PD mini past 6.0V or beside a rail an INA3221 reads at 3.0V or
more, DISARM and a failed step all off, PROG 5V kept between SERVO screens
(`shared/ui/servo_drive_ready.c`, `test_servo_drive_ready`; host suite only).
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
under a run (`shared/ui/servo_lists.c`, `test_servo_settings_rows`; host suite only).
A bench that goes live under the profile a function opened closes it with its keypad,
choice list and warning, nothing in them taken, and an OK, pick or hold completed in that
frame is refused; LIMIT RUN's CURRENT keypad closes with its list; the hub's profile takes
an OK on an armed bench (`test_servo_profile_live`; host suite only).
RUDDER's and RUDDER AUTO's ANGLE rows open the ANGLE SOURCE list on a SAFE bench: the
AS5600, the IMUs of the last scan, NO IMU FOUND and SEARCH FOR IMU, which switches the IMU
on and scans once Bluetooth LE runs; a pick sets the source and binds an IMU
(`shared/ui/servo_angle_pick.c`, `test_servo_angle_pick`; host suite only).

AUTO and the LIMIT RUN program a Hitec servo through the Hitec programmer's run seam when
the screen's own SERVO reads HITEC D SERIES or HITEC CLASSIC (KST/CHASERVO goes to the KST
programmer), LEFT END and RIGHT END in
counts from 0xC2 on a D series servo and the raw cells 0x14 and 0x13 on a classic one. Each
screen's SERVO is a saved setting of its own, picked on its READY card or list and written
by nothing else (`shared/ui/servo_pick.c`, `test_servo_family_pick`;
`shared/ui/servo_limit_seam.c`, `shared/servo/servo_limrun_family.c`;
`test_servo_limrun_hitec` on the core, `test_servo_limit_hitec` and `test_servo_rauto_hitec`
through the screen and the Hitec programmer on the modelled D485HW and HS-5645MG; host suite
only).

### Plane set-up

`shared/plane`, host-tested (`test_plane`, `test_plane_run`, `test_plane_file`). No screen and no card
worker calls it yet, and no firmware links it. `plane.h` holds the 6 types (glider,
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
`Planes` is no place of the file manager's rules yet: FILES may rename or delete in it,
and a log folder may be named `PLANES`, which is the same folder on the card. A plane
whose name has a German letter is read on the Wi-Fi page and not written there.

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
3 records still load) and driven at boot with the output off; the command is not kept. A
wiring change while a module has answered waits for a state read sent after it and is taken
only if that read shows the output off (protocol 4.5). A live output whose input reads under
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
(`firmware/node`, `node_bal.c`); no node has run on hardware.

Built and host-tested: the panel's side of the balance node. Its client on the Bluetooth
LE hub (`shared/ui/bal_ctl.c`, `test_bal_ctl`, against a scripted host stack and node):
the scan by the balance role in the manufacturer data, INFO checked, the battery from the
STATUS on STREAM, a scan refused while ARMED and stopped at ARM, the no-index rpm after 2 reports without an edge, CONTROL writes
250ms apart at the least. Its readings, runs and solution (`shared/ui/nb_core.c`, pure C
with no panel header, and the panel's texts and instance in `shared/ui/node_balance.c`;
`test_node_balance`, and the ctest `nb_core`, which builds `nb_core.c` alone): the stale rule at 999ms and 1000ms, the quality word's order, a run
of 8 reports and its failures, and both methods end to end through the report's decode
against known imbalances (within 0.01g and 1°). SETUP > WIRELESS's BALANCE NODE entry
(`test_wireless_bal`; `test_bal_bind` from the tap on SCAN FOR NODE and BOUND NODE through
a model of the frame and `blec` glue to the controller and a node: a bind or a scan the
controller refuses says why on the band, a scan tapped while one runs too, and a settings
post read before the frame kept a bind leaves the bind and the address SETUP keeps),
BALANCE's readings and MOTOR & ESC's BALANCE tab
(`test_motor_balance`). The panel firmware runs it in the `blec` task (`panel_bal.c`); not
run on hardware.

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
automatic test's and the limit run's error ends ask SAFE (`servo_test_abort_error()`,
`servo_limrun_why_error()`; `test_servo_error_safe`, `test_servo_limrun_error`).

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
`test_cu_carrier` runs the rule for the generic image on the rbmod carrier (`fw_carrier.h`) at each
boundary (no signal, the INA3221 alone, the PD mini alone, both; each fact one step off; the logic
analyser image; board 2 after the switch) and the rbmod offer on UPDATES: READY on the carried
build, held by ARMED, the radio and an install, its band line and card reason, the 2s hold's START,
and a START held for the generic offer spent unused once the rbmod offer replaced it
(`coproc_update_start_fits()`); every IOmcu hold bound to the offer its press began on
(`upd_cu_view_t.offer_gen`, `upd_screen_coproc_gen()`): a hold under way when the offer changes ends
unfired and a completed one not yet taken is dropped, on UPDATES and on SINGLE UPDATES.
`panel_cu_rbmod_offer()` in `firmware/panel/main/panel_cu_images.c`, which gathers the facts from
the SENSE and SUPPLY pages, is not in the host suite.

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

Read on a beta bench on 2026-12-22 with images of main 0e3e9444b on the rbmod carrier. A
Graupner GR-16 on PPM (SUMO on output 8): 8 channels, 50Hz, frame 20,002us, mark 500us,
negative, FRAMES DROPPED 0 in 6,176 frames. RX>PWM drove an 1102HB servo on PWM02 from its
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
from the supply over ARM to the driven pulse and the leave.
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
protocol list, the count `N OF 8 SLOTS IN USE` with the refusal reason, a PAD column, and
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

The offsets are the 4MB module's rather than the 16MB board file's. The record is version 8,
308 bytes: the bindings, the supply's wiring, the current monitors' set-up, the phase tap,
the programming ports and the INA3221 map. Version 3 to 7 records load from the one-page
slots, with what they lack off, until the first version 8 save, and the sector holding the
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
`shared/ui/srv_win_log.c`, `test_log_node_cols`; [the columns](docs/Screens.md#servo-node-columns-in-a-run-file)).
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
against a model of the page as `link_pages.h` states it).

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
`test/host/ble_sim.h` and the owner's capture of the sensor's notifications). The reading
(`shared/bench/imu.c`, `test_imu`), the sensor's side: its commands, the calibration and the
gaps (`shared/ui/imu_sensor.c`, `test_imu_sensor` without a radio), the BLE link
(`shared/ui/imu_ble.c`), the controller that joins the two (`shared/ui/imu_ctl.c`,
`test_imu_ctl` against `ble_sim.h`), SETUP > WIRELESS > IMU with its scan and bind through
SEARCH, its live rows, ZERO, CLEAR ZERO and CALIBRATE's 2s hold on a hold row of the
settings list (`shared/ui/imu_view.c`, `shared/ui/wireless_imu.c`,
`shared/ui/ui_setlist_hold.c`; `test_wireless_imu`, `test_imu_pane`); SETUP has no IMU tile and the IMU's side of the panel's `blec` task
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
RUN and MEASURED take its degrees as read. The link has not run against NimBLE's answers or the sensor. `protocols/hc05`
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
table). No state of the scanner raises an alert. ACTIVE SERVO's list offers NONE alone; the SERVO
ID row's typed id comes with the SERVO LABEL rows.

SETUP > PANEL's last row, About rcbench (`about_screen.c`, `about_draw.c`, `test_about_screen`),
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

The SERVO LABEL rows (`servo_label_rows.c`, `test_servo_label_rows`) end
every SERVO list that carries DUT NAME: ID PREFIX (the name keyboard, 17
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
holds the 28 committed images. The Dial sends no EVENT while it shows LINK
LOST (`dk_link_lost()`, `test_dialknob_face`). The screen button's gestures
(`shared/dial/dial_button.c`): PRESS, HOLD, the switch-off's warning at
5,000ms and its choice OFF / KEEP ON, and the forget at 10,000ms, with no
panel gesture and no turn while the warning or the choice is up
(`test_dial_button`). Built, not run on the
device: the Dial's
firmware (`firmware/dial`, ESP-IDF v6.1 for the ESP32-S3; CI's `dial.yml`)
with the power latch, the encoder on PCNT, the buttons, the FT3267 touch
glass, the click per detent, the GC9A01 display with the faces and its
dirty-rectangle flush, the NimBLE peripheral with its bound panel, and the
USB console with the test build's hooks ([The M5Stack Dial](docs/Dial.md)).
Built and host-tested, not run with a Dial: the panel's side. The controller
on the panel's Bluetooth LE hub (`shared/ui/dial_ctl.c`, `test_dial_ctl`
against a scripted host stack and Dial: the link, INFO's protocol, the loss
at 999ms and 1,000ms, no loss without an EVENT or while SAFE, the scan
refused while ARMED, the bind, a reconnect that moves nothing, held buttons
that hand on nothing), the stream of the screen model with its rates and
SCALE (`shared/ui/dial_stream.c`, `test_dial_stream`), the frame's paths
into MOTOR & ESC and SERVO LIVE (`shared/ui/dial_panel.c`, `test_dial_motor`,
`test_dial_servo`: a 10s Dial press on ARM's place arms nothing, turns while
SAFE move nothing, PRESS and HOLD; `test_servo_dial_runs`: the HOLD ends
RUDDER AUTO and a limit run in each phase, the phases that hold the bench
SAFE included, and takes back an ARM on its way), SETUP > WIRELESS > DIAL
(`shared/ui/wireless_pane.c`, `test_wireless_pane`; `test_dial_bind` from
the tap on SCAN FOR DIAL and BOUND DIAL, SEARCH's found list, its bind
question and SCAN AGAIN, through a model of the frame and `blec` glue, the
controller and the hub
to the link UP, with an IMU and a power node bound to absent peers: the
pick's connect at most 5061ms after the tap; `test_wireless_pnode`,
`test_wireless_bal` the nodes' rows alike; SEARCH, the screen the scan
and bound rows of all three open, `shared/ui/wl_search.c`,
`wl_search_draw.c`, `test_wl_search`: each row opens it and the home tag
returns to the entry, the state line in each state, the found rows and
the bind question drawn where their taps land, BIND and CANCEL, a scan
refused while ARMED and while one runs, a bind refused behind a scan and
after the list changed between the tap and BIND or under the finger, and
40 view updates that keep the question and a held press), and the `blec` task's
and the control task's side (`firmware/panel/main/panel_dial.c`,
`panel_supply.c`). Built and host-tested, not run with a Dial: navigation
and SET (`shared/ui/ui_focus.c`, `ui_focus_list.c`, `ui_focus_screens.c`,
`test_dial_nav`, `test_dial_nav_hold`: the focus moves and wraps on the
menu, SETUP, SERVO's tiles and OUTPUTS' board view; a SELECT opens what a
tap opens; a SELECT on CLEAR ALL completes no hold; a number kept and
cancelled on its keypad, an on/off stepped and restored; SEARCH's devices,
SCAN AGAIN and its bind question; SERVO's SETTINGS list, with no focus
while a row's keyboard is open; no focus while the Dial is off or the bench ARMED; a
ring move writes two rings and leaves the screen as drawn; a list of 70
rows keeps RESET and SAVE; a dimmed panel woken by the Dial), with the
`overview-focus` frame-cost mode. The programmers' screens take no focus
yet. The battery's reading pin is unknown; the encoder's direction is not
measured.

### The power node on the panel

Built and host-tested, not run with a node: the panel's side of the power
node ([docs/Nodes.md](docs/Nodes.md), "The panel"). The controller on the
panel's Bluetooth LE hub, owner 2 (`shared/ui/pnode_ctl.c`, the power
role's handler on the rcnode central `shared/ui/rnode_ctl.c` that the
balance node's controller runs on as well, `test_rnode_ctl` with a third
handler; `test_pnode_ctl` against a scripted host stack and node: the profile's
UUIDs, INFO's protocol, role and INA228 set-up, UP, STALE after 300ms and
LOST, the scan refused while ARMED and stopped at the switch to ARMED,
power nodes listed by the role in the manufacturer data and nameless
balance nodes not, the bind, the RUN marker at the switch to ARMED, after a
drop within the run and after a node restart under another tag; the LANG
write once a link and once a language change, after a RUN write owed, and
a node that refuses it keeping its link). The readings
(`shared/ui/pnode_meter.c`, `test_pnode_meter`: the mean of the windows
since the last read, stale after 300ms, a clipped window at the full scale
of INFO's range and shunt, the run's peaks with the node's RUN extremes
under its tag, the totals as differences of the 40-bit accumulators with
the restart rule, the scaling against `ina228_calibrate()`, and the
dropout rule of `servo_gap.h` at 299ms, 300ms and 301ms and a second gap
9.9s and 10.1s after the first, for a motor run and not for a servo run,
the totals baseline at 500ms and 501ms, and the ARM refusal with the node
OFF or without a reading in the last 100ms). SETUP > WIRELESS > POWER NODE with
INA228 SOURCE, which keeps its value while ARMED and says so on the band
at a press (`shared/ui/wireless_pnode.c`, `test_wireless_pnode`;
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
shunt setting (`firmware/node/main/node_pwr_sens.c`, `test_node_pwr_sens`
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
display node"; `firmware/node`, `sdkconfig.s3_es3c28p`, 775,200 bytes,
49.3% of a slot). The screen's logic and drawing (`node_view.c`,
`test_node_view`: the formats at their limits, 0.00V to 99.99V, -999.9A to
999.9A, 18000W and the decimal under 100W, no `-0.0`; the highest and lowest
of single windows and their resets; the RESET button's tap and no hold; the
touch map; the
texts English without a link; the fit of the widest values and texts; a
frame that redraws only what changed) and its 6 screenshots
(`tools/render_node.py --check`). The ILI9341V set-up, the touch's
orientation, the SPI clock of 20MHz on this board, the I2C socket's pin
order and the RAM left for Bluetooth LE at run time are not measured. The
panel sends the display node's image `rcbench-node-display-<version>.bin`
from the power node's row once the node's INFO names the ES3C28P: the
image the row picks for each board, the check of the board, chip and kind
before the first byte at every mismatch, the asset's name and card path
at the widest version, a release without its `SHA256SUMS` line, and the
version, size and signature checks (`test_devimg_board`); the row's and
the step's DISPLAY NODE, 1.85 NODE and C6-1.47 NODE names and the band's
names in both languages, each in its field (`test_upd_dev`); the
board kept over the update's hold, a reconnect with INFO unread and a bind
of the same address, with the owed display update kept, and cleared with
the owed update dropped on another address and an unbind
(`test_pnode_ctl`).

The display node's LED strip light core is built and host-tested
(`shared/ledstrip/`, `test_ledstrip`, `test_ledstrip_cap`); no driver sends
it yet. It covers 28 WS2812B LEDs at 160 LED/m. A mode turns its input into
a share of 0 to 255. POWER is window power over the run's peak power, 0
under a 100W peak. TEMPERATURE runs from 24C to 70C on the hottest sensor
and is dark without one. The share picks a colour from teal (26, 217, 242)
to orange (255, 89, 20) along share^0.8. The ramp is a 768B table written by
`tools/gen_ledstrip_ramp.py`. Brightness runs linear from 38 (15%) to 255.
The top bar chip takes the ramp colour before brightness.

The 0.80A cap works on the final G, R, B bytes, integer only, with 20mA a
channel at 255 and 2.1mA idle a LED. It allows a byte sum of 9,450 on 28
LEDs; a larger sum scales every byte by 9,450 / sum, floored. A re-check
from the bytes turns a frame above 800,000µA all off. Full white comes out
at 28 x (112, 112, 112), 796,683µA. The suite runs every uniform colour
(2^24), 10^6 random frames, every byte sum from 0 to 21,420, strips of 1 to
400 LEDs and every mode through the cap. The channel and idle currents are
the owner's figures; the strip's real draw is not measured.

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

Built and host-tested: the servo role on the ES3C28P for the remote servo
node ([docs/Nodes.md](docs/Nodes.md), "The servo node"; `firmware/node`,
`sdkconfig.servo`, 478,960 bytes, 30.5% of a slot). Its safety decisions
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
`link_host.c` and `link_uart.c`. The panel has no client for it.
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
(`firmware/node/main/node_bui*.c`, `node_rdisp.c`, the parts in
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
steps and the power popup's answers. The Waveshare ESP32-C6-Touch-LCD-1.47
shows the same screens on its 172 x 320 frame ([docs/Nodes-c6147.md](docs/Nodes-c6147.md)):
targets of 70px (7.2mm), BACK as the strip's first button, `-` and `+`
for SHUNT and LENGTH, `<` `>` `-` `+` for NAME; turned to 320 x 172, the
boot screen, the ANGLE home and the popups. `test_node_bui` holds every
screen on both of its frames, `test_node_bui_nav` its BACK, steppers, NAME
and turns. `render_rnode.py --check` holds 52 committed screens of the
1.85, 49 of the C6-1.47 upright, 25 turned and 5 with USB-C BOTTOM per
language. The images
build. One mutex serializes drawing with the boot face drawn
before it, touches reach the latch as activity, and the strip gets its
all-off frame before the latch is released.

### The angle node

Host-tested, in no firmware image: the angle maths of the ANGLE role for
the Waveshare ESP32-S3-Touch-LCD-1.85 and its QMI8658 IMU (inertial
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
(`shared/ui/ang_node.c`, `test_ang_source`: X as roll and Y as pitch,
yaw 0.0; the reading, still time and rate equal to a model fed the same
angles through `imu_feed_angles()`; stale at 300ms with the gap timed at
the stale point; the zero the frame's angles, across the ±180° wrap, its
generation raised by ZERO, CLEAR ZERO, a bind, an unbind and OFF; no
angle handed out while the frame flags NODE AXIS too steep, and the first
level frame after a steep stretch seeding NODE FILTER; NODE
FILTER held to 1 to 50 and seeded on each link, on the 1.85 and the
C6-1.47). The servo runs read it as the IMU's (`test_servo_node_source`:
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
compare, an ABORT and a lost link during the install, and a lost link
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
(`shared/ui/upd_dev.c`, `test_upd_dev`, the page's guide in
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
(`shared/ui/upd_wizard.c`, `test_upd_wizard`, `test_upd_wizard_map`), fed
`bound` apart from connected and Bluetooth LE's state by `panel_devupd.c`;
the refusal of the supply's ON, PROG 5V's ON and a programmer's start under
each update and the alert that names it (`fw_upd_refuses()`,
`upd_refusal_line()`, `test_fw_c6`, `test_upd_c6`); UPDATES' steps drawn: on a 16px grid over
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
languages (`shared/ui/upd_wiz_view.c`, `shared/ui/upd_wiz_card.c`,
`test_upd_wiz_view`); and each node client's hand-over and take-back: the
update's hold ends the link with no STALE or LOST at any ms, keeps it
ended through SETUP's values for 30s, takes no packet, and the take-back
reconnects and reads the node's version from its first STATUS
(`pnode_ctl_hold()`, `pnode_ctl_target()`, `test_pnode_ctl`;
`bal_ctl_hold()`, `bal_ctl_target()`, `test_bal_ctl`). Built, not run on
a device: the device side on NimBLE with ESP-IDF's OTA (over-the-air)
calls and the rollback mark (`firmware/devota`) in the Dial's image and
both node roles', and the panel's side
(`firmware/panel/main/panel_devupd.c`, the hooks in `panel_dial.c`,
`panel_pnode.c` and `panel_bal.c`) with the three images embedded. The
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

### Pass-through (remote servo node)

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

### rsn9 servo rail controller

`shared/rsn9` starts, tests, watches and stops the rsn9 board's servo
rail by the rules F1, F6 to F9, F11 and F13 of the rsn9 integration notes,
section 10.1. Every pin and bus goes through `rsn9_hw_t`; the IOmcu's rsn9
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
stops the rail after it, with the fall times measured: the rsn9 console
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
the heartbeat, a BEC, the claimed bit, the write hold, `RAIL` 0). `test_rsn9_prog` holds the rules on the controller
and the board model, `test_rsn9_prog_esc` and `test_rsn9_prog_yge` run an
ESC wire and a YGE session on them. Not measured on hardware: the time
from a session's ON to its output on (616ms for a first start on the
model, 128ms for a later one), and how fast RAIL falls when a session
lowers the set point with no load.

On the rsn9 board I2C0 (SDA GPIO 4, SCL GPIO 1) is the rail controller's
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

Not started.

### Servo limit search

Built; HOLD 2s: ARM + START on the SERVO LIMIT RUN screen switches PORT PWM and the
supply on, reads them back, arms and runs it (`shared/servo/servo_limrun.c`) in 10us steps on INA3221 CH1's 50ms windows, bound
above 1.8 x the free current and +0.15A: on a SERVO PWM pin from PULSE CENTER to PULSE MIN
and PULSE MAX; on the programming port after a read session, from the servo's NEUTRAL to its
own PULSE LOWER and PULSE UPPER, refused before any drive when those lie outside PULSE MIN
to PULSE MAX. SERVO PULSES at 1000-2000 writes PULSE LOWER and PULSE UPPER to 1000.0 and
2000.0us in that read session.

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
or the carrier programming port's fixed 5V supply. Without either, SEARCH + PROGRAM and
SERVO PULSES at 1000-2000 are unavailable for those families. A Hitec D series servo saves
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
The panel's half (`shared/bench/yge_link.c`, `yge_prog.c`, `yge_prog_file.c`) follows the page
on every panel: CLOSE at the first read after a restart, ARM refused and the band's SAFE chip
while a pin is held, the page's errors followed to all outputs off; no screen yet.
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
registry are tested on the host. Every profile is unverified and carries no beep timing. The
nine profiles for YGE ESCs name where the stick rests while the menu sounds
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
order; a sweep of lost beeps against entry times stores no wrong value in the simulation. A
planned end switches the supply off before the stick moves. The list shows the makers, then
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

Selection gestures then move the stick while the ESC is powered. MANUAL INTERVENTION
REQUIRED on a profile's page and a MANUAL tag in the list show the steps. The modelled
supply can reproduce the simulated ESC's current, but RUN refuses a simulated supply
(`sp_bench_why()`). Every beep timing is a default in the settings, not a measurement.
[Reference](docs/StickProgramming.md).

### Measurement front end

Parts chosen, nothing fitted: the INA228 as motor monitor and three TPS55285 servo
converters with a fourth as the adjustable supply (owner, 2026-09-30); 7 INA3221 port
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
  back to 0 on its own for it (owner decision 2026-12-05, as a TPS55285): the soft
  start ramps down from the measured output. With FPWM 1 the boost leg returns the
  charge to VIN within the -1.0A clamp (12V to 5V without load on the plant); with
  FPWM 0, or more than that clamp takes, a braking stop follows and the discharge's
  VLIM steps pull the output down through the clamp, under the same interval and
  energy rules, until the stop ends below 112.7% of the target. From the first step
  until the VLIM level read back covers the target again, TRIP_Vk does not count
  (TRIP_Ik does), CLAMPk is no over-voltage event, and no start is sent.
- Faults latch both converters (D4) and clear both OE bits; a DAC read-back latch
  stops both too (owner decision 2026-12-05). Three failed read-backs in a row take
  about 11ms at 100kHz (3.6ms per write and read-back; accepted by the owner), and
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

The programmers' common frame (`shared/ui/include/sprog.h`, `shared/ui/sprog.c`,
`sprog_draw.c`, `sprog_page.c`): one page shape (tabs, a row grid of 5 lines at a 56px pitch,
the SERVO head, notes with a pager, the bottom line), the presses (tap, 2s hold due on the
next tick, STOP on the press from any contact, step keys with repeat), the keypad, the
keyboard, lists of up to 7 entries and hold pages with folding and parts. It is built and
host-tested on a fake brand of 2 tabs and 9 rows (`test_sprog`, `test_sprog_draw`,
`test_sprog_page`). Both programmers draw, take presses and open their editors and pages
through it: a brand fills the view and switches on the frame's result; the frame calls no
brand: [the frame and what a new brand supplies](docs/Screens.md#servo-programmer-frame).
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
(`shared/bench/hitec_prog.c`, `shared/ui/hitec_panel*.c`,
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
Hitec servo (`shared/bench/hitec_prog_run.c`, `shared/ui/hitec_panel_run.c`: LEFT END and
RIGHT END in travel units, the run's 2s start hold as the consent, the backup file before
the run's first write) are host-tested against the same page and servo model
(`test_hitec_prog_run`, `test_hitec_panel_run`) and used by LIMIT RUN and RUDDER AUTO
through `servo_limit_seam.c`: [Runs](docs/HitecProgrammer.md#runs). MOVE SERVO on the D
series TRAVEL tab (`shared/bench/hitec_move.c`, `shared/ui/hitec_panel_move.c`: the horn
moved to the position edited while SAFE, `-`/`+` keys, the judges, the end with the servo's
restart and a compare, every hard end an error) is host-tested against the page and a servo
model whose horn follows its target (`test_hitec_move`, `test_hitec_panel_move`); its
thresholds are not measured on a bench: [MOVE SERVO](docs/HitecMove.md). FIND STOP inside
the same loop (the search from the neutral outward to a bind, the end point into the draft,
nothing written) is host-tested against the same model with a horn held at a block
(`test_hitec_find`, `test_hitec_panel_find`).

### Servo label

The label of a servo id for a Supvan T50M Pro label printer is built and host-tested; the
debug console prints it, no screen does yet. `shared/ui/label_bitmap.c` holds the printer's column-major bitmap,
48 bytes a column, least significant bit first; reading (0, 0) on a 40x30mm roll is column 0,
head row 351, and (319, 223) is column 223, head row 32 (`test_label_bitmap`).
`shared/ui/label_layout.c` places the QR (Quick Response) code from the vendored qrcodegen
1.8.0 (`third_party/qrcodegen`) at level M, versions 1 to 3, quiet zone 2 modules, beside or
over the prefix, the serial and DUT NAME, for rolls of 15 to 48mm by 20 to 100mm
(`test_label_layout`). Where the height drops a DUT NAME line, the id is joined in one line over DUT NAME in
smaller faces; where no pair of faces fits, DUT NAME stands alone and the id is in the code
only: on 25x25mm `WING LEFT` is one line of 10x20.
`render_label` writes a label as a PNG in reading orientation; the host
suite compares 11 labels with `test/host/fixtures/label/`, and `test/tools/test_label_qr.py`
decodes their codes with OpenCV or zbarimg. Print quality and a scan of a printed label are
not measured.

`shared/ui/print_ctl.c` is the printer's Bluetooth LE client on the `blec` task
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

The screens' side of printing is `shared/ui/print_req.c` (the requests and the view the frame
task reads) and `shared/ui/wireless_printer.c`: SETUP > WIRELESS > PRINTER with 8 rows, SEARCH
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
`protocols/printers/README.md`). The panel's label printer runs it with
the built-in T50M Pro file (`test_print_ctl_spec`, `test_label_geom`). The reader takes a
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
files (`prn_parity`). The engine calls `memcpy()`, `memset()`, `memcmp()`
and `strlen()` only (`prnengine_symbols`). `orgsta-s001.prn` (MIT)
describes the ORGSTA S001 from the station's decode of 2026-12-02;
`test_prn_s001` runs it against a fake S001 byte for byte. Its 12mm
labels take the narrow layout (`test_label_narrow`): the code at 3 dots a
module. No S001 label has printed from the panel yet, and the reading of
3-dot codes by a phone or scanner is a station check.
`shared/ui/prn_ble.c` builds a `protocols/bleuart` profile from a spec
(`prn_profile_of()`) and lists a scan's devices by `prn_match()` over
several specs (`prn_ble_match()`), each with its spec's index and score
(`test_prn_ble`). The central writes up to 244B without response as
`BLEU_ACT_WRITE_NR_EXT` and sends it again 10ms after full host buffers,
for up to 1,000ms (`test_bleuart_ext`); a service in the Bluetooth base is
searched in 16 bits (`test_bleuart_profile`).
The panel reads up to 16 card files of `BENCH/PRINTER/CONF` beside the
built-in file into an index (`shared/ui/prn_index.c`): each file's id,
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

Directories only. `git ls-files <directory>` lists the files of one.

```
rcbench/
  README.md  README-de.md  STATUS.md  CHANGELOG.md  CHANGELOG-0.9.md
  CONTRIBUTING.md  SECURITY.md  LICENSE  NOTICE  .gitattributes  .gitignore
  .clang-tidy  .cppcheck-suppress  ruff.toml  codecov.yml  Doxyfile
  .github/workflows/      ci · docs · pages · release
  docs/                   the wiki source, English and German
  tools/                  generators, checks and analysis scripts
  test/tools/             pytest cases for the tools
  test/host/              one suite over shared/ and protocols/;
                          fixtures/ holds the CSV corpus
  hardware/               board design record: README, STATUS, docs/
  testbench/              the measurement bench: README, WIRING, host scripts,
                          decoders
  configurator/           the bench configurator web page (own README)

  shared/                 pure C: no ESP-IDF, no pico-sdk, no FreeRTOS types
    artwork/ gfx/ touch/ ui/ settings/ logfile/ link/ bench/ outputs/
    safety/ servo/ can/ esc/ sense/ fwupdate/ webaccess/ la_sr/ text/ files/
    clock/ vibe/ dial/ scanner/ rxbus/ plane/

  protocols/              one module per external interface: a pure C core,
                          its RP2350 pin driver in rp2350/, a README.md
    dshot/ ppm/ ppmin/ sbus/ sumd/ crsf/ exbus/ openyge/ pdmini/ phase_tap/ passthru/ kst/ hitec/
    escwire/ hc05/ bleuart/ dialknob/ supvan/ prnengine/ tps55285/
    mcp4728/ la/ rxuart/
    printers/             label printer files (.prn): data, no code

  firmware/panel/         ESP-IDF: main/, components/, sdkconfig.defaults,
                          partitions.csv
  firmware/iomcu/         pico-sdk: src/, include/
  firmware/rpbb/          pico-sdk: the rpbb converter firmware, src/,
                          include/, boards/, core/ (host-tested)
  firmware/dial/          ESP-IDF: the M5Stack Dial, main/, sdkconfig.defaults,
                          partitions.csv
```

### Who compiles what

| Module | panel | iomcu | host |
| --- | :-: | :-: | :-: |
| `gfx` · `touch` · `ui` · `settings` · `logfile` · `files` | yes | | yes |
| `link` · `bench` · `outputs` · `servo` · `safety` · `can` · `text` · `mstime` · `fwupdate` · `rxbus` · `sumd` · `crsf` · `exbus` | yes | yes | yes |
| `artwork` · `esc` · `webaccess` · `clock` | yes | | yes |
| `ppm` · `i2c_txq` | | yes | yes |
| `sense` · `pdmini` · `phase_tap` · `kst` · `hitec` · `dshot` · `passthru` | yes | yes | yes |
| `escwire` · `openyge` · `la` · `rxuart` · `sbus` · `ppmin` | yes | yes | yes |
| `witmotion` · `la_sr` | yes | | yes |
| `hc05` · `dial` · `ledstrip` · `mcp4728` | | | yes |
| `tps55285` · `rsn9` | | yes | yes |
| `ncore` · `plane` | | | yes |
| `bleuart` · `dialknob` · `vibe` · `rcnode` · `bleota` · `devupd` · `scanner` · `supvan` · `prnengine` · `prnfiles` | yes | | yes |

Each module carries one `CMakeLists.txt` that registers an IDF component under
`ESP_PLATFORM` and a static library otherwise. The panel sets
`EXTRA_COMPONENT_DIRS`; the IOmcu and the host suite use
`add_subdirectory()`. Includes are flat: `#include "gfx.h"`. A module under
`protocols/` includes nothing from the rest of the tree, and its `rp2350/`
folder is built by the IOmcu only; `tools/check_protocols.py --check`
fails on an include that leaves the module and on a public header that does
not compile as C++17.

## Tests and CI

CI (continuous integration) runs the workflows below on GitHub Actions.

| Workflow | Trigger | What it does |
| --- | --- | --- |
| `ci.yml` | push to `main`, the label `ci` added to a pull request, tag `v*`, manual | on Ubuntu 26.04: the host suite in five parallel jobs, joined by the job the branch ruleset requires; the same suite under ASan (AddressSanitizer) and UBSan (UndefinedBehaviorSanitizer); coverage `--check`; the Codecov upload in a job of its own that no required check needs, which fails when the upload fails; the font, screenshot, fit, translated-format, docs, mutation-run figure and wiki-link checks; `check_protocols.py --check`; `pio_budget.py --check`, the PIO and DMA budget of every board; clang-tidy 22.1.8 and cppcheck 2.17.1 over `shared/`, the cores under `protocols/` and `test/host/`, cppcheck's warning, performance and portability classes over `firmware/` and the pin drivers under `protocols/`, and ruff with its docstring (D) rules; the pytest cases of the tools (`test/tools/`); `tools/doc_check.py --check`, the Doxygen comments of the C sources against `tools/doc_check_baseline.txt`, which on a pull request also fails on any warning in a C file the pull request adds or on a line it changes, on a C file it changes that has no `@file` block with a `@brief`, and on a comment block without `@brief` it adds or edits; on a pull request `tools/mutate.py` on the changed lines of `shared/` and of the cores under `protocols/`, which reports survivors and does not fail on one; the panel build on ESP-IDF (Espressif Internet-of-Things Development Framework) v6.1 for the ESP32-P4, with the check of the generated sdkconfig against `sdkconfig.defaults`, of the image against its update slot, of the embedded IOmcu image, of the touch injector and of exFAT, and a second build without the injector; the pico-sdk build of the IOmcu with `pinmap_check.py` and the stack check of its two cores, a second build with `-DSENSE_TRACE=ON`, with the same stack check, that fails when the default image holds a trace symbol, and a third with `-DIOMCU_CONSOLE=ON`, with the same stack check, that fails when the default image holds a console symbol, and the SRAM margin check of every IOmcu image (`tools/check_ram.py`); firmware artifacts including a merged panel image for offset 0 |
| `docs.yml` | push to `main` touching `docs/`, manual | waits for the CI run on the same commit (`tools/ci_gate.py`, at most 5400s) and publishes `docs/` to the GitHub wiki when it passed |
| `mutation.yml` | Sunday 03:17 UTC, manual | the mutants of the lines of `shared/safety` and `shared/outputs` (10553 mutants in 134 files) in 6 parallel shards, no mutant limit; `shared/safety` leads the list, `arming.c`, `heartbeat.c`, `stop_latch.c`, `touch_loss.c` and `prog5v_lost.c` at its head, and shard i takes every 6th mutant from place i; no mutant is started after 18000s in a shard, about 428 mutants at 42s each, so the 1213 mutants of `shared/safety` run every week and about 1,355 of the 9340 of `shared/outputs`; a shard that leaves mutants unrun says so in a warning annotation and in its summary, with the count for each file; does not fail on a survivor or on mutants left; the result is the artifacts `mutation-full-0` to `mutation-full-5` and the job summaries |
| `release.yml` | tag `v*`, manual for a tag | waits for the CI run on the tagged commit and, when it passed, builds both images, packages them with checksums, creates a release, a pre-release for a release candidate or an odd minor number (`tools/release_kind.py`); beside that, without holding the release back, runs the configurator data check (`configurator/core/tools/check-annotate.sh --warn-only`) and shows each warning, such as a release tag newer than the configurator data, as an annotation and in the run summary |
| `dial.yml` | called by `ci.yml` and `release.yml` | the M5Stack Dial's image on ESP-IDF v6.1 for the ESP32-S3 and its test build with `RCBENCH_DIAL_HOOKS=ON`; the generated sdkconfig against `sdkconfig.defaults`, both images against their update slot, no hook in the released image; artifact `dial` |
| `rpbb.yml` | called by `ci.yml` | the rpbb converter firmware on pico-sdk 2.3.0 for the RP2354B, with every function of its GPIO map checked against the SDK's `io_bank0.h` at compile time; artifact `rpbb` |
| `pages.yml` | the label `ci` added to a pull request, and a push to `main`, touching `configurator/`, `help/`, `docs/img/`, the help generator, the `Doxyfile` or `tools/install_doxygen.sh` (a push to a pull request starts no run); a push to `main` touching the C sources as well | type check, tests, data check, size budget and Playwright browser tests of the configurator; the web help; the C API (application programming interface) reference built by Doxygen 1.18.0; on a push to `main` it publishes the built page to GitHub Pages, with the help under `help/` and the API reference under `api/`. A run that changes only the C sources, the `Doxyfile` or `tools/install_doxygen.sh` builds the configurator page without its checks and runs no Playwright test |

Not in CI: clang-tidy over `firmware/`, which needs the ESP-IDF and pico-sdk headers to
compile each file, and cppcheck's style class over `firmware/`, which reports 12 findings
there with cppcheck 2.17. The cppcheck step over `shared/`, `protocols/` and `test/host/`
resolves the headers under `shared/*/include`, `protocols/*/include` and `test/host`, and
reports no finding. clang-tidy reports none over the same files except
`test/host/render_screen.c` and `test/host/bench_frame.c`, which CMake does not build and so
have no compile command; `tools/render_ui.py` builds the first with `-Werror`, and cppcheck
reads both. The firmware check enables cppcheck's warning, performance and portability
classes. A completed CI wait for `docs.yml` and `release.yml` is not recorded here.

The host suite is 1010 binaries, one line per case: `test_gfx`, `test_gfx_faces`,
`test_gfx_subpixel`, `test_gfx_clip`, `test_gfx_damage`, `test_gfx_turn`, `test_gfx_sprite`,
`test_gfx_ring`, `test_gfx_rrect`,
`test_layout`, `test_touch_map`, `test_overlays`, `test_touch_merge`,
`test_touch_merge_multi`, `test_inj_line_id`, `test_inj_emu`, `test_inj_multi`, `test_nav`,
`test_nav_tiles`, `test_menu_openers`, `test_nav_alert`, `test_nav_mark`,
`test_nav_contact`, `test_nav_drag`, `test_nav_stop`, `test_nav_bubble`, `test_band_hwstop`,
`test_help_router`, `test_help_pages`, `test_help_guides`, `test_help_setup`,
`test_help_outputs`, `test_help_logs`, `test_help_files`, `test_help_net`, `test_help_motor`,
`test_help_stick`, `test_widgets`, `test_slider_fingers`, `test_footer`, `test_setlist`, `test_hold_hint`, `test_hold_flash`, `test_hold_button`, `test_action_fill`,
`test_workbench`, `test_prog_registry`,
`test_keypad`, `test_keypad_sign`, `test_keypad_rows_setup`, `test_keypad_rows_stick`,
`test_keypad_rows_motor`, `test_keypad_rows_supply`, `test_keypad_rows_servo`,
`test_keypad_rows_kst`, `test_pinlist`, `test_bench`, `test_supply`, `test_supply_screen`, `test_supply_stop_fingers`,
`test_supply_screen_tasks`, `test_supply_pdmini`, `test_supply_screen_home`,
`test_supply_screen_draw`, `test_supply_layout`, `test_prog5v_box`, `test_prog5v_lost`,
`test_prog5v_wire`, `test_prog5v_servo`, `test_prog5v_supply`, `test_prog5v_input`, `test_prog5v_input_hitec`, `test_prog5v_leave`, `test_prog5v_leave_hitec`, `test_pdmini`, `test_motor`,
`test_motor_draw`, `test_motor_throttle`, `test_motor_arm`, `test_motor_workbench`,
`test_motor_program`, `test_motor_layout`, `test_motor_logname`, `test_value_state`, `test_servo`,
`test_servo_knob`, `test_servo_two_drags`, `test_servo_two_drags_sweep`, `test_servo_drag`, `test_servo_repaint`, `test_repaint_parts`,
`test_frame_work`,
`test_servo_dial_sweep`, `test_servo_letgo`, `test_servo_curve`, `test_servo_supply`,
`test_servo_restore`, `test_servo_run`, `test_servo_run_gaps`, `test_servo_target`,
`test_port_ref`, `test_servo_node_target`, `test_servo_node_link`, `test_servo_node_run`,
`test_servo_node_drive`, `test_servo_node_steps`, `test_servo_node_limrun`,
`test_servo_node_runs`, `test_servo_node_tags`, `test_servo_node_start`, `test_servo_node_gap`,
`test_rio_pulse`,
`test_servo_rail`, `test_servo_meter`, `test_servo_settings`, `test_servo_trim_keypad`,
`test_servo_test_panel`, `test_servo_error_safe`, `test_servo_limit_panel`,
`test_servo_workbench`, `test_servo_arm`, `test_arm_refused`, `test_safe_press`,
`test_analyser`,
`test_esc_stick_panel`, `test_esc_stick_panel_phases`, `test_esc_stick_panel_list`,
`test_esc_stick_panel_steps`, `test_esc_stick_panel_makers`, `test_esc_stick_panel_hold`,
`test_esc_stick_panel_touch`, `test_esc_stick_panel_home`, `test_esc_stick_panel_keypad`, `test_esc_stick_panel_source`,
`test_esc_stick_layout`, `test_balance`, `test_battery`, `test_instruments_layout`,
`test_settings`, `test_settings_screen`, `test_settings_gesture`, `test_settings_pins_hub`,
`test_settings_carrier`, `test_sensors_carrier`, `test_sensors_pane`, `test_settings_leave`,
`test_settings_folders`, `test_settings_file`, `test_settings_backup`, `test_sbk_screen`, `test_settings_sensors`, `test_settings_keypad`,
`test_settings_rows`, `test_settings_grid`, `test_setting_keypad_eq`, `test_log_numbers`, `test_log_reader`,
`test_log_csv`, `test_link_crc`, `test_link_pages`, `test_link_watchdog`,
`test_link_loopback`, `test_link_bringup`, `test_link_read_split`, `test_link_retry`, `test_link_can`, `test_link_uart`, `test_link_uart_loopback`, `test_link_uart_retry`,
`test_link_sha256`, `test_link_update`, `test_link_artxfer`, `test_link_drawing`,
`test_art_store`, `test_art_fetch`, `test_outputs`, `test_outputs_hw`,
`test_outputs_hw_ports`, `test_out_render`, `test_outstore`, `test_outstore_range`, `test_can_timing`, `test_can_selftest`,
`test_mcp2515`, `test_can_txq`, `test_link_reply_order`, `test_heartbeat`, `test_arming`, `test_stop_latch`, `test_stop_hold`,
`test_safety_gate`, `test_flash_gate`, `test_reset_cause`, `test_boot_diag`, `test_touch_loss`,
`test_frame_watch`, `test_loop_watch`, `test_error_stop`, `test_error_sites`, `test_error_remote`, `test_error_steps`, `test_servo_limit`,
`test_servo_limrun`, `test_servo_limrun_gaps`, `test_servo_limrun_abort`,
`test_servo_limrun_error`, `test_servo_limrun_report`, `test_servo_limrun_rows`, `test_servo_sync`,
`test_servo_sweep`, `test_servo_move`, `test_servo_test`, `test_servo_brownout`,
`test_servo_brownout_page`, `test_servo_test_judge`, `test_servo_test_replay`,
`test_servo_test_enc`, `test_servo_gap`, `test_servo_report_width`, `test_servo_test_win`,
`test_servo_test_win_read`, `test_servo_test_win_chain`, `test_servo_page`,
`test_supply_page`, `test_supply_hold`, `test_supply_boot`, `test_sense_page`,
`test_sense_i228_setup`, `test_supply_link`, `test_supply_keep`, `test_sense_link`,
`test_sense_clip_alert`, `test_sense_link_view`, `test_sense_map_link`, `test_sense_win_link`,
`test_sense_limit_link`, `test_log_cols`, `test_log_throttle`, `test_sense_windows`, `test_servo_source`,
`test_sbus`, `test_sbus_pio`, `test_sbus_out`, `test_sbus_page`, `test_sbus_line`, `test_sbus_servo`, `test_sbus_copy`, `test_out_copy`, `test_copy_pick`, `test_sbus_link`, `test_servo_sbus`, `test_servo_link_sbus`, `test_dshot_frame`, `test_dshot_telem`, `test_dshot_edt`, `test_dshot_cadence`, `test_out_dshot`, `test_ppm`, `test_ppmin`,
`test_outbind`, `test_outbind_take`, `test_board_fix`, `test_board_fix_rsn`, `test_board_fix_rsn9`, `test_iomcu_pins_gen`, `test_iomcu_pins_rbmod`, `test_iomcu_pins_rsn`, `test_iomcu_pins_rsn9`, `test_chip_gate`, `test_power_page`, `test_rsn_pio`, `test_rsn_throttle`, `test_prog_rail`, `test_prog_rail_bits`, `test_prog_rail_kst`, `test_prog_rail_hitec`, `test_prog_rail_off`, `test_prog_rail_pass`, `test_prog_rail_esc`, `test_prog_rail_yge`, `test_rail_bind`, `test_outputs_screen`, `test_outputs_screen_draw`,
`test_outputs_screen_off`, `test_outputs_screen_copy`, `test_outputs_screen_port`, `test_outputs_screen_carrier`,
`test_prog_choice`, `test_layout_screen`, `test_ports_view`, `test_rbmod_order`, `test_outputs_layout`, `test_outputs_view`,
`test_picker_screen`, `test_picker_screen_hold`, `test_picker_screen_copy`, `test_picker_screen_table`,
`test_picker_tags`, `test_pin_take`, `test_pin_take_grid`, `test_picker_layout`, `test_picker_cat`, `test_board_drawing`, `test_busfault_screen`, `test_busfault_reconnect`,
`test_coproc_update_screen`, `test_upd_coproc`, `test_cu_carrier`, `test_plane`, `test_plane_run`, `test_plane_file`, `test_upd_layout`, `test_text`, `test_text_formats`,
`test_openyge_frame`, `test_openyge_status`, `test_openyge_params`, `test_openyge_map`,
`test_openyge_guard`, `test_openyge_session`, `test_openyge_session_write`, `test_openyge_file`,
`test_analyser_supply`, `test_rxu_cfg`, `test_rxu_ring`, `test_rxu_edge`, `test_rxu_burst`, `test_rxu_block`, `test_rxu_pio`, `test_rxu_ppm_pio`, `test_rxu_line`, `test_rx_port`, `test_rx_port_prop`, `test_rx_port_yge`, `test_rx_port_ppm`, `test_rx_link`, `test_rx_link_buses`, `test_rx_link_ppm`, `test_rx_link_rate`, `test_rx_link_frames`, `test_rx_rate_shown`, `test_rx_pass_sumd`, `test_rx_pass_bound`, `test_rx_pass_shown`, `test_rx_frames`, `test_rx_frames_page`, `test_rx_link_split`, `test_rx_link_script`, `test_rx_link_auto`, `test_rxbus`, `test_rxbus_ppm`, `test_rxbus_auto`, `test_ui_wrap`, `test_sumd`, `test_crsf`, `test_exbus`, `test_esc_profiles`, `test_esc_profile_family`, `test_rx_pass`, `test_rx_pass_page`, `test_rx_pass_line`, `test_rx_pass_pio`, `test_rx_pass_servo`, `test_rx_pass_scale`, `test_rx_pass_ppm`, `test_rx_pass_ppm_line`, `test_rx_pass_ppm_link`, `test_settings_sbus`, `test_outputs_fed`, `test_rx_pass_link`, `test_rx_pass_link_prop`, `test_rx_pass_link_edges`, `test_rx_pass_map`, `test_rx_pick`, `test_analyser_pass`, `test_analyser_pass_arm`, `test_analyser_pass_gaps`, `test_analyser_lanes`, `test_analyser_raw`, `test_band_rxpwm`, `test_outputs_screen_rx`, `test_servo_fed_gate`, `test_servo_link_bank`,
`test_esc_det`, `test_esc_stick_rules`, `test_esc_stick`, `test_esc_stick_hand`,
`test_esc_stick_entry`, `test_esc_stick_tap`, `test_esc_stick_profile_timing`, `test_esc_stick_marker`, `test_ina228`, `test_ina3221`, `test_as5600`, `test_sense_sched`,
`test_sense_parts`, `test_sense_map`, `test_sense_limit`, `test_sense_svc`,
`test_sense_trace_feed`, `test_sense_trace`, `test_sense_trace_next`,
`test_sense_trace_setup`, `test_sense_trace_lines`, `test_tone`, `test_edge_ring`,
`test_tone_svc`, `test_tone_page`, `test_tone_pio`, `test_pass_decode`, `test_pass_ring`, `test_pass_pio`, `test_pass_page`, `test_pass_page_rsn9`, `test_la_cfg`, `test_la_trig`, `test_la_pio`, `test_la_console`, `test_la_page`, `test_la_page_run`, `test_la_xfer`, `test_rsn9_parts`, `test_rsn9_rail`, `test_rsn9_crit`, `test_rsn9_rail_test`, `test_rsn9_power`, `test_rsn9_prog`, `test_rsn9_prog_esc`, `test_rsn9_prog_yge`, `test_rsn9_glue`, `test_rsn9_portbits`, `test_rsn9_kv`, `test_tone_link`, `test_endpoints_link`,
`test_hitec_rx_link`, `test_knob`, `test_panel_i2c`, `test_bind_link`, `test_out16`, `test_servo_link`,
`test_servo_link_restart`, `test_logview`, `test_logview_preset`, `test_logview_graph`, `test_logview_compare`, `test_logview_compare_more`, `test_logview_compare_refuse`, `test_logview_cuts`, `test_logview_table`, `test_logview_time`, `test_logview_pulse`, `test_logview_report`, `test_graph_key`, `test_logview_plot`,
`test_logview_rank`, `test_logview_pages`, `test_logview_tabs`, `test_logview_delete`,
`test_logview_touch`, `test_logview_layout`, `test_logview_row`, `test_logview_cursors`, `test_log_name`,
`test_log_take`, `test_card_tree`, `test_fm_tree`, `test_fm_ops`, `test_fm_servo`, `test_fm_logname`, `test_fm_match`,
`test_fm_recheck`, `test_fm_req`, `test_files_screen`, `test_files_ops`, `test_files_open`,
`test_files_view`, `test_files_edit`, `test_files_save`, `test_files_changed`,
`test_files_rescan`, `test_logs_strip`, `test_textkey_editor`, `test_textkey_see`,
`test_textkey_cursor`, `test_files_layout`, `test_fault_log`, `test_logwriter`, `test_log_info`, `test_log_event`, `test_far_stop`, `test_servo_id`, `test_servo_name`, `test_servo_active`, `test_servo_take`, `test_servo_scan`, `test_scan_flow`, `test_scan_look`, `test_servo_label_rows`, `test_scan_input`, `test_log_preset`, `test_log_marks`, `test_log_span`, `test_log_fig`, `test_log_sweep`, `test_servo_runlog`,
`test_servo_runlog_cols`, `test_servo_log_figures`, `test_log_cadence`, `test_perf_watch`, `test_pass_stats`, `test_report_lines`, `test_report_steps`,
`test_fuzz_engines`, `test_kst_wire`, `test_kst_reg`, `test_kst_plan`, `test_kst_session`,
`test_kst_pio`, `test_kst_port`, `test_kst_port_cut`, `test_kst_link`, `test_prog_port`,
`test_prog_port_fn`, `test_kst_file`, `test_kst_prog`, `test_kst_prog_card`,
`test_kst_prog_cycle`, `test_kst_prog_gone`, `test_kst_cycle_wait`, `test_kst_panel`,
`test_kst_panel_leave`, `test_kst_panel_edit`, `test_kst_panel_write`, `test_kst_panel_gate`, `test_kst_panel_node`,
`test_kst_panel_texts`, `test_kst_panel_writepage`, `test_kst_panel_screen`,
`test_kst_panel_notes`, `test_kst_panel_files`, `test_kst_panel_nocard`,
`test_kst_panel_limrun`, `test_kst_panel_ports`, `test_kst_panel_layout`,
`test_kst_panel_type`, `test_kst_panel_expert`, `test_hitec_wire`, `test_hitec_pio`,
`test_hitec_pio_answer`, `test_hitec_line`, `test_hitec_pre`,
`test_hitec_reg`, `test_hitec_reg_plan`, `test_hitec_session`, `test_hitec_session_write`,
`test_hitec_entry`, `test_hitec_port_entry`,
`test_hitec_session_move`, `test_hitec_live`, `test_hitec_move`, `test_hitec_find`,
`test_hitec_port`,
`test_hitec_port_stop`,
`test_hitec_port_hold`, `test_hitec_port_cut`, `test_hitec_port_rx`, `test_hitec_link`,
`test_hitec_link_loss`, `test_hitec_link_run`, `test_hitec_prog`, `test_hitec_prog_safe`,
`test_hitec_prog_codes`, `test_hitec_prog_write`, `test_hitec_prog_file`,
`test_hitec_prog_backup`, `test_hitec_prog_chain`, `test_hitec_prog_unit`,
`test_hitec_prog_reread`, `test_hitec_panel_unit`, `test_hitec_card`, `test_hitec_card_run`, `test_servo_store`,
`test_hitec_panel`, `test_hitec_panel_states`, `test_hitec_panel_stop_fingers`, `test_hitec_panel_write`, `test_hitec_panel_gate`, `test_hitec_panel_node`,
`test_sprog`, `test_sprog_draw`, `test_sprog_page`,
`test_hitec_panel_file`, `test_page_console`, `test_kst_card`, `test_prog_link`,
`test_prog_link_ask`, `test_port_mail`, `test_port_screens`, `test_wifi_screen`,
`test_wifi_kept`, `test_wifi_layout`, `test_update_sig`, `test_fw_image`, `test_fw_c6`, `test_fw_install`, `test_fw_run`, `test_fw_trial`,
`test_fw_slots`, `test_fw_upload`, `test_fw_release`, `test_fw_release_scan`, `test_fw_version_rc`, `test_fw_sig`, `test_fw_sign`, `test_wa_session`,
`test_wa_scan`, `test_wa_fetch`, `test_wa_fetch_sig`, `test_wa_fetch_dev`, `test_wa_fetch_channel`, `test_wa_fetch_size`, `test_wa_fetch_task`,
`test_upd_screen`, `test_upd_settings`, `test_upd_single`, `test_upd_c6`, `test_wa_text`, `test_wa_walk`, `test_wa_send`, `test_wa_zip`, `test_la_sr`, `test_la_fmt_sr`, `test_la_fetch`, `test_iomcu_screen`,
`test_wa_page`, `test_wa_page_de`, `test_wa_hl`, `test_wa_edit`, `test_wa_mdns`,
`test_wa_guard`, `test_wa_kept`, `test_wa_cookie`, `test_wa_api`, `test_wa_api_file`,
`test_wa_api_write`, `test_sense_i2c`, `test_sense_i2c_share`, `test_i2c_pair`, `test_sense_ro`, `test_storage`, `test_storage_swap`, `test_text_buf`,
`test_text_hl`, `test_text_hl_limrun`, `test_i2c_txq`, `test_i2c_txq_calls`,
`test_i2c_txq_wire`, `test_sense_txq`, `test_sense_txq_svc`, `test_fm_name`, `test_png_enc`,
`test_shot_file`, `test_shot`, `test_shot_popup`, `test_screen_dim`, `test_wall_clock`, `test_mstime`, `test_witmotion`, `test_scan_line`, `test_gm861`, `test_scan_port`, `test_scan_wire`, `test_scanner_codes`, `test_scanner_pane`, `test_about_screen`, `test_tps55285_codec`, `test_tps55285_target`, `test_tps55285_i2c`, `test_mcp4728`, `test_rpbb_mod`, `test_rpbb_loop`, `test_rpbb_setpoint`, `test_rpbb_plant`, `test_rpbb_fault`, `test_rpbb_ads`, `test_rpbb_hwseq`, `test_rpbb_scale`, `test_rpbb_outsw`, `test_rpbb_limits`, `test_rpbb_map`, `test_rpbb_ctl`, `test_rpbb_sup`, `test_rpbb_e2e`, `test_rpbb_dis`, `test_rpbb_pins`,
`test_servo_angle`, `test_servo_source_angle`, `test_hitec_prog_run` and
`test_hitec_panel_run`, `test_hitec_panel_move`, `test_hitec_panel_find`, `test_servo_rudder`,
`test_servo_rudder_panel`, `test_servo_rudder_steps`, `test_servo_rudder_zero`, `test_rudder_layout`, `test_hc05`, `test_hc05_lines`, `test_hc05_bind`,
`test_bleuart`, `test_bleuart_adv`, `test_bleuart_link`, `test_bleuart_profile`,
`test_bleuart_hub`, `test_bleuart_backoff`, `test_bleuart_fair`, `test_bleuart_ext`, `test_dialknob`, `test_dialknob_track`, `test_dialknob_face`, `test_dialknob_golden`,
`test_dial_ctl`, `test_dial_stream`, `test_dial_motor`, `test_dial_servo`, `test_dial_nav`,
`test_dial_nav_hold`, `test_dial_bind`, `test_wireless_pane`,
`test_pnode_meter`, `test_pnode_ctl`, `test_pnode_shunt`, `test_pnode_cfg`, `test_wireless_pnode`, `test_wireless_pnode_cfg`, `test_pnode_bind`,
`test_settings_panes`, `test_bal_ctl`, `test_bal_cfg`, `test_node_balance`, `test_wireless_bal`, `test_bal_bind`, `test_rnode_ctl`, `test_wl_search`,
`test_motor_balance`, `test_motor_balance_keys`, `test_mbal_guide`,
`test_dial_face`, `test_dial_fit`, `test_dial_button`, `test_dk518_boot`, `test_dk518_face`,
`test_dk518_scene`,
`test_imu`, `test_imu_filter`, `test_imu_angles`,
`test_imu_sensor`, `test_imu_ctl`, `test_imu_groups`, `test_wireless_imu`, `test_imu_pane`, `test_servo_rauto`,
`test_servo_rauto_guard`, `test_servo_rauto_filter`, `test_servo_rauto_effect`,
`test_servo_rauto_kst`, `test_servo_rauto_panel`, `test_servo_rauto_verify`, `test_servo_rauto_settle`, `test_servo_rauto_margin`, `test_servo_rauto_search`, `test_servo_settle`, `test_servo_rauto_seq`, `test_servo_ready`, `test_servo_ready_tags`, `test_servo_drive_ready`, `test_servo_live_zero`, `test_servo_drive_supply`, `test_servo_power_view`, `test_servo_settings_rows`, `test_servo_profile_live`, `test_servo_angle_pick`, `test_servo_start_seq`,
`test_servo_limrun_ready`, `test_servo_limrun_seq`, `test_servo_dial_runs`,
`test_servo_limrun_hitec`, `test_servo_limit_hitec`, `test_servo_rauto_hitec`,
`test_servo_family_pick`, `test_hitec_series_row`, `test_servo_rudder_flap`, `test_rudder_flap_view`,
`test_vibe`, `test_vibe_frame`, `test_vibe_solve`, `test_vibe_three`, `test_rcnode`, `test_rcnode_cfg`, `test_node_policy`, `test_node_pwr_sens`, `test_node_store`, `test_node_scan`, `test_node_setup`, `test_node_srv_policy`, `test_node_srv_poll`, `test_node_srv_view`, `test_node_srv_view_menu`, `test_node_srv_touch`, `test_node_srv_power`, `test_node_srv_pw`, `test_node_srv_frame`, `test_node_srv_ask`, `test_node_srv_grant`, `test_node_srv_pump`, `test_node_srv_bond`, `test_node_srv_bscr`, `test_node_srv_menu`, `test_node_srv_win`, `test_node_srv_tun`, `test_node_srv_thr`, `test_node_srv_sub`, `test_node_srv_stall`, `test_link_pw_names`, `test_node_view`, `test_node_vmodel`, `test_node_graph`, `test_node_gview`, `test_node_temp`, `test_node_light`, `test_node_strip`, `test_tmp1075`, `test_ledstrip`, `test_ledstrip_cap`, `test_rcnode_golden`, `test_vibe_clock`, `test_vibe_peak`, `test_vibe_dig`, `test_adxl345`, `test_ft5x06`, `test_cst816`, `test_axs5106`, `test_nc_board_c6147`, `test_ncore_policy`, `test_ncore_store`, `test_ncore_role`, `test_rcnode_ang`, `test_rcnode_srv`, `test_rcnode_tun`, `test_rcnode_sub`, `test_tca9554`, `test_ncore_latch`, `test_ncore_led`, `test_node_ang_policy`, `test_node_ang_rcal`, `test_ang_node`, `test_srv_node`, `test_srv_node_win`, `test_srv_node_pw`, `test_srv_win`, `test_log_node_cols`, `test_srv_tun`, `test_srv_node_tun`, `test_rio`, `test_rio_prog`, `test_rio_prog_hitec`, `test_prog_node`, `test_rio_esc`, `test_rio_esc_yge`, `test_esc_wire_node`, `test_yge_panel_node`, `test_link_port_batch`, `test_srvn_model`, `test_srvn_screen`, `test_srvn_graph`, `test_srv_log`, `test_srvn_glog`, `test_srvn_draw`, `test_srvn_test`, `test_srvn_test_tab`, `test_srvn_test_ends`, `test_srvn_test_link`, `test_srvn_bus`, `test_srvn_bus_tab`, `test_wireless_ang`, `test_wireless_srv`, `test_bench_pair`, `test_srv_pair`, `test_srv_accept`, `test_srv_bond`, `test_srv_node_bond`, `test_wireless_role`, `test_ang_source`, `test_servo_node_source`, `test_servo_source_node`, `test_servo_angle_pick_node`, `test_node_aface`, `test_nui`, `test_node_bui`, `test_node_bui_nav`, `test_node_bui_redraw`, `test_srv_win_page`, `test_srv_thr`, `test_node_motor`, `test_motor_node_target`, `test_bench_pair_halts`, `test_rio_bind`, `test_outputs_node`,
`test_bleota`, `test_bleota_dev`, `test_devupd`, `test_devupd_client`, `test_devimg`, `test_devimg_board`, `test_upd_dev`, `test_upd_fetch`,
`test_upd_wizard`, `test_upd_wizard_map`, `test_upd_wiz_view`, `test_label_bitmap`, `test_label_layout`, `test_label_narrow`, `test_label_geom`,
`test_lzlit`, `test_supvan_frame`, `test_supvan_page`, `test_supvan_job`, `test_supvan_job_ends`,
`test_prn_job_vs_sv`, `test_prn_image`, `test_prn_tmpl`, `test_prn_parse`, `test_prn_job`, `test_prn_s001`, `test_prn_fuzz`,
`test_print_ctl`, `test_print_ctl_ends`, `test_print_ctl_scan`, `test_print_ctl_spec`, `test_prn_ble`,
`test_prn_index`, `test_wireless_printer`, `test_wireless_printer_drv`, `test_servo_print_row` and
`test_harness`.

The harness is `test/host/greatest.h`, written for this project. `CHECK_EQ` compares
integers and pointers as `long` and does not compile on a floating operand; `CHECK_FEQ`
compares floating values exactly, `CHECK_NEAR` within a tolerance (`test_harness`, and the
ctest `harness_check_eq_refuses_float`, which passes when the compiler stops at the
static assertion). `test/host/touch_feed.h`
feeds the router, one screen or one widget frames of contacts through
`touch_tracker_update()`, as the panel does, so a touch case cannot use an event sequence
the tracker does not emit. `test/host/tick_wrap.h` runs a case with the clock started at
tick 0 and again a chosen number of ms before the 32-bit millisecond count wraps at 2^32ms,
and a failure names the start it happened at. `test_outputs_hw` builds the IOmcu's output
layer, `firmware/iomcu/src/outputs_hw.c` with `shared/outputs/out_render.c`, over fake pin drivers and the two pico-sdk clocks
in `test/host/pico_stub/pico/stdlib.h`, and holds the age of an ESC's last reading across
that wrap.

`test_sense_i2c` builds the IOmcu's sensor bus wire, `firmware/iomcu/src/sense_i2c.c`, over
its own I2C block driver on the modelled bus of `test/host/i2c_txq_model.c` and the timer in
`test/host/sense_i2c_stub/`, and `test_storage` the panel's SD card mount,
`firmware/panel/components/storage/`, over the ESP-IDF calls in `test/host/storage_stub/`;
`test_storage_swap` holds a card taken out, swapped or put in while the panel runs over the
same slot. `test_text_buf`, `test_text_hl`, `test_text_hl_limrun` and `test_fm_name` hold
the core of the file manager and text editor, `shared/files/`: the text buffer at 1MiB and
65,536 line ends and one byte or line past them, every kind of line end, the BOM (byte order
mark), tabs and UTF-8 units against `gfx_utf8_next()`; the highlighter on the servo test's
and the limit run's reports in English and German, line by line, and on the KST files; the
name rules and the path limits against the storage component's walk.

`test_fm_req` runs the card task's requests (`shared/files/fm_req.c`) over a card in memory:
a page, INFO of a file and of a folder, a job to its end, CANCEL and ARMED between two
chunks of a copy. `test_files_screen`, `test_files_ops`, `test_files_open` and
`test_files_layout` drive FILES through taps over that card behind a card task on the test's
thread (`test/host/files_host_io.c`): the panes, the paging, a card swapped, each operation
and each refusal, the write gate, the name keyboard and the layout; `test_files_open` holds
OPEN on every report the list labels one, in ROOT, USER and BENCH, to LOGS' own list through
a lister that walks the card by the panel's rule.

`test_files_edit` and `test_files_save` type on the editor's keyboard through the same taps:
the cursor, the line ends, the text at 1MiB and at 65,536 line ends, the question on the
home tag, LOGS' opener, another open, STOP and a route away, an open and a key while a save
runs or waits, the key a cancelled gesture held, a save stopped by ARMED and by a run that
opens, a card pulled at a chunk and at the rename, and a KST file read back by the servo
programmer's parser. `test_files_changed` changes the file behind the editor between its
open and its SAVE: nothing written, the question STAY, READ AGAIN or OVERWRITE, a second
SAVE that compares with the bytes the first wrote, a file removed, CR LF and a BOM summed as
the card holds them; OVERWRITE's 2s hold, a release at 1.75s and a tap that write nothing, a
press slid off or ended by the home tag or ARMED, a third change before and during the hold,
a file deleted during it and a failed write.

`test_textkey_editor` holds the keyboard's editor mode: 4 rows of keys with no digit row,
every printable character on one of its 4 layers, the digits one layer key away.
`test_textkey_see` holds Keyboard see-through: the steps OFF, 25% and 50%, the default, a
save and a restart, a stored value off the list, the share of the text behind that shows
through keys and gaps, opaque labels, and the opaque keyboard of every other kind.
`test_textkey_cursor` holds the file-name keyboard's cursor: typing and DEL at the start, the
middle and the end, `<-` and `->` over Ä and ß, a key refused at 59 bytes with the cursor
kept, CLR and an empty name, field taps left of, inside and right of the text and on German
letters, a press slid off and a second contact, the window of a 59-character name, the bar
before its cell, the start before the last full stop, a refused name's text and cursor kept,
the bottom row's columns and faces, and the keyboards with no cursor.
`test_menu_openers` drives the openers through the router: SERVO's caps and AS5600 buttons,
UPDATES' and LOGS' buttons and SETUP's tile to WI-FI and TARGET in a programmer asking for a
port; each one's way back to the task and page it was tapped on, the refusal while ARMED, a
press armed or slid off, a keypad, an unsaved edit, WI-FI's levels and a staged image on the
target, a later tile finding no opener, the way back from a failed upload, and the table of
the texts that keep a path.

`test_logs_strip` drives the LOGS tile's strip through the router: each tab and the home tag
of each screen, a press slid off, cancelled or a second contact's, no tab over a level below
the first (a file's views, a box, a keyboard, the viewer, the editor, a job), ARMED, a CSV
from FILES to LOGS, a report from LOGS to FILES' viewer and back, and LOGS' WI-FI button:
its way to WI-FI and back, a press slid off, cancelled or a second contact's, none under the
DELETE question or a file's views, its label in both languages. `test_files_rescan` writes
logs, an upload and a folder onto the card behind FILES' back, each ranked before every row,
and checks that RESCAN and the way back into FILES list them, in a folder of 60 entries too.

The test's card task copies the logger's open files at each read of the bench, as the
panel's does, so a report LOGS opens after FILES last read the bench is checked against the
bench read again. The panel's card task and its table over the storage component,
`firmware/panel/main/panel_files.c`, are not host-tested. `test/host/guard_canvas.h` puts 8
guard pixels above, below and beside a canvas, so a pixel written off the canvas fails the
plain build and not only the sanitizer one. `test_fuzz_engines` runs 600 random servo tests
and 2400 random stick programming runs from 3 fixed seeds and checks at every step what a
caller relies on; a failure states the seed and the case number. ctest also runs a test
outside the suite executables and the coverage build: `esc_parity` (`test/host/fuzz_parity.py`,
Python 3) changes the profiles of record in structure and in text, 1500 cases from each of 2
fixed seeds, reads each with `tools/gen_esc_profiles.py` and, through
`test/host/esc_parse_dump.c`, with `esc_profile_parse()`, and fails on a file one takes and
the other refuses or the two read differently.

It takes 6.2s on one x86-64 host, 8.1s in the sanitizer build, and ctest stops it after
120s. `tools/mutate.py --files shared/safety/heartbeat.c --max-mutants 0` makes 45 mutants
and the suite fails on 42. The other 3 give the result of the original for every input, so
no test can fail on them: in `heartbeat_mon_window()`, `>` to `>=` and `HEARTBEAT_MAX_GAP_MS`
to `HEARTBEAT_MAX_GAP_MS - 1` on line 70 set a window of exactly 150ms to the 150ms it
already is, and `>` to `>=` on line 73 stores the window already stored. A defined test case that is never called fails the build
(`-Werror=unused-function`). `tools/check_docs.py` holds this list to
`test/host/CMakeLists.txt`. Of the 33 `test_kst_*` binaries, 32 run against the servo and
line model in `test/host/kst_sim.h`; no servo is connected. 5 run the core of
`protocols/kst/`; `test_kst_file` is the one for the configuration file and reads 40000
random texts from 1 fixed seed. `test_servo_store` runs the card layer for those files,
`shared/logfile/servo_store.c` with the stem `KST`, against a directory held in memory.

`test_kst_pio` runs the pin driver's arithmetic and its PIO (programmable input/output)
program, word by word, in a model of the state machine; the IOmcu build fails when the
assembled program differs from the words the test runs. `test_kst_port` runs the IOmcu's
programming port and its page with a model of the supply, `test_prog_port` the ports' pins
and pulse page, and `test_kst_link` the panel's module through the dispatcher against that
port. `test_kst_cycle_wait` runs the wait after a REBOOT's supply cycle (link 4.30) on that
port and the frames the module sends for it to a 4.30 and a 4.29 IOmcu. `test_kst_prog` runs
the programmer's state, `test_kst_prog_card` its card operations (the save, the list and the
load of servo files) and `test_kst_prog_cycle` the supply cycle of CONNECT and LEAVE against
a servo that enters programming from a power-up only, `test_kst_prog_gone` the last message
when a session goes and the soft limits' base across sessions, all four over the rig
`test/host/kst_prog_fix.h`; `test_kst_panel` and its seven siblings `test_kst_panel_leave`,
`test_kst_panel_edit`, `test_kst_panel_write`, `test_kst_panel_texts`,
`test_kst_panel_writepage`, `test_kst_panel_screen` and `test_kst_panel_notes` run its
overlay on the SERVO screen through touches, `test_kst_panel_files`,
`test_kst_panel_nocard`, `test_kst_panel_limrun`, `test_kst_panel_type` and
`test_kst_panel_expert` the same overlay's servo files, its cases with no card, the limit
run, the TYPE row with the lines of the supply cycle and KST EXPERT MODE (all six over
`test/host/kst_panel_rig.h`), `test_kst_card` the adapter
between the two and the card layer, with a card that fails, fills and is removed, and
`test_prog_link` the panel's module for the ports' page. ctest also builds and runs
`kst_headers_cxx`, which calls the module through its 7 headers from C++11, when the host
has a C++ compiler.

`test_ew_a`, `test_ew_id`, `test_ew_map` and `test_ew_guard` run the core of
`protocols/escwire/`: the specification's CRC values and exchanges, the identification, the
field maps at both ends of every value, and one case per refusal of the guard.
`test_ew_session` and `test_ew_session_write` run the session against a simulated ESC
(`test/host/ew_sim.h`): entry, reads, writes of each firmware, a failure, an abort and a
power loss at every transaction, the restore of an erased AM32, across the clock's wrap.
`test_ew_text` runs ESCape32's lines, replies and keys at their limits, and
`test_ew_session_text` the session on that interface against the simulated ESC of
`test/host/ew_sim_text.h`: the entry after a silent first contact, read-only revisions, a
clip, an `ERROR`, a `save` with no answer, a failure and an abort at every transaction.

`test_ew_file` runs the settings file: the round trip of each firmware, a file cut at every
byte and damaged in every byte, each refusal of a file. `test_ew_file_load` holds a file
against the same simulated ESC: a load and a restore, each refusal. `test_ew_file_e32` runs
ESCape32's file the same way, with `music` left alone by every load. `test_ew_pio` runs the
pin driver's arithmetic and its PIO program in a model of the state machine: 52us and
26.04us a bit, the release, a sender 4% off, each wait, framing errors, an echo and an
abort; the IOmcu build fails when the assembled program differs from the words the test
runs.

`test_ew_line` runs the driver on a fake of the pico-sdk calls it makes: the pad at each
moment, the pad parked on every error path, the resources. No ESC is connected. ctest also
builds and runs `escwire_headers_cxx`. `test_hc05` runs the core of `protocols/hc05/`
against a scripted HC-05 (`test/host/hc05_sim.h`) of firmware 2.0 and 3.0: the probe at each
of its 3 bauds and with no module, KEY high from 100ms before the first byte to the end, the
scan with AT+ROLE=1 first, ERROR:(17) on AT+INIT and ERROR:(1F) on AT+INQ, a late name, each
timeout at its limit and 1ms before it at tick 0 and across the clock's wrap, every command
of every operation on both firmwares answering 500ms past its timeout with no line of it
reaching the next operation, the abort and the cap of 8 devices.

`test_hc05_bind` runs BIND and ANY on the same module: the commands in order, the quoted
PIN, a failed pairing, the restart with KEY low and the reset's OK late, lost or aborted,
the timeouts of AT+PAIR and AT+RESET the same way. `test_hc05_lines` runs its answer lines,
the two address forms at each part's limits, the `+INQ:` fields and a line longer than the
buffer. `test_bleuart` runs the core of `protocols/bleuart/` against a scripted host stack
and sensor (`test/host/ble_sim.h`): the connect sequence with its handles, the owner's
capture (`test/host/ble_capture.h`) as notifications of 20, 4 and 1 bytes decoded to roll
-1.126°, pitch -4.081° and yaw -25.400°, and the scan's 10000ms, the connect's 5000ms, the
retry gap's 1000ms, each GATT (generic attribute profile) step's 5000ms, the write's 1000ms
and the settle's 2000ms at their limit and 1ms before it, at tick 0 and started 100ms before
the wrap. `test_bleuart_link` runs the writes with and without response, the tables it
refuses, a disconnect in every state, scans beside a connect, OFF in every state and late
answers; `test_bleuart_adv` the AD (advertising data) structures at their limits, 9 matching
devices and the hidden count. `test_bleuart_profile` runs the owner in the tokens' top 3 bits
and its count's wrap from 0x1FFF to 1, a profile with other UUIDs found by role, a command
characteristic marked optional and missing, the connect's parameters from the profile, every
rule of `bleu_profile_valid()` at its limit, and a connect answered busy tried again after
1000ms, not 999ms. `test_bleuart_hub` runs the hub (`bleuart_hub.c`) with each client against
its own scripted peer: one client action for action as without the hub, three clients coming
up one connect at a time with each peer's bytes reaching only its own machine, routing by
token and by handle, a scan during another client's connect, a second scan answered busy, a
lost DISCONNECT whose handle another client gets, a held-back DISCONNECT, another client's
cancel, stop and handle refused with each GATT step answered lost, the slot ended by its
SCAN_END and by a connection that failed to be established, a client that holds the slot
scanning or connecting again with no cancel and no busy answer, a stale DISCONNECT of a
client's old handle keeping its new link, the slot's limits of 7000ms and 12000ms and the cancel's
2000ms at their limit and 1ms before, and a bind's hurried connect (`bleu_hurry()`) keeping the
next turn behind the attempt under way, other clients answered busy on the free slot, a scan
not held back, the turn lapsing 200ms after the slot freed and not 199ms, and a hurried bind
beside two absent peers connecting within 20ms of that attempt's end. `test_bleuart_fair` runs
the hub's queue: an unhurried connect beside two absent peers getting the slot after their two
attempts, 10040ms after its bind, on 1000ms retries 1ms behind their grid; 2 to 4 absent
peers on 1ms, 333ms and 1000ms grids with an unhurried client switched on every 250ms from 0 to
6000ms, every client's wait from its first busy answer to the slot within one attempt of each
other client (at most 9780ms, 14800ms and 19820ms against 10046ms, 15069ms and 20092ms) and none
leaving the queue without the slot; the queue's order with hurried clients ahead, a turn kept for
an unhurried client given to a hurried one, a connect a scan cut waiting in front, the turn
answered busy while a scan holds the slot, and a client that does not come back leaving the
queue 200ms after the slot freed and its retry was due, not 199ms. `test_bleuart_backoff` runs the connect backoff on the
same rig: an absent peer's gaps doubling from 1000ms to 30000ms, 7 connects in 100s, a Dial
dropped while that peer waits up again after its 1000ms retry, a scan and a bind starting the
gaps over, and failed connects doubling from 7000ms.

`test_hitec_wire` runs the core of `protocols/hitec/`: the frames of both wire
families, the transactions and every refusal of the reply decoders, with frames and reply
times read off bench captures. `test_hitec_pio` runs the pin driver's arithmetic and its PIO
program in a model of the state machine, as `test_kst_pio` does; the IOmcu build fails when
the assembled program differs from the words the test runs. `test_hitec_pio_answer` holds
the end of a LISTEN's answer in the same model: the receiver waits again 1 cycle after the
answer's 10th bit time, and a start bit from 1 cycle to 6 bit times after the stop bit is
taken. `test_hitec_line` runs the pin driver on a fake of the pico-sdk calls it makes: a
transaction past its time and an abort stop the state machine, let the channel take the
receive FIFO and count the bytes before the restart, the time at its limit and 1us before
it and across the clock's wrap, the 64 reads of the FIFO's settle, and every abort path.

No servo is connected. `test_hitec_pre` runs the precharge-and-sample receiver's core: the
cycle counts at every clock from 48 to 250MHz, the sampler's program stepped instruction by
instruction, a 7-byte answer at 7.99 samples a bit with the servo 4% fast and slow, a start
bit on the first sample and on the window's last, a framing error, no answer, a line stuck
high, the 30ms window, a sampler that stops short and an abort in every phase.
`test_hitec_reg` and `test_hitec_reg_plan` run the register models on the bench reads of a
D485HW, an HS-5645MG, an HS-7955TG and an HS-5955TG (`test/host/hitec_reg_fix.h`): the first
every encoding at its limits, the raw fallback, every refusal of an edit, the checksum
across its wrap and model identification; the second the edits' side effects and the plan of
every setting against the vendor programmers' captured writes.

`test_hitec_session` and `test_hitec_session_write` run the session against a servo model
that answers each step with a capture and the decoder the step names
(`test/host/hitec_session_rig.h`): the classic entry with the servo's `+` at 0.23ms and
1999ms, none, a byte after it, `-` in its place and `-` to the first command; the D series
entry's 1000ms wait; read tries 1, 3 and 3 failed; every decoder code 1 to 14 on 16 kinds of
step; the D series plan's order and waits and the classic cell and balance pairs; what a
failed write marks not known, so a read comes before the next write; an abort, a cut and a
lost step at each kind of step, and the wait an aborted, cut or lost step leaves; the 1000ms
after a D series leave; the gaps across the wrap of a microsecond and a millisecond clock.

`test_hitec_entry` and `test_hitec_port_entry` run the classic entry in one transaction (link
protocol 4.47): the entry decoder with the second `+` at 125ms and 1000ms after the first and
1ns or 1us outside, a byte too few and too many, each bad byte; the session's one POWER for
both `+`, its one try and its refusals; the IOmcu page taking decoder 4 on a classic LISTEN
or POWER only, a POWER running the entry with VALUE the spacing in ms, the window at its
limit and 1us under it, and a stop cutting the LISTEN. `test_rio_prog_hitec` and
`test_hitec_panel_node` hold the node's classic refusal below 4.47 and a classic CONNECT on a
node port of 4.47.

`test_hitec_session_move` runs the session's move on the same model: the D series write of
0x1E, its 20ms gap and the read of 0x0C, a move without the read, the classic `66` and `65`;
the target limits (D 6000 and 6001, classic 3599, 3600, 8400 and 8401) and every refusal;
the position read on try 1 and 3, failed and silent on 3; a classic move with no `+ +`; an
abort with each step out and in the gap, a cut and a lost step; 50 passes 20ms apart across
the wrap of both clocks. `test_hitec_live` runs the live loop's core
(`protocols/hitec/hitec_live.c`): the mapping at targets 0, 400, 3000, 5600 and 6000 on a
D485HW's stored ends and back, the clamp at 0 and at the 16383 edge, the ends from a CW
image only; the reach, the pulse width of a target and the 1000us share; the slew at 149,
150 and 151 counts and a start 50 and 51 counts outside the reach; the lag at 50, 150 and
151 counts and over 2 passes; the current at the stall level for 399, 400 and 401ms; the
AS5600 rule at half the change, at a commanded change of 3deg and with a command that turns
back; FIND STOP to a block, to the reach edge, on the current, its abort, its 40s cap and
the 32-bit millisecond wrap. `test_hitec_move` runs MOVE SERVO on the programmer's model
over the page and a servo whose horn follows its target: the passes toward the followed
position at 150 counts a pass at most, the reach edge, the end with one restart and no save,
a bind by the lag, by the current (799mA for 3s, 800mA for 350ms, 800mA held to 400ms and
across the 32-bit millisecond wrap) and by the AS5600, the hard ends (STOP, a switch to SAFE
at the bench, a lost link, a step the link does not run, the supply off, the AS5600 gone, a
failed read), each one fault at the gate, ABORT at the start, in the loop and in the end, a
register changed during the loop, a start outside the reach at 51 and 50 counts, the edits
with the hold's consent, and every refusal with nothing sent. `test_hitec_panel_move` runs
its row, page, hint, `-`/`+` keys with their repeat at 0.40s and 1.0s, the keypad, the live
lines naming the port and pin the loop drives, and every way off on the overlay.
`test_hitec_find` runs FIND STOP on each side to a block (the stop within 37 counts of it, the
end point 75 counts inside, nothing written or saved), the step of 37 counts every 2 passes,
the reach's edge with no block, the 40s cap counted from the request, a stop too close to the
neutral, the operator's end before and during the search, the refusals, no edit while it runs,
a second search after a stop found, a bind on the way to the neutral, MOVE OFF, ABORT and STOP
during the search.
`test_hitec_panel_find` runs its row in DIRECTION's place, its keys of 48px and more, the tap
that starts and the tap that ends it, the note, each end's line in both languages and a tab
change during the search.

`hitec_headers_cxx` calls the module through its 6 headers from C++11. `test_i2c_txq`,
`test_i2c_txq_calls` and `test_i2c_txq_wire` run the core of `protocols/i2c_txq/` over a
modelled bus (`test/host/i2c_txq_model.c`) on a clock advanced 1us at a time: the first
every refusal of a submit, 16 queued and the 17th refused, a soft deadline at `now - 1`,
`now` and `now + 1`, a hard one late, the order by class, deadline and submit, the
not-before time, the 64-bit clock and the submit count across their wrap, abort, flush, hold
and the bus time arithmetic; the second a hold that comes while a line settles, a shut queue
that refuses its own callbacks' submits, a done callback that submits and polls 1000 times
in a row at a nesting depth of 1, and a callback that shuts the queue or submits and polls
at each of the 13 points that run one; the third the bytes and stamps of a read and of a
report 100us and 101us late, a NACK on the address against one on a data byte, a line low
before the start in the settle time, at its end, on the pad pull-ups and held to the end of
the probe, a soft deadline passed in the settle time, an abort mid-transaction, the timeout
at 999us and 1000us, also across the wrap, the bus clear's 9 clocks and STOP, a part it
frees and one that holds on, SCL stretched, and the trial after it; the first also a soft
transaction that would run within 20us of a queued hard one's release held back, at the
guard's limit and 1us either side, and one that ran out of room while its lines settled
queued again, 1us either side.

`i2c_txq_headers_cxx` calls the core from C++11. `test_sense_txq` runs the sensor bus on the
queue (`shared/sense/sense_txq.c`) over the same model: a read of 0, 1, 6 and 7 bytes and a
write of 0, 4 and 5, a NACK on the address and on data, lines without pull-ups, a held line
BUS_LOW 60us on, SCL held a timeout 1000us after the start, a lost arbitration with SDA back
high 10us and 11us after the end, the queue full at 16 and with room at 15, a report 100us
and 101us late, a driver that never reports aborted at 5000us and left at 10000us, and the
bus clear.

`test_sense_txq_svc` runs core 1's service on the queue against the same service on the
direct wire, 4000 ticks of the station's set-up (INA3221 at 0x40, CH1 on 44.4mOhm; INA228 at
0x45 on 200uOhm) through a NACK, a timeout, a held line, a part missing for 1.5s and a
second set-up: every snapshot equal at every tick, FAST read on every tick it is owed, two
timeouts in a row and the bus clear after them, and a read core 1 was parked through by the
flash lock-out counted in its own window. `test_sense_i2c` holds the glue: the pins, a
closed bus, core 1's tick poll taking an end the interrupt left and starting a transaction a
done callback queued during a bus clear, not before its time.

`test_esc_card`, `test_esc_wire_panel`, `test_esc_wire_rows`, `test_esc_wire_write`,
`test_esc_wire_stages`, `test_esc_wire_screens`, `test_esc_wire_walk`,
`test_esc_wire_press`, `test_esc_link` and `test_esc_link_run` run the panel's half of the
pages against the IOmcu's on the simulated ESC, `test_esc_prog` the model on both: the CLOSE
after a panel restart, NOT_BACK, STOP, the read copy, a write, a restore, the session's
backup. `test_esc_port`, `test_esc_port_data` and `test_esc_port_stop` run the ESC_WIRE and
ESC_DATA pages (`shared/outputs/esc_port.c`) on the simulated ESC of `test/host/ew_sim.h`,
with the pin's and the supply's hooks faked (`test/host/esc_port_rig.h`): every refusal of
OPEN and ENTER at its limit, a slot's and a port's way to the line and back, the supply's
order and times, BY HAND, reads, writes, RESTORE and the text line by the blocks, the read
copy's name and the draft's CRC on a write, and for a stop, an abort, a lost link and each
session error, TORN and LOST included, the line parked and the supply off.

`test_esc_port_gate` runs the page with the safety gate and PROG_SUPPLY: no ARM stored in
the hold arms the bank at the CLOSE, and an error switches PROG_SUPPLY off.
`test_console_tunnel` and `test_esc_console` run the console's `esc` command on the page.
`test_yge_port`, `test_yge_port_stop` and `test_yge_port_gate` run the YGE_PROG and YGE_DATA
pages (`shared/outputs/yge_port.c`) on the simulated ESC of `test/host/oy_sim.h`, with the
pin's, the line's and the supply's hooks faked (`test/host/yge_port_rig.h`): every refusal of
OPEN, ENTER and WRITE, STOPPING at 49ms and 50ms, the switched entry in its order, BY HAND at
60000ms and 60001ms, a read and a write, CLOSE and LEAVE while writing, a stop, an abort and
a lost link in each state and in a write, the link silent 199ms and 200ms and the heartbeat
lost through the safety gate, each session error and a supply gone with the line parked and
the supply and PROG_SUPPLY off, and an IOmcu restart freeing the port. `test_yge_console`
runs the console's `yge` command on the page.
`test_yge_supply_hold` puts the panel's SUPPLY OFF against a YGE write on boards 1 and 2:
OUTPUT reads 0 at once, the PD mini stays on until the write ends and goes off in the pass
after it.
`test_yge_link`, `test_yge_link_fetch`, `test_yge_prog`, `test_yge_prog_ends` and `test_yge_prog_base` run the panel's half
(`shared/bench/yge_link.c`, `yge_prog.c`, `yge_prog_file.c`) against that page
(`test/host/yge_link_rig.h`): the CLOSE at link-up after a panel restart, again 1000ms after
`WRITING` and `NOT_BACK`, none over a link that came back; the key with ENTER and WRITE only;
the read copy in 1 and 2 blocks against its CRC, a wrong one fetched 3 times and given up;
9 and 10 failed reads; a FAULT counted on its edge and acted on with every output off; ARM
refused while the port is held; a stop latched letting only CLOSE, LEAVE and ABORT through;
the first write's backup to the card, without a card kept in RAM, a card silent 9999ms and
10000ms; every refusal of CONNECT and WRITE sending nothing; a file loaded against the read
copy; each way a request ends and each result of the page with its own word, a stop or an ARM
between OPEN and ENTER, a command never carried out taken back at 2000ms; a draft of an earlier
read refused on the panel and, sent past it, by the page as `STALE` with no frame to the ESC, and a
loaded draft ended by the next read.
`test_rio_esc` and `test_rio_esc_yge` run the ESC wire and YGE pages of a servo node's IOmcu
through the page tunnel model (`test/host/rio_esc_rig.h`, `shared/ui/rio_esc.c`): the target
of `NODE S<k>`, each gate of OPEN, a read and a block write, a tunnel failure in a session as
an error followed by the page's STOP, the link's loss, `TORN`, a pin not given back and the
32-bit clock's wrap. `test_esc_wire_node` and `test_yge_panel_node` run the PORT rows' node
entries and CONNECT's refusals on a node port.
`test_yge_card` runs the card's side (`shared/bench/yge_card.c`): the backup saved as
`YGE001-5712`, a list in pages of 12, a load at and past 4620B, each refusal of the card.
`test_yge_panel`, `test_yge_panel_write`, `test_yge_panel_stages` and `test_yge_panel_screens`
run the screens (`shared/ui/yge_panel*.c`, `test/host/yge_panel_rig.h`) on that bench: CONNECT
and WRITE released at 1999ms with nothing sent and held to 2000ms; WRITE greyed with no change,
the backup before the first write, no card keeping RAM, a card silent 10000ms sending no write;
a choice listing only its writable values and the keypad refusing outside them; the CHECK line;
LEAVE and READ AGAIN over edits a page held 2s; a file loaded; a stop leaving CLEAR STOP and PIN
BACK; ABORT on the press with another finger down; a link loss closing the editors; another
writer's pin released; BY HAND; the revision unchanged at rest; every text and row in its field
in English and German; every page drawn and every message said in both languages.
`test_outputs_hw` and `test_outputs_hw_ports` hold that a held slot or DShot port is let go
alone and comes back the same.

`test_hitec_port` and `test_hitec_port_stop` run the HITEC page
(`shared/outputs/hitec_port.c`) against a model of the wire driver with a classic and a D
series servo on it and a PD mini (both over `test/host/hitec_port_rig.h`, the model in
`test/host/hitec_sim.h`): the first every refusal, each transaction kind and decoder, the
key, the check and `SEQ` across 65535; the second a stop in each state and what it blocks
until CLEAR, POWER's 4800 to 6000mV and its timers across the wrap of the millisecond clock,
and the 10s abort. `test_hitec_port_hold` runs the page with the SUPPLY page beside it:
SUPPLY held from the OPEN to the CLOSE through every transaction, POWER, a stop, an unsafe
bench, ABORT and the 10s abort, the panel's ON and set points refused and its OFF taken
while held, both taken after CLOSE, and the hold ended by CLOSE, by an ABORT or a stop in
STOPPING, by an OPEN without a line and by a restart.

`test_hitec_port_cut` runs the page with the SUPPLY page and the servo model for an error
during a write (protocol 4.31): the panel's OFF between two classic steps, between a D
series write, its save and its reboot, and during the last step reaching the PD mini 150ms
after the last writing frame ends, to the millisecond, the servo holding every write, also
an OFF taken right behind the SEND that starts a step; a write of one step without the bit,
classic and D series, with an OFF during it and right after it, the same; an OFF with no
write at once, also during a read, a LISTEN of its own and a read after a whole write and
its 150ms; a step whose `MORE` bit stands holding it to 10000ms to the millisecond, across
the wrap at 2^32ms; the bit cleared by another command, a refusal, a stop and CLOSE and
refused on OPEN, CLOSE, ABORT and CLEAR; a POWER's ON refused after the OFF until CLOSE; the
heartbeat lost during a held OFF.

`test_kst_port_cut` does the same for the KST page: an OFF while a WRITE plans, at once and
nothing written; in the middle of a WRITE, a RESTORE and a RELEASE, held through every write
frame and its read-backs, the servo holding the target, and 150ms after to the millisecond;
in that tail the same, after it at once; during an ENTER, a READ_ALL, a VERIFY and the full
read before a WRITE's first write frame at once, nothing written; a REBOOT's ON refused
after an OFF in its off time, and an ENTER after PWM taken again; the heartbeat lost during
a held OFF.

`test_supply_hold` holds the SUPPLY page's rule: the hold, its bound to the millisecond
across the wrap, a second OFF keeping the first one's time, the hold ended by a lost
heartbeat, the port's own OFF and the port letting go, and the port's ON refused after the
panel's OFF of a held page only. `test_hitec_port_rx` runs the page's receive mode (register
23): what an OPEN takes, classic ignoring it, the transactions a PRECHARGE line refuses, and
the supply switched off under a PRECHARGE receive. `test_hitec_link` runs the panel's link
half (`shared/bench/hitec_link.c`) against the page through the link dispatch and the servo
model of `test/host/hitec_sim.h` (over `test/host/hitec_link_rig.h`): every refusal the page
gives, a request the page ends without running it, a LEVEL, a command without an answer 1, 2
and 3 times and one taken with its answers lost, a status read lost, STOPPED and CLEAR,
ABORT before, during and after the command and in a POWER's off time and with a staged
window out, a run read with another `VIEW` or `SEQ`, POWER without a PD mini, and at most 4
exchanges a pass.

`test_hitec_link_loss` runs it with the link failing: the link lost at 5 points of a
request, a port held over a silence and released by CLOSE, another writer, among them one
whose command takes the `SEQ` a lost try left free (a step, CLOSE and CLEAR), a restart
idle, under a request and under a request and a command at `SEQ` 0, a command at `SEQ` 0
refused with its answers lost, `SEQ` across 65535, the 25,000ms limit and the poll periods
across the wrap of the millisecond clock. `test_hitec_link_run` runs the session through it:
the D series and the classic entry, reads of one address and of the full set, the leave, a
classic servo that does not answer, and an abort, a stop and a lost link in a read.

`test_hitec_prog` runs the SERVO screen's Hitec programmer (`shared/bench/hitec_prog.c`)
over the same loopback with the panel's control task and render loop around it
(`test/host/hitec_prog_rig.h`): CONNECT, the entry and the read of the full set for a D485HW
and an HS-5645MG at a frame of 16ms and of 50ms, READ ALL, LEAVE of both series, every
refusal of CONNECT with nothing sent, the supply at its limits, a command not taken in
2000ms, the ids after a model that starts again, and a session across the wrap of the
millisecond clock. `test_hitec_prog_safe` runs it where the bench stops: a STOP during READ
ALL, a switch to SAFE at the bench and CLEAR, ABORT in a read and in the entry, a lost link,
a panel restart with the port held and RELEASE PORT before the switch to ARMED, a port
another session opened, an IOmcu that refuses UNSAFE, and a transaction that never ends.

`test_hitec_prog_codes` feeds it by hand every refusal, outcome and answer it has a message
for, a request past its limit, an ABORT before the command is taken, of a step not handed
out, of an OPEN on its way and with nothing out, the ids across 2^32, a step its decoder
refuses, a RELEASE the page refuses, a link back after a loss, a command unanswered for
2000ms with no gate and with its pass claimed, the last port and pin and one past them, and
on the loopback the session's failures, a CLEAR refused UNSAFE or entering again, and a port
closed or taken under it.

`test_hitec_panel` runs its overlay (`shared/ui/hitec_panel*.c`): SERIES kept in the
settings, a change of series dropping the other series' read, the rows a read fills, the
PORT row in every state, LEAVE and RELEASE PORT by their 2s holds, the supply's lock, a
card pulled under WRITE's hold on the tab and in the footer, which writes nothing until
the next hold, and
every control, label, value, note and message inside its field in English and German;
`test_hitec_panel_states` the state line of every state, MORE's keypad at its limits, READ
ALL, ABORT and CLEAR by their buttons, the home tag, a hold the finger leaves, values shown
raw or decoded, a D series number and a classic name no model has, a classic checksum that
does not balance, a voltage above 6.0V, a message the state line says once, the registry's
hooks, and a note that does not fit above the message.

`test_hitec_prog_write` runs the write on the loopback: a D series and a classic write and
their read-back, a D series write the servo does not take, the link cut before the save,
after the save and in the read-back, a STOP in a write, a classic cut between a cell and its
balance and a cell without its answer, REPAIR CHECKSUM, the record on a card that takes it,
refuses it and does not answer in 3000ms, ABORT while the write waits for the card, the
record without a card, its verdict at the next read (old values, new values, both, another
servo, another model), RESTORE and its discard, a panel restart with a record on the card,
every refusal of the write, a write across the wrap of the millisecond clock, and the edge
paths: no servo or no entry, a raw value's confirmation, a confirmation after a stop, an arm
request and a refused plan while the card takes the record, a RESTORE with nothing to send,
the record loaded from the card, and the card's answer to a text of before the write that
waits (an aborted write's record, a record's clear, a refusal, no answer within 3000ms),
which releases and ends nothing, and the gate taken again at the card's answer (the write
gate shut, a STOP, ARM pressed).

`test_hitec_prog` adds the write gate at CONNECT, link loss, STOP and LEAVE, every soft
rule at its bound and one past it, a confirmation that holds for its value and asks one
past, a raw value replaced and brought back by DISCARD EDITS, the edit refusals and a model
the register model does not name. `test_hitec_card` writes and parses the record text: both
series, no record, a wrong check, a truncated text, a wrong header, a line out of its order,
a buffer too small and an unknown series or port; and the servo file text: both series, the
model line of each kind of model, a text at its longest, a wrong series, a hand-edited file
(a changed digit, a wrong check, a cut text, an extra line, a CR, a lower-case digit, a byte
after the check line) and a buffer too small.

`test_hitec_card_run` runs the card's side over a folder in memory: a save by proposed and
by typed name, each refusal of the card, all 999 proposed names taken, a list of one page
and pages behind the first 64 files, a load, a file larger than any servo file, a damaged
file, one not on the card, and a backup file by its backup line or, without the line, by a
proposed name. `test_servo_store` runs the store of servo files under a stem: names,
proposals, saves, lists and loads, under the stem `HITEC` and, in one case, `KST`.
`test_hitec_prog_file` runs the files and backups on the loopback: the backup file before
the first write and once a session, a card that is full, write protected, failing, gone or
silent for 5000ms (no write goes), ABORT and STOP while it waits, the wait across the wrap
of the millisecond clock, the backup in RAM without a card and saved when a card comes, the
backup of another servo, saves by hand and their refusals, FILES' pages, the request id's
wrap, a load into the draft with the write gate shut and open, the other series and layout, another
model, a soft rule, a hand-edited file, values outside the editable ones counted, a raw
value back by a load, the load's gates (ARMED, STOP, no read, a read owed), RESTORE of a
D series backup with a raw value, the unit confirmed, after a write and after a lost link,
and FACTORY DEFAULT of a classic servo.

`test_hitec_prog_backup` runs the load of a backup file: FACTORY DEFAULT of an HS-7955TG
undone after LEAVE and CONNECT, cell 0x22 included; a backup file of another servo, a save
by hand and a file without the backup line, which load as any file; a cell no setting names
counted, written and waited for; the D series; the backup line the bench writes; a load
answered after LEAVE and CONNECT. `test_hitec_prog_chain` runs the chain that ties a D
series read to the read before it: a swap to a D485HW with other values (one register, one
count, is enough) and to one with the values of the last read (not told apart); a verified
write of the ID; a write left unverified with the verdicts SAME, DONE, MIX and OTHER, and
with its record discarded; LEAVE and CONNECT; a lost link; a classic servo of another
serial; the message in both languages. `test_hitec_prog_unit` runs the unit a session's
backup is of: a second unit of one model with another serial or ID takes its own backup;
the same unit read again keeps it; RESTORE goes for a classic servo with one serial, and
for a D series servo and a classic one without a serial only with the unit confirmed, the
second read still run; the serial's limits, '0' to '9' and each cell read; the backup's age
across the clock wrap; a swap with no read after it, ended by the second read; a READ ALL
aborted after a swap; ABORT and STOP during RESTORE's second read. `test_hitec_panel_unit`
runs the RESTORE page that asks for the unit: its lines, its hold, a short press and its
hint, CANCEL, a tap elsewhere, a finger off the button, a cancelled touch, STOP during the
hold, the age in seconds and minutes, and both languages without a card.

`test_hitec_prog_reread` runs the second read before a write's plan (reads that agree or
differ, ABORT, STOP, its time); `test_servo_restore` SERVO's question after a LEAVE ([Servo
programmer, Tests](docs/ServoProgrammer.md#tests)). `test_hitec_panel_file` runs the
overlay's FILES row, its pages and their turn back to the first, the keyboard of a new name
and the names the card refuses, a load, CHECK THIS FILE, a backup file's stored values on
the load page, in its message and on LEAVE, the backup file's lines on the SERVO tab, the SERVO tab's
no-card line and the notes of what the write does (D series, classic, stored values outside
the settings) while edits wait, RESTORE and FACTORY DEFAULT from their rows, both refused with an
edit standing, and every new page and message in both languages.

`test_hitec_panel_write` runs the overlay's lists, keypad refusals, the D series FAILSAFE
list and its keypad, CHECK THIS CHANGE, the write's 2s hold (a tap, a release before 2s, a
hold of 2s, a refusal at the press), LEAVE PROGRAMMING with unwritten edits and without,
BACK that keeps the edits and the hold that drops them, in English and German, REPAIR CHECKSUM under MORE, RESTORE after an interrupted write, with
STOP latched a foot line that offers no CLEAR, the card half and the state line of each
phase, the record notes, RESTORE's page, the refusals the pages say, the keypads on a raw
value, a pressed row, every write message's lines, and a message line a note already says
shown once with the message's other lines kept. `test_hitec_rx_link` runs the panel's module
that writes SETUP's Hitec D receive to the page, against an IOmcu of 4.24 and of 4.23.

`test_page_console` runs the bench console (`shared/outputs/page_console.c`) on a page table
with the HITEC page: the raw read and write, the link's refusals, the parsing, the hitec
commands down to the registers they stage, `hitec open` with `pu` and `pre`, the classic and
D series commands refused on a line of the other family, one report for a CLOSE of a watched
transaction, the worked example of `docs/LinkHitec.md`, `more` setting the `MORE` bit on
each step command and on no other, and a console that does not hold the link's failsafe off.
`test_kst_port` holds the KST page to a port the HITEC page holds, and `test_link_watchdog`
holds `link_dev_apply()` to the watchdog it leaves alone. ctest also runs this case outside
the suite executables: `sense_trace_tool`, `tools/sense_trace.py` on a synthetic console log
(`test/host/test_sense_trace_tool.py`).

Coverage floors: 94% overall, 85% for every file. `tools/coverage.py --check` fails on drift
of the table below and of the figure in the two READMEs, and on a C file under `shared/` or
a core file under `protocols/` that is in neither of its two lists, is not compiled, or has
no counters. CI runs `--check` on a push to `main` or a tag and on a manual run; on a pull
request it runs `--report-drift`, which reports drift as a warning and a job summary with
the files and the old and new totals, passes, and fails on the floors and the same files. `render_ui.py --check`, `render_dial.py --check` and `render_node.py --check` hold
1706 committed screenshots to the current render, 853 in English and the same 853 in German, and `render_ui.py --fit` fails on a string that
overflows where it is drawn, in either language, except an English overflow it lists as
known (none listed). `image_slot.py` holds the panel image to the smaller of its two update
slots.

`stack_check.py --iomcu` holds each IOmcu core's deepest chain, one interrupt and 256 bytes
to the core's stack: core 0 reaches 1568 of 4096 with 528 for an interrupt. `stack_check.py`
holds each panel task's deepest chain on the ESP32-P4, decoded from its RISC-V code, and
1024 bytes to the task's stack; the main task reaches 5424 of 8192. `frame_cost.py` holds 27
modes to ceilings of L2 fills under the P4's caches; the bench frame has no ceiling while
the PSRAM bandwidth is not measured, and `test_frame_cost.py` measures five modes twice,
from paths of different lengths, and fails on one fill of difference.

No tool holds the internal RAM; the panel prints it, and every stack's high-water mark, on
its console. `check_docs.py` holds the protocol version, the heartbeat and link timings, the
heartbeat and CAN pins, the coverage floors, the stack margin, the servo test's constants
and the ESP-IDF and pico-sdk tags the pages state to the headers, the tools and `ci.yml`.
`check_sanitizers.py` holds every compile command of the sanitizer build to
`-fsanitize=address,undefined -fno-sanitize-recover=all`.

<!-- coverage:start -->
| File | Lines | Covered | Coverage |
| --- | ---: | ---: | ---: |
| `shared/gfx/gfx.c` | 668 | 660 | 98.8% |
| `shared/gfx/gfx_text.c` | 255 | 243 | 95.3% |
| `shared/gfx/gfx_seg.c` | 102 | 99 | 97.1% |
| `shared/gfx/gfx_sprite.c` | 74 | 72 | 97.3% |
| `shared/gfx/gfx_damage.c` | 116 | 116 | 100.0% |
| `shared/gfx/gfx_ring.c` | 116 | 113 | 97.4% |
| `shared/gfx/gfx_turn.c` | 111 | 109 | 98.2% |
| `shared/gfx/gfx_trapezoid.c` | 23 | 22 | 95.7% |
| `shared/gfx/gfx_rrect.c` | 210 | 204 | 97.1% |
| `shared/touch/axs5106.c` | 11 | 11 | 100.0% |
| `shared/touch/cst816.c` | 6 | 6 | 100.0% |
| `shared/touch/ft5x06.c` | 9 | 9 | 100.0% |
| `shared/touch/touch_map.c` | 128 | 128 | 100.0% |
| `shared/touch/touch_merge.c` | 165 | 165 | 100.0% |
| `shared/ui/ui_theme.c` | 47 | 46 | 97.9% |
| `shared/ui/ui_widgets.c` | 432 | 425 | 98.4% |
| `shared/ui/ui_icons.c` | 199 | 199 | 100.0% |
| `shared/ui/ui_band.c` | 477 | 452 | 94.8% |
| `shared/ui/analyser_pass.c` | 323 | 320 | 99.1% |
| `shared/ui/analyser_supply.c` | 209 | 209 | 100.0% |
| `shared/ui/rx_pass_map.c` | 203 | 202 | 99.5% |
| `shared/ui/rx_pick.c` | 140 | 140 | 100.0% |
| `shared/ui/ui_wrap.c` | 65 | 65 | 100.0% |
| `shared/ui/scan_flow.c` | 153 | 150 | 98.0% |
| `shared/ui/scanner_pane.c` | 176 | 160 | 90.9% |
| `shared/ui/scanner_code.c` | 148 | 136 | 91.9% |
| `shared/ui/iomcu_screen.c` | 369 | 337 | 91.3% |
| `shared/ui/about_screen.c` | 190 | 175 | 92.1% |
| `shared/ui/about_draw.c` | 137 | 132 | 96.3% |
| `shared/ui/ui_help.c` | 400 | 389 | 97.2% |
| `shared/ui/help_outputs.c` | 74 | 72 | 97.3% |
| `shared/ui/help_setup.c` | 98 | 95 | 96.9% |
| `shared/ui/help_logs.c` | 108 | 106 | 98.2% |
| `shared/ui/help_files.c` | 24 | 23 | 95.8% |
| `shared/ui/help_upd.c` | 83 | 80 | 96.4% |
| `shared/ui/help_wifi.c` | 59 | 59 | 100.0% |
| `shared/ui/ui_watermark.c` | 44 | 42 | 95.5% |
| `shared/ui/ui_plot.c` | 200 | 191 | 95.5% |
| `shared/ui/ui_slider.c` | 175 | 164 | 93.7% |
| `shared/ui/ui_tabs.c` | 97 | 89 | 91.8% |
| `shared/ui/ui_workbench.c` | 65 | 65 | 100.0% |
| `shared/ui/ui_target_row.c` | 93 | 92 | 98.9% |
| `shared/ui/port_ref.c` | 134 | 129 | 96.3% |
| `shared/ui/servo_node_target.c` | 51 | 50 | 98.0% |
| `shared/ui/servo_node_drive.c` | 201 | 201 | 100.0% |
| `shared/ui/servo_node_link.c` | 331 | 327 | 98.8% |
| `shared/ui/servo_node_run.c` | 202 | 202 | 100.0% |
| `shared/ui/servo_node_runs.c` | 246 | 242 | 98.4% |
| `shared/ui/servo_node_ready.c` | 68 | 68 | 100.0% |
| `shared/ui/prog_registry.c` | 440 | 438 | 99.5% |
| `shared/ui/ui_text.c` | 140 | 139 | 99.3% |
| `shared/ui/ui_router.c` | 622 | 610 | 98.1% |
| `shared/ui/ui_router_alert.c` | 36 | 36 | 100.0% |
| `shared/ui/ui_router_screens.c` | 68 | 68 | 100.0% |
| `shared/ui/ui_alert_slot.c` | 39 | 39 | 100.0% |
| `shared/ui/ui_value_ask.c` | 8 | 8 | 100.0% |
| `shared/ui/splash_screen.c` | 72 | 69 | 95.8% |
| `shared/ui/overview_screen.c` | 165 | 161 | 97.6% |
| `shared/ui/motor_screen.c` | 343 | 335 | 97.7% |
| `shared/ui/motor_events.c` | 244 | 232 | 95.1% |
| `shared/ui/motor_draw.c` | 417 | 408 | 97.8% |
| `shared/ui/motor_workbench.c` | 186 | 176 | 94.6% |
| `shared/ui/motor_settings_page.c` | 88 | 87 | 98.9% |
| `shared/ui/motor_program_page.c` | 207 | 187 | 90.3% |
| `shared/ui/motor_logname.c` | 226 | 217 | 96.0% |
| `shared/ui/motor_guide.c` | 74 | 72 | 97.3% |
| `shared/ui/supply_screen.c` | 627 | 614 | 97.9% |
| `shared/ui/supply_events.c` | 344 | 343 | 99.7% |
| `shared/ui/supply_draw.c` | 418 | 399 | 95.5% |
| `shared/ui/supply_settings.c` | 154 | 148 | 96.1% |
| `shared/ui/supply_guide.c` | 81 | 81 | 100.0% |
| `shared/ui/prog5v_box.c` | 348 | 348 | 100.0% |
| `shared/ui/prog_choice.c` | 132 | 131 | 99.2% |
| `shared/ui/ui_keypad.c` | 312 | 307 | 98.4% |
| `shared/ui/ui_setting_keypad.c` | 138 | 135 | 97.8% |
| `shared/ui/ui_textkey.c` | 613 | 590 | 96.2% |
| `shared/ui/ui_textkey_cursor.c` | 111 | 109 | 98.2% |
| `shared/ui/ui_shot.c` | 245 | 245 | 100.0% |
| `shared/ui/shot_gate.c` | 65 | 65 | 100.0% |
| `shared/ui/screen_dim.c` | 115 | 113 | 98.3% |
| `shared/ui/shot_hold.c` | 67 | 67 | 100.0% |
| `shared/ui/stop_hold.c` | 51 | 51 | 100.0% |
| `shared/ui/ui_pinlist.c` | 62 | 62 | 100.0% |
| `shared/ui/ui_board.c` | 94 | 93 | 98.9% |
| `shared/ui/servo_screen.c` | 424 | 414 | 97.6% |
| `shared/ui/servo_screen_sweep.c` | 516 | 493 | 95.5% |
| `shared/ui/servo_screen_link.c` | 489 | 479 | 98.0% |
| `shared/ui/servo_screen_touch.c` | 313 | 307 | 98.1% |
| `shared/ui/servo_screen_draw.c` | 466 | 440 | 94.4% |
| `shared/ui/servo_settings_panel.c` | 700 | 642 | 91.7% |
| `shared/ui/servo_settings_draw.c` | 363 | 331 | 91.2% |
| `shared/ui/servo_test_panel.c` | 527 | 518 | 98.3% |
| `shared/ui/servo_test_ready.c` | 394 | 384 | 97.5% |
| `shared/ui/servo_test_list.c` | 53 | 49 | 92.5% |
| `shared/ui/servo_limit_panel.c` | 355 | 342 | 96.3% |
| `shared/ui/servo_limit_ready.c` | 331 | 323 | 97.6% |
| `shared/ui/servo_limit_card.c` | 237 | 214 | 90.3% |
| `shared/ui/servo_graph_key.c` | 100 | 97 | 97.0% |
| `shared/ui/servo_limit_seam.c` | 92 | 88 | 95.7% |
| `shared/ui/servo_workbench.c` | 190 | 188 | 99.0% |
| `shared/ui/servo_rudder_panel.c` | 483 | 478 | 99.0% |
| `shared/ui/servo_rudder_auto_panel.c` | 683 | 625 | 91.5% |
| `shared/ui/servo_rudder_auto_ready.c` | 346 | 340 | 98.3% |
| `shared/ui/servo_ready.c` | 586 | 566 | 96.6% |
| `shared/ui/servo_power_view.c` | 103 | 97 | 94.2% |
| `shared/ui/servo_prog_ready.c` | 273 | 268 | 98.2% |
| `shared/ui/servo_drive_ready.c` | 539 | 516 | 95.7% |
| `shared/ui/servo_rudder_flap.c` | 101 | 99 | 98.0% |
| `shared/ui/servo_guide.c` | 306 | 301 | 98.4% |
| `shared/ui/servo_fn.c` | 85 | 84 | 98.8% |
| `shared/ui/servo_hub.c` | 273 | 260 | 95.2% |
| `shared/ui/servo_footer.c` | 188 | 182 | 96.8% |
| `shared/ui/servo_lists.c` | 268 | 264 | 98.5% |
| `shared/ui/run_info.c` | 23 | 23 | 100.0% |
| `shared/ui/servo_pick.c` | 99 | 99 | 100.0% |
| `shared/ui/servo_label_rows.c` | 177 | 176 | 99.4% |
| `shared/ui/servo_run_supply.c` | 82 | 81 | 98.8% |
| `shared/ui/servo_angle_pick.c` | 277 | 269 | 97.1% |
| `shared/ui/servo_angle_node.c` | 151 | 142 | 94.0% |
| `shared/ui/sprog.c` | 547 | 542 | 99.1% |
| `shared/ui/sprog_draw.c` | 437 | 436 | 99.8% |
| `shared/ui/sprog_page.c` | 88 | 88 | 100.0% |
| `shared/ui/kst_panel.c` | 352 | 346 | 98.3% |
| `shared/ui/kst_panel_text.c` | 199 | 199 | 100.0% |
| `shared/ui/kst_panel_warn.c` | 276 | 270 | 97.8% |
| `shared/ui/kst_panel_edit.c` | 411 | 395 | 96.1% |
| `shared/ui/kst_panel_touch.c` | 149 | 149 | 100.0% |
| `shared/ui/kst_panel_run.c` | 161 | 155 | 96.3% |
| `shared/ui/kst_panel_draw.c` | 353 | 348 | 98.6% |
| `shared/ui/esc_wire_panel.c` | 569 | 540 | 94.9% |
| `shared/ui/hitec_panel.c` | 228 | 228 | 100.0% |
| `shared/ui/hitec_panel_text.c` | 512 | 509 | 99.4% |
| `shared/ui/hitec_panel_edit.c` | 433 | 427 | 98.6% |
| `shared/ui/hitec_panel_page.c` | 171 | 169 | 98.8% |
| `shared/ui/hitec_panel_touch.c` | 171 | 168 | 98.2% |
| `shared/ui/hitec_panel_draw.c` | 240 | 239 | 99.6% |
| `shared/ui/hitec_panel_file.c` | 237 | 236 | 99.6% |
| `shared/ui/hitec_panel_run.c` | 107 | 107 | 100.0% |
| `shared/ui/hitec_panel_move.c` | 172 | 170 | 98.8% |
| `shared/ui/analyser_screen.c` | 600 | 583 | 97.2% |
| `shared/ui/analyser_lanes.c` | 96 | 96 | 100.0% |
| `shared/ui/analyser_raw.c` | 129 | 129 | 100.0% |
| `shared/ui/balance_screen.c` | 482 | 480 | 99.6% |
| `shared/ui/battery_screen.c` | 226 | 221 | 97.8% |
| `shared/ui/esc_stick_pages.c` | 117 | 112 | 95.7% |
| `shared/ui/esc_stick_panel.c` | 618 | 598 | 96.8% |
| `shared/ui/esc_stick_list.c` | 299 | 286 | 95.7% |
| `shared/ui/esc_stick_touch.c` | 301 | 297 | 98.7% |
| `shared/ui/esc_stick_settings.c` | 71 | 69 | 97.2% |
| `shared/ui/esc_stick_draw.c` | 446 | 434 | 97.3% |
| `shared/ui/esc_stick_draw_run.c` | 595 | 551 | 92.6% |
| `shared/ui/esc_stick_guide.c` | 72 | 71 | 98.6% |
| `shared/ui/log_viewer_screen.c` | 399 | 389 | 97.5% |
| `shared/ui/log_viewer_load.c` | 259 | 238 | 91.9% |
| `shared/ui/log_viewer_draw.c` | 483 | 469 | 97.1% |
| `shared/ui/log_viewer_events.c` | 525 | 515 | 98.1% |
| `shared/ui/log_graph.c` | 283 | 273 | 96.5% |
| `shared/ui/log_graph_xy.c` | 91 | 88 | 96.7% |
| `shared/ui/log_graph_time.c` | 245 | 235 | 95.9% |
| `shared/ui/log_graph_draw.c` | 490 | 467 | 95.3% |
| `shared/ui/log_compare.c` | 416 | 397 | 95.4% |
| `shared/ui/log_compare_events.c` | 227 | 221 | 97.4% |
| `shared/ui/log_compare_draw.c` | 424 | 412 | 97.2% |
| `shared/ui/log_graph_events.c` | 153 | 149 | 97.4% |
| `shared/ui/log_cursors.c` | 149 | 144 | 96.6% |
| `shared/ui/graph_key.c` | 98 | 98 | 100.0% |
| `shared/ui/logs_strip.c` | 40 | 37 | 92.5% |
| `shared/ui/log_select.c` | 56 | 56 | 100.0% |
| `shared/ui/log_table.c` | 341 | 321 | 94.1% |
| `shared/ui/files_screen.c` | 702 | 680 | 96.9% |
| `shared/ui/layout_screen.c` | 144 | 137 | 95.1% |
| `shared/ui/layout_wall.c` | 83 | 82 | 98.8% |
| `shared/ui/ports_view.c` | 329 | 326 | 99.1% |
| `shared/ui/files_draw.c` | 337 | 325 | 96.4% |
| `shared/ui/files_events.c` | 228 | 227 | 99.6% |
| `shared/ui/files_text.c` | 161 | 148 | 91.9% |
| `shared/ui/text_view.c` | 385 | 378 | 98.2% |
| `shared/ui/text_view_draw.c` | 270 | 255 | 94.4% |
| `shared/ui/text_view_keys.c` | 489 | 471 | 96.3% |
| `shared/ui/label_bitmap.c` | 147 | 147 | 100.0% |
| `shared/ui/label_layout.c` | 299 | 286 | 95.7% |
| `shared/ui/print_ctl.c` | 638 | 590 | 92.5% |
| `shared/ui/print_req.c` | 73 | 70 | 95.9% |
| `shared/ui/prn_ble.c` | 103 | 103 | 100.0% |
| `shared/ui/prn_index.c` | 78 | 77 | 98.7% |
| `shared/ui/prn_index_build.c` | 79 | 77 | 97.5% |
| `shared/ui/wireless_printer_drv.c` | 191 | 187 | 97.9% |
| `shared/ui/print_spec.c` | 28 | 28 | 100.0% |
| `shared/ui/settings_screen.c` | 350 | 341 | 97.4% |
| `shared/ui/settings_draw.c` | 109 | 105 | 96.3% |
| `shared/ui/settings_rows.c` | 61 | 60 | 98.4% |
| `shared/ui/ui_setlist.c` | 694 | 680 | 98.0% |
| `shared/ui/ui_setlist_draw.c` | 310 | 292 | 94.2% |
| `shared/ui/ui_setlist_hold.c` | 67 | 66 | 98.5% |
| `shared/ui/ui_footer.c` | 42 | 41 | 97.6% |
| `shared/ui/sensors_pane.c` | 107 | 107 | 100.0% |
| `shared/ui/sensors_rows.c` | 252 | 252 | 100.0% |
| `shared/ui/outputs_screen.c` | 399 | 396 | 99.2% |
| `shared/ui/outputs_grid_draw.c` | 330 | 327 | 99.1% |
| `shared/ui/outputs_node.c` | 410 | 402 | 98.0% |
| `shared/ui/outputs_node_draw.c` | 261 | 256 | 98.1% |
| `shared/ui/outputs_view.c` | 95 | 94 | 99.0% |
| `shared/ui/outputs_port.c` | 210 | 208 | 99.0% |
| `shared/ui/outputs_port_entry.c` | 428 | 420 | 98.1% |
| `shared/ui/port_view.c` | 97 | 97 | 100.0% |
| `shared/ui/port_mail.c` | 103 | 103 | 100.0% |
| `shared/ui/picker_screen.c` | 460 | 455 | 98.9% |
| `shared/ui/picker_geometry.c` | 163 | 159 | 97.5% |
| `shared/ui/picker_draw.c` | 349 | 347 | 99.4% |
| `shared/ui/picker_cat.c` | 96 | 94 | 97.9% |
| `shared/ui/ui_cats.c` | 65 | 64 | 98.5% |
| `shared/ui/picker_port.c` | 122 | 115 | 94.3% |
| `shared/ui/picker_tag.c` | 60 | 60 | 100.0% |
| `shared/ui/pin_take.c` | 299 | 284 | 95.0% |
| `shared/ui/copy_pick.c` | 158 | 158 | 100.0% |
| `shared/ui/board_drawing.c` | 88 | 85 | 96.6% |
| `shared/ui/busfault_screen.c` | 453 | 452 | 99.8% |
| `shared/ui/wifi_screen.c` | 632 | 625 | 98.9% |
| `shared/ui/wifi_kept.c` | 31 | 31 | 100.0% |
| `shared/ui/wifi_view.c` | 15 | 15 | 100.0% |
| `shared/ui/update_screen.c` | 180 | 179 | 99.4% |
| `shared/ui/coproc_update_screen.c` | 266 | 266 | 100.0% |
| `shared/ui/upd_screen.c` | 363 | 344 | 94.8% |
| `shared/ui/upd_remind.c` | 163 | 153 | 93.9% |
| `shared/ui/upd_single.c` | 182 | 180 | 98.9% |
| `shared/ui/upd_settings.c` | 57 | 53 | 93.0% |
| `shared/ui/upd_c6.c` | 171 | 166 | 97.1% |
| `shared/ui/upd_dev.c` | 334 | 327 | 97.9% |
| `shared/ui/upd_prn.c` | 111 | 107 | 96.4% |
| `shared/ui/upd_fetch.c` | 105 | 105 | 100.0% |
| `shared/ui/upd_wizard.c` | 308 | 308 | 100.0% |
| `shared/ui/upd_run.c` | 44 | 44 | 100.0% |
| `shared/ui/upd_wiz_view.c` | 325 | 313 | 96.3% |
| `shared/ui/upd_wiz_card.c` | 217 | 216 | 99.5% |
| `shared/ui/imu_ctl.c` | 108 | 108 | 100.0% |
| `shared/ui/imu_ble.c` | 150 | 149 | 99.3% |
| `shared/ui/imu_sensor.c` | 234 | 234 | 100.0% |
| `shared/ui/imu_view.c` | 117 | 113 | 96.6% |
| `shared/ui/dial_ctl.c` | 266 | 250 | 94.0% |
| `shared/ui/dial_stream.c` | 242 | 234 | 96.7% |
| `shared/ui/dial_panel.c` | 231 | 219 | 94.8% |
| `shared/ui/ui_focus.c` | 430 | 381 | 88.6% |
| `shared/ui/ui_focus_list.c` | 72 | 68 | 94.4% |
| `shared/ui/ui_focus_screens.c` | 23 | 22 | 95.7% |
| `shared/ui/wireless_pane.c` | 287 | 284 | 99.0% |
| `shared/ui/wireless_pnode.c` | 182 | 175 | 96.2% |
| `shared/ui/wireless_node.c` | 240 | 233 | 97.1% |
| `shared/ui/wireless_imu.c` | 173 | 167 | 96.5% |
| `shared/ui/wl_search.c` | 230 | 215 | 93.5% |
| `shared/ui/wl_search_draw.c` | 153 | 146 | 95.4% |
| `shared/ui/rnode_ctl.c` | 306 | 300 | 98.0% |
| `shared/ui/pnode_ctl.c` | 278 | 273 | 98.2% |
| `shared/ui/node_cfg_link.c` | 170 | 161 | 94.7% |
| `shared/ui/pnode_meter.c` | 261 | 257 | 98.5% |
| `shared/ui/settings_panes.c` | 43 | 43 | 100.0% |
| `shared/ui/bal_ctl.c` | 221 | 214 | 96.8% |
| `shared/ui/nb_core.c` | 261 | 252 | 96.5% |
| `shared/ui/node_balance.c` | 162 | 159 | 98.2% |
| `shared/ui/wireless_bal.c` | 148 | 136 | 91.9% |
| `shared/ui/ang_node.c` | 309 | 305 | 98.7% |
| `shared/ui/wireless_ang.c` | 232 | 210 | 90.5% |
| `shared/ui/srv_node.c` | 700 | 660 | 94.3% |
| `shared/ui/srv_node_chan.c` | 128 | 128 | 100.0% |
| `shared/ui/srv_win.c` | 131 | 129 | 98.5% |
| `shared/ui/srv_win_log.c` | 33 | 33 | 100.0% |
| `shared/ui/srv_log.c` | 147 | 145 | 98.6% |
| `shared/ui/srv_tun.c` | 168 | 164 | 97.6% |
| `shared/ui/srv_thr.c` | 183 | 172 | 94.0% |
| `shared/ui/node_motor.c` | 267 | 266 | 99.6% |
| `shared/ui/rio.c` | 242 | 237 | 97.9% |
| `shared/ui/rio_bind.c` | 82 | 79 | 96.3% |
| `shared/ui/rio_prog.c` | 300 | 295 | 98.3% |
| `shared/ui/rio_pulse.c` | 112 | 112 | 100.0% |
| `shared/ui/prog_node.c` | 106 | 106 | 100.0% |
| `shared/ui/rio_esc.c` | 321 | 319 | 99.4% |
| `shared/ui/esc_wire_node.c` | 119 | 119 | 100.0% |
| `shared/ui/srvn_req.c` | 33 | 33 | 100.0% |
| `shared/ui/srvn_model.c` | 310 | 278 | 89.7% |
| `shared/ui/srvn_screen.c` | 685 | 637 | 93.0% |
| `shared/ui/srvn_draw.c` | 143 | 140 | 97.9% |
| `shared/ui/srvn_tabs.c` | 434 | 429 | 98.8% |
| `shared/ui/srvn_graph.c` | 101 | 101 | 100.0% |
| `shared/ui/srvn_graph_tab.c` | 160 | 155 | 96.9% |
| `shared/ui/srvn_log_tab.c` | 143 | 135 | 94.4% |
| `shared/ui/srvn_test.c` | 615 | 609 | 99.0% |
| `shared/ui/srvn_test_report.c` | 301 | 292 | 97.0% |
| `shared/ui/srvn_test_tab.c` | 267 | 239 | 89.5% |
| `shared/ui/srvn_test_draw.c` | 276 | 250 | 90.6% |
| `shared/ui/srvn_bus.c` | 226 | 222 | 98.2% |
| `shared/ui/srvn_bus_tab.c` | 323 | 306 | 94.7% |
| `shared/ui/srvn_bus_draw.c` | 194 | 171 | 88.1% |
| `shared/ui/wireless_srv.c` | 307 | 275 | 89.6% |
| `shared/ui/srv_pair.c` | 183 | 183 | 100.0% |
| `shared/ui/srv_bond.c` | 110 | 108 | 98.2% |
| `shared/ui/srv_accept.c` | 41 | 41 | 100.0% |
| `shared/ui/wireless_printer.c` | 275 | 265 | 96.4% |
| `shared/ui/motor_balance.c` | 350 | 344 | 98.3% |
| `shared/ui/mbal_guide.c` | 188 | 185 | 98.4% |
| `shared/ui/sbk_ctl.c` | 290 | 264 | 91.0% |
| `shared/ui/sbk_screen.c` | 160 | 146 | 91.2% |
| `shared/ui/sbk_draw.c` | 155 | 132 | 85.2% |
| `shared/ui/sbk_rows.c` | 37 | 36 | 97.3% |
| `shared/settings/settings.c` | 477 | 470 | 98.5% |
| `shared/settings/settings_sensors.c` | 150 | 149 | 99.3% |
| `shared/settings/settings_text.c` | 14 | 13 | 92.9% |
| `shared/settings/settings_file.c` | 372 | 366 | 98.4% |
| `shared/settings/settings_backup.c` | 164 | 159 | 97.0% |
| `shared/logfile/log_numbers.c` | 396 | 375 | 94.7% |
| `shared/logfile/log_csv.c` | 554 | 527 | 95.1% |
| `shared/logfile/log_reader.c` | 212 | 203 | 95.8% |
| `shared/logfile/log_fields.c` | 82 | 81 | 98.8% |
| `shared/logfile/log_preset.c` | 80 | 80 | 100.0% |
| `shared/logfile/log_marks.c` | 360 | 347 | 96.4% |
| `shared/logfile/log_fig.c` | 365 | 359 | 98.4% |
| `shared/logfile/log_fig_read.c` | 239 | 225 | 94.1% |
| `shared/logfile/log_fig_kinds.c` | 88 | 85 | 96.6% |
| `shared/logfile/log_span.c` | 63 | 60 | 95.2% |
| `shared/logfile/log_sweep.c` | 143 | 142 | 99.3% |
| `shared/logfile/log_name.c` | 178 | 178 | 100.0% |
| `shared/logfile/log_info.c` | 117 | 116 | 99.2% |
| `shared/logfile/log_event.c` | 84 | 84 | 100.0% |
| `shared/logfile/log_take.c` | 107 | 104 | 97.2% |
| `shared/logfile/card_tree.c` | 81 | 81 | 100.0% |
| `shared/logfile/servo_id.c` | 144 | 144 | 100.0% |
| `shared/logfile/servo_name.c` | 65 | 65 | 100.0% |
| `shared/logfile/servo_active.c` | 70 | 70 | 100.0% |
| `shared/logfile/servo_take.c` | 77 | 77 | 100.0% |
| `shared/logfile/servo_trend.c` | 8 | 8 | 100.0% |
| `shared/logfile/servo_look.c` | 128 | 127 | 99.2% |
| `shared/logfile/fault_log.c` | 58 | 58 | 100.0% |
| `shared/files/text_buf.c` | 494 | 493 | 99.8% |
| `shared/files/text_hl.c` | 340 | 340 | 100.0% |
| `shared/files/fm_name.c` | 138 | 138 | 100.0% |
| `shared/files/fm_select.c` | 76 | 76 | 100.0% |
| `shared/files/fm_rules.c` | 205 | 204 | 99.5% |
| `shared/files/fm_tree.c` | 229 | 225 | 98.2% |
| `shared/files/fm_ops.c` | 511 | 505 | 98.8% |
| `shared/files/fm_logname.c` | 26 | 24 | 92.3% |
| `shared/files/fm_req.c` | 89 | 88 | 98.9% |
| `shared/files/fm_crc.c` | 6 | 6 | 100.0% |
| `shared/files/png_enc.c` | 217 | 217 | 100.0% |
| `shared/files/shot_file.c` | 133 | 133 | 100.0% |
| `shared/safety/heartbeat.c` | 69 | 69 | 100.0% |
| `shared/safety/arming.c` | 288 | 284 | 98.6% |
| `shared/safety/rx_cancel.c` | 20 | 20 | 100.0% |
| `shared/safety/safety_gate.c` | 69 | 69 | 100.0% |
| `shared/safety/flash_gate.c` | 6 | 6 | 100.0% |
| `shared/safety/reset_cause.c` | 65 | 65 | 100.0% |
| `shared/safety/boot_diag.c` | 34 | 34 | 100.0% |
| `shared/safety/touch_loss.c` | 89 | 89 | 100.0% |
| `shared/safety/frame_watch.c` | 21 | 21 | 100.0% |
| `shared/safety/loop_watch.c` | 34 | 34 | 100.0% |
| `shared/safety/bench_pair.c` | 451 | 433 | 96.0% |
| `shared/safety/error_stop.c` | 14 | 14 | 100.0% |
| `shared/safety/error_sites.c` | 95 | 95 | 100.0% |
| `shared/safety/prog5v_lost.c` | 110 | 110 | 100.0% |
| `shared/safety/stop_latch.c` | 158 | 158 | 100.0% |
| `shared/servo/servo_limit.c` | 148 | 141 | 95.3% |
| `shared/servo/servo_sync.c` | 181 | 175 | 96.7% |
| `shared/servo/servo_sweep.c` | 118 | 114 | 96.6% |
| `shared/servo/servo_move.c` | 145 | 145 | 100.0% |
| `shared/servo/servo_test.c` | 811 | 798 | 98.4% |
| `shared/servo/servo_brownout.c` | 35 | 35 | 100.0% |
| `shared/servo/servo_rudder.c` | 45 | 45 | 100.0% |
| `shared/servo/servo_str.c` | 57 | 57 | 100.0% |
| `shared/servo/servo_report.c` | 549 | 549 | 100.0% |
| `shared/servo/servo_limrun.c` | 658 | 632 | 96.0% |
| `shared/servo/servo_limrun_report.c` | 336 | 333 | 99.1% |
| `shared/servo/servo_gap.c` | 33 | 33 | 100.0% |
| `shared/servo/servo_angle.c` | 38 | 38 | 100.0% |
| `shared/servo/servo_rudder_auto.c` | 697 | 681 | 97.7% |
| `shared/servo/servo_rudder_auto_report.c` | 402 | 401 | 99.8% |
| `shared/servo/servo_rudder_auto_verify.c` | 31 | 30 | 96.8% |
| `shared/servo/servo_rudder_auto_search.c` | 198 | 190 | 96.0% |
| `shared/servo/servo_settle.c` | 63 | 63 | 100.0% |
| `shared/servo/servo_limrun_family.c` | 29 | 29 | 100.0% |
| `shared/servo/servo_limrun_rows.c` | 58 | 58 | 100.0% |
| `shared/servo/servo_start_seq.c` | 205 | 198 | 96.6% |
| `protocols/openyge/openyge_frame.c` | 173 | 170 | 98.3% |
| `protocols/openyge/openyge_status.c` | 39 | 39 | 100.0% |
| `protocols/openyge/openyge_params.c` | 66 | 66 | 100.0% |
| `protocols/openyge/openyge_map.c` | 29 | 29 | 100.0% |
| `protocols/openyge/openyge_guard.c` | 110 | 110 | 100.0% |
| `protocols/openyge/openyge_pio.c` | 86 | 86 | 100.0% |
| `protocols/openyge/openyge_session.c` | 272 | 269 | 98.9% |
| `protocols/openyge/openyge_file.c` | 348 | 342 | 98.3% |
| `shared/esc/esc_json.c` | 625 | 583 | 93.3% |
| `shared/esc/esc_json_lex.c` | 292 | 285 | 97.6% |
| `shared/esc/esc_registry.c` | 168 | 166 | 98.8% |
| `shared/esc/esc_stick.c` | 649 | 637 | 98.2% |
| `shared/esc/esc_stick_rules.c` | 309 | 288 | 93.2% |
| `shared/esc/esc_det.c` | 183 | 181 | 98.9% |
| `shared/esc/esc_stick_read.c` | 75 | 72 | 96.0% |
| `shared/esc/esc_sim.c` | 388 | 365 | 94.1% |
| `shared/servo/servo_sim.c` | 126 | 124 | 98.4% |
| `protocols/sbus/sbus.c` | 112 | 111 | 99.1% |
| `protocols/sumd/sumd.c` | 98 | 97 | 99.0% |
| `protocols/crsf/crsf.c` | 124 | 124 | 100.0% |
| `protocols/exbus/exbus.c` | 120 | 119 | 99.2% |
| `protocols/rxuart/rxu_cfg.c` | 33 | 33 | 100.0% |
| `protocols/rxuart/rxu_ring.c` | 72 | 72 | 100.0% |
| `protocols/rxuart/rxu_burst.c` | 53 | 53 | 100.0% |
| `protocols/rxuart/rxu_edge.c` | 42 | 42 | 100.0% |
| `protocols/rxuart/rxu_block.c` | 71 | 71 | 100.0% |
| `protocols/dshot/dshot_frame.c` | 25 | 25 | 100.0% |
| `protocols/dshot/dshot_telem.c` | 132 | 128 | 97.0% |
| `protocols/dshot/dshot_edt.c` | 33 | 33 | 100.0% |
| `protocols/ppm/ppm.c` | 42 | 42 | 100.0% |
| `protocols/ppmin/ppmin.c` | 124 | 124 | 100.0% |
| `protocols/kst/kst_wire.c` | 142 | 142 | 100.0% |
| `protocols/kst/kst_reg.c` | 180 | 180 | 100.0% |
| `protocols/kst/kst_limits.c` | 140 | 140 | 100.0% |
| `protocols/kst/kst_plan.c` | 396 | 396 | 100.0% |
| `protocols/kst/kst_session.c` | 587 | 586 | 99.8% |
| `protocols/kst/kst_pio.c` | 83 | 83 | 100.0% |
| `protocols/kst/kst_file.c` | 593 | 593 | 100.0% |
| `protocols/hitec/hitec_wire.c` | 269 | 269 | 100.0% |
| `protocols/hitec/hitec_pio.c` | 159 | 159 | 100.0% |
| `protocols/hitec/hitec_pre.c` | 215 | 207 | 96.3% |
| `protocols/hitec/hitec_reg.c` | 497 | 497 | 100.0% |
| `protocols/hitec/hitec_session.c` | 520 | 520 | 100.0% |
| `protocols/hitec/hitec_live.c` | 210 | 210 | 100.0% |
| `protocols/escwire/ew_wire.c` | 28 | 28 | 100.0% |
| `protocols/escwire/ew_pio.c` | 77 | 77 | 100.0% |
| `protocols/escwire/ew_a.c` | 84 | 84 | 100.0% |
| `protocols/escwire/ew_guard.c` | 224 | 224 | 100.0% |
| `protocols/escwire/ew_id.c` | 121 | 121 | 100.0% |
| `protocols/escwire/ew_map.c` | 166 | 166 | 100.0% |
| `protocols/escwire/ew_session.c` | 542 | 542 | 100.0% |
| `protocols/escwire/ew_session_text.c` | 123 | 123 | 100.0% |
| `protocols/escwire/ew_text.c` | 210 | 210 | 100.0% |
| `protocols/escwire/ew_file.c` | 202 | 202 | 100.0% |
| `protocols/escwire/ew_file_read.c` | 485 | 485 | 100.0% |
| `protocols/escwire/ew_file_load.c` | 93 | 93 | 100.0% |
| `protocols/hc05/hc05.c` | 384 | 383 | 99.7% |
| `protocols/hc05/hc05_line.c` | 125 | 125 | 100.0% |
| `protocols/bleuart/bleuart.c` | 574 | 570 | 99.3% |
| `protocols/bleuart/bleuart_adv.c` | 204 | 204 | 100.0% |
| `protocols/bleuart/bleuart_hub.c` | 319 | 317 | 99.4% |
| `protocols/i2c_txq/i2c_txq.c` | 379 | 379 | 100.0% |
| `protocols/witmotion/witmotion.c` | 118 | 118 | 100.0% |
| `protocols/rcnode/rcnode.c` | 502 | 501 | 99.8% |
| `protocols/rcnode/rcnode_win.c` | 97 | 96 | 99.0% |
| `protocols/rcnode/rcnode_adv.c` | 117 | 115 | 98.3% |
| `protocols/rcnode/rcnode_cfg.c` | 63 | 63 | 100.0% |
| `protocols/rcnode/rcnode_ang.c` | 102 | 102 | 100.0% |
| `protocols/rcnode/rcnode_srv.c` | 321 | 321 | 100.0% |
| `protocols/rcnode/rcnode_tun.c` | 125 | 124 | 99.2% |
| `protocols/rcnode/rcnode_sub.c` | 130 | 130 | 100.0% |
| `protocols/bleota/bleota.c` | 115 | 115 | 100.0% |
| `protocols/bleota/bleota_dev.c` | 313 | 309 | 98.7% |
| `protocols/dialknob/dialknob.c` | 551 | 541 | 98.2% |
| `protocols/dialknob/dk_track.c` | 92 | 92 | 100.0% |
| `protocols/dialknob/dk_face.c` | 111 | 111 | 100.0% |
| `protocols/supvan/lzlit.c` | 68 | 68 | 100.0% |
| `protocols/supvan/supvan_frame.c` | 122 | 122 | 100.0% |
| `protocols/supvan/supvan_page.c` | 65 | 65 | 100.0% |
| `protocols/supvan/supvan_job.c` | 307 | 304 | 99.0% |
| `protocols/prnengine/prn_parse.c` | 506 | 500 | 98.8% |
| `protocols/prnengine/prn_parse_img.c` | 262 | 255 | 97.3% |
| `protocols/prnengine/prn_parse_ext.c` | 641 | 626 | 97.7% |
| `protocols/prnengine/prn_check.c` | 195 | 180 | 92.3% |
| `protocols/prnengine/prn_match.c` | 62 | 60 | 96.8% |
| `protocols/prnengine/prn_tmpl.c` | 148 | 148 | 100.0% |
| `protocols/prnengine/prn_image.c` | 110 | 96 | 87.3% |
| `protocols/prnengine/prn_job.c` | 589 | 566 | 96.1% |
| `protocols/tps55285/tps55285_codec.c` | 178 | 178 | 100.0% |
| `protocols/tps55285/tps55285_target.c` | 129 | 129 | 100.0% |
| `protocols/tps55285/tps55285_i2c.c` | 53 | 53 | 100.0% |
| `shared/rsn9/rsn9_glue.c` | 316 | 309 | 97.8% |
| `shared/rsn9/rsn9_kv.c` | 125 | 124 | 99.2% |
| `shared/rsn9/rsn9_parts.c` | 141 | 136 | 96.5% |
| `shared/rsn9/rsn9_power.c` | 74 | 74 | 100.0% |
| `shared/rsn9/rsn9_prog.c` | 196 | 193 | 98.5% |
| `shared/rsn9/rsn9_rail.c` | 654 | 634 | 96.9% |
| `protocols/mcp4728/mcp4728.c` | 53 | 53 | 100.0% |
| `shared/logfile/servo_store.c` | 267 | 265 | 99.2% |
| `shared/outputs/kst_port.c` | 665 | 664 | 99.8% |
| `shared/outputs/hitec_port.c` | 558 | 555 | 99.5% |
| `shared/outputs/esc_port.c` | 590 | 590 | 100.0% |
| `shared/outputs/console_tunnel.c` | 78 | 78 | 100.0% |
| `shared/outputs/esc_console.c` | 92 | 92 | 100.0% |
| `shared/outputs/yge_port.c` | 489 | 484 | 99.0% |
| `shared/outputs/rx_port.c` | 292 | 292 | 100.0% |
| `shared/outputs/rx_frames.c` | 132 | 132 | 100.0% |
| `shared/outputs/rx_frame_page.c` | 100 | 100 | 100.0% |
| `shared/outputs/rx_pass.c` | 247 | 247 | 100.0% |
| `shared/outputs/outputs_fed.c` | 30 | 30 | 100.0% |
| `shared/outputs/sbus_page.c` | 75 | 75 | 100.0% |
| `shared/outputs/sbus_link.c` | 130 | 130 | 100.0% |
| `shared/outputs/yge_console.c` | 90 | 90 | 100.0% |
| `shared/outputs/page_console.c` | 587 | 562 | 95.7% |
| `shared/outputs/prog_port.c` | 460 | 460 | 100.0% |
| `shared/bench/kst_link.c` | 450 | 448 | 99.6% |
| `shared/bench/esc_link.c` | 560 | 540 | 96.4% |
| `shared/bench/esc_prog.c` | 371 | 346 | 93.3% |
| `shared/bench/esc_prog_file.c` | 173 | 158 | 91.3% |
| `shared/bench/esc_card.c` | 121 | 114 | 94.2% |
| `shared/bench/yge_link.c` | 536 | 509 | 95.0% |
| `shared/bench/rx_link.c` | 499 | 493 | 98.8% |
| `shared/bench/rx_pass_link.c` | 389 | 389 | 100.0% |
| `shared/bench/rx_frame_link.c` | 63 | 63 | 100.0% |
| `shared/rxbus/rxbus.c` | 26 | 26 | 100.0% |
| `shared/bench/rxbus_auto.c` | 72 | 72 | 100.0% |
| `shared/rxbus/rxbus_sbus.c` | 68 | 68 | 100.0% |
| `shared/rxbus/rxbus_sumd.c` | 48 | 48 | 100.0% |
| `shared/rxbus/rxbus_crsf.c` | 64 | 64 | 100.0% |
| `shared/rxbus/rxbus_exbus.c` | 50 | 50 | 100.0% |
| `shared/rxbus/rxbus_ppm.c` | 73 | 73 | 100.0% |
| `shared/rxbus/rxbus_set.c` | 24 | 24 | 100.0% |
| `shared/ui/rx_auto.c` | 42 | 42 | 100.0% |
| `shared/bench/yge_prog.c` | 403 | 391 | 97.0% |
| `shared/bench/yge_prog_file.c` | 138 | 129 | 93.5% |
| `shared/bench/yge_card.c` | 101 | 101 | 100.0% |
| `shared/ui/yge_panel.c` | 378 | 348 | 92.1% |
| `shared/ui/yge_panel_edit.c` | 330 | 301 | 91.2% |
| `shared/ui/yge_panel_touch.c` | 325 | 290 | 89.2% |
| `shared/ui/yge_panel_draw.c` | 337 | 323 | 95.8% |
| `shared/ui/yge_panel_text.c` | 193 | 193 | 100.0% |
| `shared/ui/esc_wire_edit.c` | 422 | 413 | 97.9% |
| `shared/ui/esc_wire_touch.c` | 357 | 340 | 95.2% |
| `shared/ui/esc_wire_draw.c` | 450 | 439 | 97.6% |
| `shared/ui/esc_wire_text.c` | 250 | 245 | 98.0% |
| `shared/ui/esc_wire_help.c` | 21 | 21 | 100.0% |
| `shared/bench/hitec_link.c` | 531 | 531 | 100.0% |
| `shared/bench/hitec_prog.c` | 684 | 684 | 100.0% |
| `shared/bench/hitec_prog_write.c` | 568 | 567 | 99.8% |
| `shared/bench/hitec_prog_file.c` | 455 | 452 | 99.3% |
| `shared/bench/hitec_prog_run.c` | 111 | 104 | 93.7% |
| `shared/bench/hitec_move.c` | 371 | 363 | 97.8% |
| `shared/bench/hitec_prog_end.c` | 23 | 23 | 100.0% |
| `shared/bench/hitec_prog_unit.c` | 27 | 27 | 100.0% |
| `shared/bench/hitec_card.c` | 278 | 277 | 99.6% |
| `shared/bench/hitec_card_run.c` | 113 | 113 | 100.0% |
| `shared/bench/kst_prog.c` | 1443 | 1420 | 98.4% |
| `shared/bench/kst_prog_card.c` | 313 | 306 | 97.8% |
| `shared/bench/kst_prog_file.c` | 150 | 146 | 97.3% |
| `shared/bench/kst_card.c` | 139 | 135 | 97.1% |
| `shared/bench/prog_link.c` | 297 | 297 | 100.0% |
| `shared/can/can_timing.c` | 105 | 103 | 98.1% |
| `shared/can/can_selftest.c` | 147 | 137 | 93.2% |
| `shared/can/mcp2515.c` | 55 | 54 | 98.2% |
| `shared/can/can_txq.c` | 67 | 67 | 100.0% |
| `shared/link/link_bringup.c` | 163 | 163 | 100.0% |
| `shared/link/link_can.c` | 112 | 111 | 99.1% |
| `shared/link/link_uart.c` | 113 | 113 | 100.0% |
| `shared/link/link_uart_dev.c` | 83 | 82 | 98.8% |
| `shared/link/link_crc.c` | 14 | 14 | 100.0% |
| `shared/link/link_crc32.c` | 8 | 8 | 100.0% |
| `shared/link/link_dev.c` | 175 | 171 | 97.7% |
| `shared/link/link_gate.c` | 51 | 51 | 100.0% |
| `shared/link/link_host.c` | 169 | 165 | 97.6% |
| `shared/link/link_artxfer.c` | 94 | 93 | 98.9% |
| `shared/link/link_drawing.c` | 141 | 141 | 100.0% |
| `shared/link/link_control.c` | 35 | 35 | 100.0% |
| `shared/link/console_relay.c` | 262 | 253 | 96.6% |
| `shared/link/link_port.c` | 113 | 109 | 96.5% |
| `shared/link/link_pw_names.c` | 24 | 23 | 95.8% |
| `shared/link/link_sha256.c` | 85 | 85 | 100.0% |
| `shared/link/link_update_image.c` | 95 | 89 | 93.7% |
| `shared/link/link_update_dev.c` | 277 | 276 | 99.6% |
| `shared/link/link_update_host.c` | 444 | 441 | 99.3% |
| `shared/artwork/art_store.c` | 193 | 187 | 96.9% |
| `shared/artwork/art_fetch.c` | 81 | 81 | 100.0% |
| `shared/bench/bench_state.c` | 257 | 253 | 98.4% |
| `shared/outputs/outputs.c` | 256 | 253 | 98.8% |
| `shared/outputs/outputs_pages.c` | 367 | 356 | 97.0% |
| `shared/outputs/out_bind.c` | 617 | 604 | 97.9% |
| `shared/outputs/out_bind_copy.c` | 83 | 83 | 100.0% |
| `shared/outputs/out_bind_take.c` | 110 | 109 | 99.1% |
| `shared/outputs/board_fix.c` | 159 | 159 | 100.0% |
| `shared/outputs/rbmod_order.c` | 123 | 121 | 98.4% |
| `shared/outputs/chip_gate.c` | 5 | 5 | 100.0% |
| `shared/outputs/power_page.c` | 267 | 264 | 98.9% |
| `shared/outputs/prog_rail.c` | 281 | 271 | 96.4% |
| `shared/outputs/rail_bind.c` | 35 | 35 | 100.0% |
| `shared/outputs/rsn_pio.c` | 130 | 127 | 97.7% |
| `shared/outputs/out_pwm_map.c` | 20 | 20 | 100.0% |
| `shared/outputs/servo_page.c` | 253 | 251 | 99.2% |
| `shared/outputs/supply_page.c` | 362 | 359 | 99.2% |
| `shared/outputs/prog_supply.c` | 131 | 131 | 100.0% |
| `shared/outputs/out_store_map.c` | 74 | 74 | 100.0% |
| `shared/outputs/out_store_range.c` | 10 | 10 | 100.0% |
| `shared/outputs/out_store_rec.c` | 80 | 80 | 100.0% |
| `shared/outputs/out_stage.c` | 92 | 92 | 100.0% |
| `shared/outputs/out_render.c` | 332 | 327 | 98.5% |
| `shared/outputs/bind_link.c` | 121 | 120 | 99.2% |
| `shared/outputs/servo_cmd.c` | 25 | 25 | 100.0% |
| `shared/outputs/servo_link.c` | 664 | 631 | 95.0% |
| `shared/outputs/sense_page.c` | 514 | 513 | 99.8% |
| `shared/outputs/sense_map.c` | 198 | 197 | 99.5% |
| `shared/outputs/sense_limit.c` | 36 | 36 | 100.0% |
| `shared/outputs/tone_page.c` | 257 | 257 | 100.0% |
| `shared/outputs/pass_page.c` | 208 | 207 | 99.5% |
| `shared/outputs/la_page.c` | 235 | 233 | 99.2% |
| `shared/outputs/la_page_run.c` | 74 | 68 | 91.9% |
| `shared/outputs/la_xfer.c` | 140 | 137 | 97.9% |
| `shared/bench/telemetry_sim.c` | 49 | 46 | 93.9% |
| `shared/bench/supply.c` | 170 | 168 | 98.8% |
| `protocols/pdmini/pdmini.c` | 296 | 292 | 98.7% |
| `protocols/pdmini/pdmini_codec.c` | 44 | 42 | 95.5% |
| `protocols/pdmini/pdmini_jobs.c` | 255 | 253 | 99.2% |
| `shared/bench/supply_link.c` | 388 | 372 | 95.9% |
| `shared/bench/prog_supply_link.c` | 100 | 100 | 100.0% |
| `shared/bench/sense_link.c` | 620 | 607 | 97.9% |
| `shared/bench/sense_link_view.c` | 268 | 264 | 98.5% |
| `shared/bench/sense_map_link.c` | 343 | 331 | 96.5% |
| `shared/bench/sense_win_link.c` | 184 | 184 | 100.0% |
| `shared/bench/sense_limit_link.c` | 201 | 201 | 100.0% |
| `shared/bench/servo_source.c` | 108 | 108 | 100.0% |
| `shared/bench/tone_link.c` | 453 | 448 | 98.9% |
| `shared/bench/status_poll.c` | 9 | 9 | 100.0% |
| `shared/bench/far_stop.c` | 21 | 21 | 100.0% |
| `shared/bench/endpoints_link.c` | 80 | 80 | 100.0% |
| `shared/bench/hitec_rx_link.c` | 57 | 57 | 100.0% |
| `shared/bench/knob.c` | 47 | 47 | 100.0% |
| `shared/bench/panel_i2c.c` | 10 | 10 | 100.0% |
| `shared/bench/log_writer.c` | 391 | 376 | 96.2% |
| `shared/bench/log_cols.c` | 54 | 54 | 100.0% |
| `shared/bench/log_node.c` | 56 | 55 | 98.2% |
| `shared/bench/log_cadence.c` | 55 | 50 | 90.9% |
| `shared/bench/perf_watch.c` | 68 | 68 | 100.0% |
| `shared/bench/pass_stats.c` | 28 | 28 | 100.0% |
| `shared/vibe/vibe_demod.c` | 544 | 532 | 97.8% |
| `shared/vibe/vibe_edge.c` | 67 | 63 | 94.0% |
| `shared/vibe/vibe_frame.c` | 93 | 90 | 96.8% |
| `shared/vibe/vibe_solve.c` | 183 | 168 | 91.8% |
| `shared/vibe/vibe_three.c` | 58 | 58 | 100.0% |
| `shared/vibe/vibe_clock.c` | 56 | 56 | 100.0% |
| `shared/vibe/vibe_peak.c` | 174 | 173 | 99.4% |
| `shared/vibe/vibe_dig.c` | 134 | 130 | 97.0% |
| `shared/ledstrip/ledstrip.c` | 50 | 50 | 100.0% |
| `shared/ledstrip/ledstrip_cap.c` | 48 | 47 | 97.9% |
| `shared/dial/dial_scene.c` | 379 | 374 | 98.7% |
| `shared/dial/dial_draw.c` | 512 | 484 | 94.5% |
| `shared/dial/dial_text.c` | 10 | 9 | 90.0% |
| `shared/dial/dial_button.c` | 90 | 90 | 100.0% |
| `shared/dial/dk518_boot.c` | 42 | 42 | 100.0% |
| `shared/dial/dk518_draw.c` | 412 | 397 | 96.4% |
| `shared/dial/nui_frame.c` | 169 | 164 | 97.0% |
| `shared/dial/nui_draw.c` | 451 | 426 | 94.5% |
| `shared/dial/nui_build.c` | 226 | 215 | 95.1% |
| `shared/ncore/ncore_latch.c` | 161 | 161 | 100.0% |
| `shared/ncore/ncore_led.c` | 40 | 40 | 100.0% |
| `shared/ncore/ncore_policy.c` | 45 | 45 | 100.0% |
| `shared/ncore/ncore_role.c` | 23 | 23 | 100.0% |
| `shared/ncore/ncore_store.c` | 47 | 46 | 97.9% |
| `shared/bench/report_lines.c` | 116 | 114 | 98.3% |
| `shared/bench/report_steps.c` | 32 | 30 | 93.8% |
| `shared/bench/imu.c` | 172 | 172 | 100.0% |
| `shared/bench/hinge.c` | 52 | 52 | 100.0% |
| `shared/bench/acc_cal.c` | 86 | 86 | 100.0% |
| `shared/sense/sense_bus.c` | 149 | 148 | 99.3% |
| `shared/sense/ina228.c` | 200 | 200 | 100.0% |
| `shared/sense/ina3221.c` | 190 | 187 | 98.4% |
| `shared/sense/as5600.c` | 78 | 78 | 100.0% |
| `shared/sense/sense_sched.c` | 402 | 402 | 100.0% |
| `shared/sense/sense_sched_cap.c` | 129 | 129 | 100.0% |
| `shared/sense/sense_i3221_cfg.c` | 12 | 12 | 100.0% |
| `shared/sense/sense_svc.c` | 206 | 206 | 100.0% |
| `shared/sense/sense_trace_feed.c` | 122 | 122 | 100.0% |
| `shared/sense/sense_trace.c` | 530 | 530 | 100.0% |
| `shared/sense/sense_txq.c` | 102 | 102 | 100.0% |
| `shared/sense/tmp1075.c` | 29 | 29 | 100.0% |
| `shared/sense/adxl345.c` | 59 | 59 | 100.0% |
| `shared/sense/qmi8658.c` | 128 | 128 | 100.0% |
| `shared/sense/tca9554.c` | 25 | 25 | 100.0% |
| `protocols/phase_tap/tone.c` | 372 | 372 | 100.0% |
| `protocols/phase_tap/edge_ring.c` | 43 | 43 | 100.0% |
| `protocols/phase_tap/tone_svc.c` | 109 | 109 | 100.0% |
| `protocols/passthru/pass_decode.c` | 96 | 96 | 100.0% |
| `protocols/passthru/pass_ring.c` | 33 | 33 | 100.0% |
| `protocols/la/la_cfg.c` | 237 | 237 | 100.0% |
| `protocols/la/la_uart.c` | 48 | 48 | 100.0% |
| `protocols/la/la_trig.c` | 85 | 84 | 98.8% |
| `protocols/la/la_run.c` | 399 | 386 | 96.7% |
| `protocols/la/la_con.c` | 355 | 333 | 93.8% |
| `shared/fwupdate/fw_sha256.c` | 83 | 83 | 100.0% |
| `shared/fwupdate/fw_version.c` | 73 | 73 | 100.0% |
| `shared/fwupdate/fw_image.c` | 105 | 104 | 99.0% |
| `shared/fwupdate/fw_upload.c` | 74 | 74 | 100.0% |
| `shared/fwupdate/fw_release.c` | 439 | 439 | 100.0% |
| `shared/fwupdate/fw_install.c` | 76 | 76 | 100.0% |
| `shared/fwupdate/fw_carrier.c` | 22 | 22 | 100.0% |
| `shared/fwupdate/fw_boot.c` | 53 | 53 | 100.0% |
| `shared/fwupdate/fw_run.c` | 85 | 85 | 100.0% |
| `shared/fwupdate/fw_trial.c` | 29 | 29 | 100.0% |
| `shared/fwupdate/fw_c6.c` | 250 | 250 | 100.0% |
| `shared/fwupdate/fw_slots.c` | 47 | 47 | 100.0% |
| `shared/fwupdate/fw_sig.c` | 39 | 39 | 100.0% |
| `shared/fwupdate/fw_sign.c` | 66 | 63 | 95.5% |
| `shared/devupd/devupd.c` | 283 | 271 | 95.8% |
| `shared/devupd/devupd_client.c` | 90 | 81 | 90.0% |
| `shared/devupd/devimg.c` | 149 | 146 | 98.0% |
| `shared/devupd/devimg_roles.c` | 13 | 13 | 100.0% |
| `shared/prnfiles/prn_bundle.c` | 193 | 190 | 98.5% |
| `shared/prnfiles/prn_bundle_apply.c` | 116 | 114 | 98.3% |
| `shared/webaccess/wa_session.c` | 432 | 430 | 99.5% |
| `shared/webaccess/wa_fetch.c` | 541 | 526 | 97.2% |
| `shared/webaccess/wa_text.c` | 343 | 341 | 99.4% |
| `shared/webaccess/wa_walk.c` | 96 | 91 | 94.8% |
| `shared/webaccess/wa_send.c` | 102 | 102 | 100.0% |
| `shared/webaccess/wa_zip.c` | 432 | 420 | 97.2% |
| `shared/webaccess/wa_page.c` | 120 | 118 | 98.3% |
| `shared/webaccess/wa_mdns.c` | 119 | 118 | 99.2% |
| `shared/webaccess/wa_guard.c` | 70 | 70 | 100.0% |
| `shared/webaccess/wa_api.c` | 445 | 439 | 98.7% |
| `shared/webaccess/wa_api_write.c` | 232 | 230 | 99.1% |
| `shared/webaccess/wa_app.c` | 111 | 111 | 100.0% |
| `shared/la_sr/la_sr.c` | 262 | 259 | 98.8% |
| `shared/la_sr/la_sr_cap.c` | 143 | 138 | 96.5% |
| `shared/la_sr/la_save.c` | 172 | 167 | 97.1% |
| `shared/la_sr/la_get.c` | 96 | 92 | 95.8% |
| `shared/clock/wall_clock.c` | 101 | 100 | 99.0% |
| `shared/scanner/scan_line.c` | 113 | 113 | 100.0% |
| `shared/scanner/gm861.c` | 319 | 319 | 100.0% |
| `shared/scanner/scan_port.c` | 112 | 111 | 99.1% |
| **total** | **152038** | **148429** | **97.6%** |

_Generated by `tools/coverage.py`; CI fails on drift on `main` and warns on a pull request._
<!-- coverage:end -->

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

### An unbound output slot is invisible from the panel

The IOmcu leaves a slot the silicon cannot serve unbound: a reserved pin, a pin the package
does not have, a PWM (pulse-width modulation) compare register another bound pin already
holds, or no free PIO (programmable input/output) block. The OUTPUTS page reads back what
was asked for and carries no register saying whether a slot is bound, so the outputs screen
draws an unbound slot exactly as it draws a driving one and the refusal reaches the operator
as a lead that does not move.

**Next evidence or work:** a bound bit per slot on the OUTPUTS page, and the outputs screen drawing the difference.

### IOmcu board file

The build uses `pimoroni_pico_plus2_rp2350` (RP2350B, 16MB flash); the bring-up module is a
Waveshare RP2350-CAN (RP2350A, 4MB flash).

**Next evidence or work:** a board header for the module, or a `-DPICO_BOARD` in CI. The IO board carries two RP2354B
(the RP2350B die with 2MB of flash in the package), a main and a measurement IOmcu (owner,
2026-09-30); the draft pin map uses 44 and 32 of their 48 GPIO (general-purpose
input/output) each ([Pins](hardware/docs/Pins.md)). The tree builds one IOmcu image; the
measurement IOmcu's image is not written. With 2MB, `firmware/iomcu/partitions.json` needs a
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

### Bus servo outputs: S.BUS frames only

Step 5 of the servo tester (#223): Feetech SCS/STS and Dynamixel 2.0 serial
servos, S.BUS and S.BUS2 output, and JETI EX Bus channel output, each from its
published specification. The S.BUS frame encoder is built and host-tested
(`protocols/sbus`); no pin driver sends its bytes and no output uses it. The
rest is not started. A "ditec" bus servo on the owner's list is unconfirmed,
possibly Hitec; a Hitec bus is taken up only if one is specified. S.BUS2
telemetry slots and configuration over EX Bus stay not planned.

**Next evidence or work:** the specifications, a servo of each, and a decision on the order.

### Measurement front end

Round 1 of [the component research](hardware/docs/Research.md) ran from 2026-09-28 to
2026-09-30 and selected 49 parts. The motor monitor is the INA228 and the servo supply three
TPS55285, which the owner keeps although round 1 refutes one at 4.0A continuous from the
pack floor (owner, 2026-09-30). The 20 output ports take a channel each of 7 INA3221. Round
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

`stack_check.py --iomcu` measures 1568 bytes for the deepest chain and 528 for one interrupt
on the 4096-byte stack, 1744 bytes above the 256-byte margin. The figures are those of the
image CI builds with arm-none-eabi-gcc 14.2.1, and `stack_check.py --iomcu --check-doc`
holds them. The depth is a lower bound: 352 calls through a register are not followed. The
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
Wi-Fi](docs/Screens.md#wi-fi)); no page shows the bench's numbers or takes a control. The
server's task runs on core 0 beside the UI (user interface) loop; the internal RAM free at
run time and the frame time during a page's request are not measured
([Performance](docs/Performance.md#internal-ram)). The safety line is a heartbeat, and a
remote client cannot hold one: a browser that stops answering is indistinguishable from one
whose user is idle.

**Next evidence or work:** a read-only client (numbers, plots and logs out; ARM, throttle and STOP stay at the panel),
and before any code, a written answer to how a remote session proves it is still present.

### No ESC reports its kV

The ESC screen shows the rated kV, what the motor turns per volt, and the ratio of the two
as EFF, an estimate documented as such in [Screens](docs/Screens.md). The rated value is
read from the connected ESC when it reports one and from `SET_MOTOR_KV` when it does not;
nothing calls `motor_screen_set_esc_kv()` yet, so it is whatever the operator entered, and
zero draws the field empty.

**Next evidence or work:** an ESC parameter set on the link. The OpenYGE cache is built and unconnected; BLHeli_32's
parameters are not published.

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

The tables, the fonts and the fit check are built and tested on the host, and the 436 German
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
- The motor monitor is the INA228 (owner, 2026-09-30). The latest recorded stock check is
  2026-09-01: JLCPCB held 29 with a presale count of -477, and Digi-Key held 0. The INA238 takes the same footprint, and DEVICE_ID (register
  0x3F: 0x2281 or 0x2381) says which is fitted.
- The monostable window is 150ms.
- The panel's DSI (Display Serial Interface) host scans the frame buffers
  out of PSRAM by DMA (direct memory access), about 74MB/s at 60Hz, with
  no bounce buffer, and its interrupt runs during a main-flash operation
  (`CONFIG_LCD_DSI_ISR_CACHE_SAFE`). An underrun is logged by ESP-IDF's DPI
  (Display Pixel Interface) driver and not recovered. Whether a settings
  save or a second core's PSRAM traffic causes one is not measured.
- The link is CAN only. There is no RS485 transceiver, direction circuit or
  turnaround in the design.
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
(the programming protocol of KST and Chaservo servos). Nearly every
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
| 3. Measured numbers: ESC telemetry or bidirectional DShot, and the current sensor | extended DShot telemetry fills `bench_state` with the ESC's own voltage, current, power, speed and temperature; on one AM32 2.21 ESC on a tester's bench the voltage read correct and the current read 72A at idle, which looks like an ESC with no current sensor (#172). The bench's own current sensor is selected and not fitted. OpenYGE is pursued in a separate repository |
| 4. Recording: the logger, and the viewer reads what the bench wrote | done |
| 5. Outputs: the control page from the panel, then PWM, then the sum-signal protocols | drivers built and host-tested; no timing seen on an instrument. SETUP > OUTPUTS configures a slot |
| 6. Receiver buses, one decoder at a time | S.BUS, SUMD, CRSF, EX Bus and PPM received and decoded; S.BUS, SUMD and PPM read from receivers on a bench |
| 7. Programming: ESCs with BLHeli_S and AM32 firmware, Hitec D-series servos | ESCs: AM32, Bluejay, BLHeli_S and ESCape32 settings are read and written over the signal wire ([ESC signal wire](docs/EscWire.md)); SimonK is not supported. Hitec servos: read, write, servo files, backups and RESTORE on SERVO > PROGRAM ([Servo programmer for Hitec servos](docs/HitecProgrammer.md)) |

The next step is to measure output signals with an instrument. Host tests
exercise the protocol timing, but a moving servo alone does not verify the
frame period. The procedures and equipment are described in
[`testbench/`](testbench/README.md); the measurement bench is being assembled.
The following hardware task is the monostable specified in
[Safety](docs/Safety.md), which is not fitted on any board.
