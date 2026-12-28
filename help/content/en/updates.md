---
screen: UPDATES
title: Updates
order: 64
---

# Updates

UPDATES leads through the firmware updates in six steps: PANEL, IOMCU, C6 RADIO, DIAL, POWER NODE and BALANCE NODE. Only the current step has a control. CHECK FOR UPDATES asks GitHub for newer panel firmware. Open UPDATES from [Setup](setup.md). The [startup reminder](upd_remind.md) performs the same check once per panel start. The ESP32-S3 panel is limited to the 0.22 release line; ESP32-P4 accepts newer lines. See [The release line](#the-release-line).

![UPDATES: the last card](view:updates)

The step list on the left shows each step's number, name, the version its target runs and its tag. The card on the right shows the current step: its versions, what its update does, why it waits and how its last attempt ended.

| Control | What it does |
|---|---|
| CHECK FOR UPDATES | asks GitHub once; the same key reads CANCEL while the check runs; grey while an update of the IOmcu, the C6 radio or a wireless device runs |
| the current step's control | on the card; a 2s hold starts the step's update, see [The steps](#the-steps); grey while something blocks it, and a press shows the reason on the alert band |
| SKIP THIS STEP | on the card; a tap passes the step until the panel restarts, and the next step becomes current |
| SHOW SKIPPED STEPS | on the last card while a step is skipped; brings the skipped steps back |
| CANCEL UPDATE | in the footer's middle while a device's transfer runs; ends it before its last byte, grey once the device installs |
| OPTIONS | in the footer's right; opens the list of Reminder at start, Releases and Single updates, see [Settings](#settings); grey while a check, a download or an update runs |

Updates and reinstalls outside the order are on the page SINGLE UPDATES, see [Single updates](#single-updates).

## The steps

![Step 2: the IOmcu](view:updates-step-iomcu)

| Step | Current while | Control |
|---|---|---|
| 1 PANEL | a check found a newer release | HOLD 2s TO DOWNLOAD & INSTALL, see [The download](#the-download) |
| 2 IOMCU | the IOmcu runs another build than the one this panel includes | HOLD 2s TO UPDATE THE IOMCU, see [The IOmcu](#the-iomcu) |
| 3 C6 RADIO | the C6 reports another version or another build than the release's C6 image; the panel restarts after this step | HOLD 2s TO UPDATE THE C6 RADIO, see [The C6 radio](#the-c6-radio) |
| 4 DIAL | the connected Dial runs another version | HOLD 2s TO UPDATE THE DIAL, see [The Dial](#the-dial) |
| 5 POWER NODE | the connected power node runs another version | HOLD 2s TO UPDATE THE POWER NODE, see [The sensor nodes](#the-sensor-nodes) |
| 6 BALANCE NODE | the connected balance node runs another version | HOLD 2s TO UPDATE THE BALANCE NODE |

The panel image carries the IOmcu images; the C6 radio's and the devices' images are the release's files, fetched by their step's hold (see [Device images](#device-images)). A newer panel release brings newer ones, so PANEL comes first. A newer release found while a later step is current makes PANEL current again. A check that found nothing newer or failed never blocks, nor does a failed or stopped download or a failed install: CHECK FOR UPDATES is the way back. After a failed install the card shows `The installation failed, the panel keeps its firmware: try again.` and `CHECK FOR UPDATES offers the release again.` A check never takes the card from a running update: a device's request to accept and CANCEL UPDATE stay.

| Tag | Meaning |
|---|---|
| `NEXT` | the current step |
| `CURRENT` | runs the included or newest version |
| `LATER` | waits for the current step |
| `UPDATING`, `CHECKING` | its update runs, or a short wait; the card says which |
| `FAILED` | its last attempt since the panel's start failed; the card shows the reason, the hold is the retry |
| `SKIPPED` | SKIP THIS STEP was tapped since the panel's start |
| `NOT CHECKED` | PANEL: no check since the start |
| `NO LINK`, `NOT CONNECTED`, `NOT BOUND` | no IOmcu answers; a bound device is not connected; no device of the kind is bound |
| `OFF` | a bound device is switched OFF on WIRELESS; its step never waits, and the last card lists it |
| `NO BLUETOOTH` | a bound device is ON, and Bluetooth LE cannot link it (no link to the C6, or no sync); its step never waits, and the last card lists it |
| `NO FIRMWARE`, `BAD FIRMWARE`, `CHECK FAILED`, `USB ONLY`, `NO ANSWER`, `NO INTERNAL RAM`, `NOT REPORTED` | nothing to update here; the card of the last step lists these steps |

![A step held while ARMED](view:updates-held)

ARMED, the supply output or PROG 5V on, an open log run, Wi-Fi on, a board drawing being fetched or a programmer that holds a port hold the step: the control is grey and the card names the reason. A hold in progress ends without starting anything when its step changes under the finger.

![The Dial asks for its press](view:updates-step-dial-ask)
![The Dial takes the image: 42%](view:updates-wiz-dev-send)

While a device's transfer runs, the control shows its phase, for example `PRESS THE DIAL TO ACCEPT: 27s`, and CANCEL UPDATE stands in the footer.

After the panel's install and after the C6 radio's update the panel restarts, and the update run goes on: UPDATES opens by itself once per start on the menu, with the bench SAFE, the supply output and PROG 5V off, Wi-Fi off and no install under way. Until then the alert band names what it waits for, for example `Update run: UPDATES opens once SAFE with every supply off.` The check at start does not run during a run. Tap the home tag on UPDATES to end the run. The run also ends when the final step completes. If no steps remain at start-up, the run ends without opening UPDATES. Each run opens UPDATES automatically at most twice.

After a restart during an update run, the current step waits for its IOmcu or device to connect. Tap SKIP THIS STEP to continue without it.

![The Dial's step waiting after a restart](view:updates-step-waiting)

With no step left the card names the steps not connected, not updatable here and skipped under one of three headings: `All firmware is current.` when a check found nothing newer and every other step reads `CURRENT` or `NOT BOUND`; `Not checked for a panel release: tap CHECK FOR UPDATES.` when PANEL reads `NOT CHECKED` or `FAILED` and the rest is current; `No step is open.` when a step was skipped or has no update here.

![The last card with the Dial skipped](view:updates-done)

## The servo node and the angle node

UPDATES does not update the servo node or the angle node. Each node that is bound has a row under the six steps that says how it is updated: by USB (Universal Serial Bus), with the [web flasher](https://subtilitas.github.io/rcbench/flash/). The update of the servo node over Bluetooth LE is not offered. A node is bound once [Setup](setup.md) > WIRELESS keeps its address, with its switch ON or OFF; a node that is not bound has no row.

The row shows the node's name, `SERVO NODE`, `SERVO NODE(9x)` once the node's INFO names that board, or `ANGLE NODE`, the version the node reported as `MAJOR.MINOR.PATCH` while it is linked and has sent its status, else `-`, the tag `BY USB` at the right and under the name the address `Web flasher: subtilitas.github.io/rcbench/flash/`. The row is information: it takes no press and has no control, and it is no step, so it never becomes current and blocks nothing. With one bound node the rows stand 50px apart, with two 44px; with none the six rows keep 56px.

![UPDATES with a servo node(9x) and an angle node bound](view:updates-usb)

## Settings

![UPDATES' OPTIONS list](view:updates-settings)

| Row | Values | What it does |
|---|---|---|
| Reminder at start | OFF, ON; ON by default | switches the check at start and its reminder |
| Releases | STABLE, TESTING; STABLE by default | sets which releases a check reads, see [The check](#the-check); a change hides the last result, and a release found on the other setting is not offered |
| Single updates | - | closes the list and opens SINGLE UPDATES, see [Single updates](#single-updates); with a change not saved it asks first |

A change applies at once. SAVE in the list's strip keeps it, as on [Setup](setup.md#keeping-the-values). The home tag closes the list; with a change not saved it asks first.

## What the check needs

The card shows the running version and saved home network. Checking and downloading require:

- A home network saved on [Wi-Fi](wifi.md#choosing-a-home-network). Without one, the card shows `No home network saved: tap CHOOSE HOME NETWORK on WI-FI.`, and the last card holds the button `SAVE A NETWORK: OPEN WI-FI`. Open WI-FI to save a network, then use its home tag to return. CHECK FOR UPDATES remains grey until a network is saved.
- A SAFE bench, the supply output and PROG 5V off and no open log run. Otherwise the button is grey and the card shows `Wi-Fi requires SAFE, the supply output off,`.
- No IOmcu update or panel installation in progress.

The download also needs no board drawing being fetched or kept.

## The check

![A check under way](view:updates-checking)

An odd minor number is a testing release, published on GitHub as a pre-release (0.21.x). An even minor number is a stable release (0.22.x). A release candidate, such as 0.24.0-rc1, is a testing release whatever its minor number: STABLE never offers one, TESTING offers it when it is the highest release.

The panel joins the home network, sends an HTTPS (HTTP over Transport Layer Security) request and reads the release tag from the response, then switches the radio off. Joining, obtaining an address and making the request share a 30s deadline. The card shows the current step and seconds remaining.

| RELEASES | Request | What is read |
|---|---|---|
| STABLE | `GET https://github.com/subtilitas/rcbench/releases/latest` | the tag from the `Location` header of the answer; GitHub's latest release is never a pre-release; when it is past the release line and newer than the running build, the TESTING request follows once |
| TESTING | `GET https://api.github.com/repos/subtilitas/rcbench/releases?per_page=5` | `tag_name` of each of the 5 newest releases by date, testing or stable, from the JSON (JavaScript Object Notation) answer; the highest version among those that are no draft is taken, whatever their order; read in pieces of 4096 bytes, 1,310,720 bytes at most, and not stored; a release whose tag this build does not read is passed over; one out of the JSON form refuses the whole answer |

On both settings a release is offered only when it is of the panel's release line and newer than the running build. The ESP32-P4 panel's line holds every release, see [The release line](#the-release-line).

![A newer release](view:updates-newer)
![Up to date](view:updates-current)
![A testing release found with TESTING](view:updates-testing)

| Card | Meaning |
|---|---|
| `Version 0.24.2 is available.` | the newest release is newer than the running build; PANEL's step becomes current with the hold |
| `Up to date. Panel version: 0.24.1.` | the newest release is the running version or older |
| `No newer release for the ESP32-S3 panel. Panel version: 0.22.0.` | a panel held to the 0.22 line only: the newest release is newer than the running build and past the release line; it is not offered, and the reminder at start does not open for it |
| `Not connected: the password is wrong. Type it again.`, `Not connected: the network was not found. Move closer to the router.`, `Not connected: the router gave no address in 15s. Restart the router.`, `The home network was lost. Move closer to the router, connect again.` | the join failed, as on [Wi-Fi](wifi.md#joining-the-home-network) |
| `No answer within 30s. Check the internet connection, try again.` | the 30s ran out |
| `No connection to GitHub. Check the internet connection, try again.` | the name lookup, the connection or the certificate check failed |
| `GitHub refused the request (HTTP 404): try again later.` | an answer other than a redirect, or with TESTING other than 200 |
| `GitHub's request limit is reached: HTTP 403.` | TESTING: GitHub answered 403 or 429; it takes 60 API requests an hour per address without an account |
| `This firmware is no release, so no update is offered: load a release by hand.` | the running build's version does not parse; nothing is offered |
| `GitHub sent an answer the panel cannot use: try again later.` | the `Location`, or with TESTING the answer, is missing or out of form; a second line says which |
| `Wi-Fi switched off: bench ARMED.` and the like | ARMED, the supply output, a log run or STOP ended the check |
| `Stopped: ...` | WI-FI, the IOmcu's update or CANCEL ended the check; `Stopped, the WI-FI screen uses Wi-Fi: tap WI-FI OFF there.` clears once WI-FI's session has ended and the radio is off |

![A check that found no answer](view:updates-failed)

A valid tag is `v` followed by MAJOR.MINOR.PATCH, and optionally `-rc` and N from 1 to 255 without a leading zero. Each component contains only digits, from 0 to 65535, with at most 5 digits and no leading zero. Versions are compared by MAJOR, then MINOR, then PATCH; with those equal, a release candidate is older than its final release, and rc1 older than rc2.

## The release line

0.22 is the last release for the ESP32-S3 panel. Later releases are for the 7-inch ESP32-P4 display board from Waveshare.

The ESP32-P4 panel's line holds every release: a check offers any release newer than the running build, on both settings.

| GitHub names | ESP32-P4 panel on 0.23.0 |
|---|---|
| `v0.24.0`, `v1.0.0` | offered |
| `v0.23.0` | up to date |
| `v0.22.1` | up to date; an older release is never offered |

The ESP32-S3 panel accepts only 0.22.x. The first footer lines state this restriction:

| GitHub names | Panel on 0.22.0 |
|---|---|
| `v0.22.1` | offered |
| `v0.22.0` | up to date; an older release is never offered |
| `v0.23.0`, `v0.24.0`, `v1.0.0` | `No newer release for the ESP32-S3 panel.` |
| on STABLE, a tag out of form, such as `v0.22.1-beta1` | `GitHub sent an answer the panel cannot use: try again later.` |

With TESTING, if the highest version among the 5 newest releases is beyond the panel's line, the highest compatible version in that list is offered instead, provided it is newer than the running build. With STABLE, if GitHub's latest release is beyond the line and newer than the running build, the panel requests that same 5-release list once and looks for a newer 0.22.x. If the request fails, it keeps the result from the initial check.

## The download

The 2s hold is the one confirmation: no question follows. The panel joins the home network within 30s and fetches `SHA256SUMS`, `rcbench-panel-p4-vX.Y.Z.bin` and its signature `rcbench-panel-p4-vX.Y.Z.bin.sig` of the release over HTTPS. It follows at most 3 redirects, only to `github.com`, `release-assets.githubusercontent.com` and `objects.githubusercontent.com`.

1. `SHA256SUMS` must be no larger than 4096 bytes and contain exactly one line for the image.
2. The image must announce its size. Missing size, 0 bytes or more than 8,126,464 bytes is refused. The image is held in PSRAM (pseudo-static random-access memory).
3. Its SHA-256 (Secure Hash Algorithm, 256 bits) must match the `SHA256SUMS` entry.
4. It must pass every uploaded-image check and identify itself as the release version.

Only after these checks does the [panel updater](update.md) write the image, as with INSTALL. Flash is untouched before then.

![The download](view:panel-download)

CANCEL ends the download. STOP, ARMED, supply output, an open log run or a board drawing being fetched also cancels it, as does the 180s deadline measured from the hold. The running build is kept. CLOSE returns to UPDATES, or to the menu if the download began from the reminder.

![A download that stopped](view:panel-download-failed)

## Single updates

![SINGLE UPDATES](view:updates-single)

SINGLE UPDATES starts one update or reinstall at a time: the IOmcu's, the C6 radio's or a wireless device's. Open it from the row Single updates in OPTIONS. It covers UPDATES; every start is a 2s hold.

| Control | What it does |
|---|---|
| HOLD 2s TO UPDATE THE IOMCU | starts the [IOmcu update](coproc_update.md) from the image this panel carries, also after its offer was declined, see [The IOmcu](#the-iomcu) |
| HOLD 2s TO UPDATE THE C6 RADIO | fetches the C6 radio's image of the release and sends it to the board's ESP32-C6, see [The C6 radio](#the-c6-radio) |
| HOLD 2s TO REINSTALL THE C6 RADIO | the same, while the C6 reports the release's version and build |
| WIRELESS DEVICE FIRMWARE | opens the page of the Dial's and the sensor nodes' firmware rows, see [Wireless devices](#wireless-devices); while an update runs it reads that row's label |
| BACK | in the footer's right; closes the page |

One finger at a time: a second finger on another control starts nothing. The home tag closes the devices' page first, then SINGLE UPDATES, then leaves UPDATES. Leaving UPDATES closes the page, and a hold under way starts nothing. A check that starts while the page shows closes nothing.

## The IOmcu

![Another build on the IOmcu](view:updates-coproc)

In the left column of SINGLE UPDATES, the page shows the running IOmcu version (`Running: 0.24.0`) and bundled image version (`Included: 0.24.1`). HOLD 2s TO UPDATE THE IOMCU starts the same update and progress screen as step 2 on UPDATES. The screen returns to UPDATES when the update ends or the START request expires.

The hold has the same requirements as step 2: an IOmcu running a different build, a SAFE bench, supply output and PROG 5V off, Wi-Fi fully off and no panel installation. Otherwise it is grey. The line above it shows the first applicable reason, and a tap or a hold on the grey button shows the same line on the alert band:

| Line | Condition |
|---|---|
| `This panel has no IOmcu firmware: install a panel release.` | the panel was built without the IOmcu's image |
| `Waiting for the IOmcu update to finish.` | an update runs, or its START is not taken yet |
| `No IOmcu answers: check the CAN cable.` | no link; `Running: not known` |
| `Waiting for the IOmcu's build check.` | an IOmcu answers; its build was not compared yet |
| `Checking the IOmcu's build.` | the SHA-256 comparison runs |
| `The version was not checked. The panel tries again when the IOmcu is back.` | the comparison ended without an answer |
| `No update over CAN. Install firmware once via USB.` | the IOmcu has no update pages or no partition table |
| `This panel has no IOmcu firmware for this board: install a panel release.` | the IOmcu reports a board this panel build carries no image for; no update is offered |
| `IOmcu runs the build included on this panel.` | nothing to send |
| `The update requires SAFE and the supply output off.` | ARMED, an arm waiting, or the supply output or PROG 5V on |
| `Waiting for the panel's Wi-Fi to switch off.` | a check, a download or [Wi-Fi](wifi.md) has the radio on |
| `Waiting: panel firmware installation is running.` | a panel install is under way |

With the hold live the line reads `Outputs stay off. ARMED is blocked until the update ends.`, or `The firmware on this panel is older.` in the warning colour for an older image.

## The C6 radio

![The C6 as shipped: no version reported](view:updates-c6)

Under the heading, SINGLE UPDATES shows the board's ESP32-C6, which carries Wi-Fi and Bluetooth: `C6 radio: not reported. Release: 2.13.0b1.` The first version is the one the C6 named at the first start of its link since the panel started; the shipped C6 names none. `b1` is the rcbench build of the release's C6 image: the C6 shows it only when it runs that image. A C6 on the same esp_hosted version from an earlier release reads `C6 radio: 2.13.0.` and is offered the update. HOLD 2s TO UPDATE THE C6 RADIO fetches the release's image first ([Device images](#device-images)) and sends it over the board's SDIO (Secure Digital input/output) link; the button then reads `C6 UPDATE 37%`.

The hold is live with the bench SAFE, no arm waiting, the supply output and PROG 5V off, no open log run, no board drawing being fetched, no other update running, no servo or ESC programmer holding a port, and Wi-Fi off. On a C6 that reports the release's version and build it reads HOLD 2s TO REINSTALL THE C6 RADIO. A tap on the grey hold shows the reason on the alert band, for example `The C6 update waits until Wi-Fi is off: wait, or tap WI-FI OFF on WI-FI.`

While the update runs, ARM, the supply's OUTPUT ON, PROG 5V ON and a programmer's start are refused, and Wi-Fi stays off. It ends with one alert:

| Alert | Meaning |
|---|---|
| `C6 radio updated to 2.13.0. The panel restarts.` | done; the panel restarts 3s later |
| `C6 radio updated to 2.13.0. The panel restarts once SAFE with all outputs off.` | done; the restart waits until the bench is SAFE, the supply output and PROG 5V are off and no programmer holds a port |
| `The C6 radio takes no update over SDIO. Flash it over header H4.` | the C6's firmware refused the update; the old firmware runs |
| `The C6 radio does not answer, so Wi-Fi is off. Restart the panel.` | the link to the C6 failed |
| `C6 update stopped: no response. Previous firmware is running.` | a step went unanswered; `a write failed, try again`, `arrived damaged, try again` and `it did not start, try again` read the same way |

After every end but the first, the C6 keeps the firmware it ran and Wi-Fi works as before (after a failed link only once the panel restarts).

When the link to the C6 fails before Wi-Fi first ran, for example at Bluetooth's start, the panel restarts once with Bluetooth off. The alert reads `C6 radio failed at start. The panel restarts with Bluetooth off.`; the restart waits for SAFE with the supply output and PROG 5V off, and until no update, programmer session, log run, card write, settings backup or print runs. After it, Wi-Fi works, the row shows `Bluetooth is off, the C6 did not start: restart the panel.` under the versions, and HOLD 2s TO UPDATE THE C6 RADIO installs the release's image. A second failure in that start holds the C6 until the panel restarts. The next restart starts Bluetooth again.

`C6 radio: NOT ENOUGH INTERNAL RAM.` on the row, `NO INTERNAL RAM` on step 3 and `Wi-Fi could not start, too little memory is free. Restart the panel.` on WI-FI mean the panel had too little internal RAM to start the link to the C6, not that the C6 failed. Restart the panel; if it stays, send the console log from power-up ([The ESP32-C6 radio: Failures](https://github.com/subtilitas/rcbench/wiki/C6#failures)). The flash over header H4 with a USB-UART adapter is in [The ESP32-C6 radio](https://github.com/subtilitas/rcbench/wiki/C6#recovery-over-header-h4).

## Wireless devices

![The WIRELESS DEVICES entry while the Dial asks for its press](view:updates-dial)

The WIRELESS DEVICES entry on SINGLE UPDATES counts the devices that reported a version and those offered another version: `Connected: 1 of 3. Another version: 0.` WIRELESS DEVICE FIRMWARE opens the page over SINGLE UPDATES. BACK and the home tag close it and show SINGLE UPDATES again.

![The wireless devices' page](view:updates-devices)

| Control | What it does |
|---|---|
| HOLD 2s TO UPDATE THE DIAL | fetches the release's image for the linked Dial's board, the M5Stack Dial's or the Guition K518's, and sends it to the Dial over Bluetooth LE, see [The Dial](#the-dial) |
| HOLD 2s TO REINSTALL THE DIAL FIRMWARE | the same, while the Dial reports the release's version |
| HOLD 2s TO UPDATE THE POWER NODE | sends the power node's image to the bound power node, see [The sensor nodes](#the-sensor-nodes) |
| HOLD 2s TO REINSTALL THE POWER NODE | the same, while the node reports the release's version |
| HOLD 2s TO UPDATE THE BALANCE NODE | sends the balance node's image to the bound balance node |
| HOLD 2s TO REINSTALL THE BALANCE NODE | the same, while the node reports the release's version |
| HOLD 2s TO UPDATE FROM THE SD CARD | on any row above, after a failed download or without a home network: reads the image from the SD card, see [Device images](#device-images) |
| HOLD 2s TO FETCH PRINTER FILES | fetches the label printer files of the release the panel runs and writes them to the SD card |
| CANCEL UPDATE | in the footer's middle while an update runs, a plain tap: ends the update before its last byte, and the device keeps its firmware; from then on the device installs and the key is grey |
| BACK | closes the page: SINGLE UPDATES shows again |

One update runs at a time; while one runs, the other holds are grey.

## The Dial

The DIAL FIRMWARE row shows the linked Dial's version and the version of the release the panel runs: `Dial: 0.24.0. Release: 0.24.1.` The hold needs the bench SAFE, a linked Dial and no other update running. A tap on the grey hold shows the reason on the alert band, for example `Connect the device on WIRELESS first.`

1. The hold ends the Dial's knob link; the button reads `DIAL UPDATE: CONNECTING`.
2. The Dial shows the update's versions and asks for a press of its screen button for 30s; the button reads `PRESS THE DIAL TO ACCEPT: 27s`. The Guition K518 has no button: a tap on its glass accepts, and the button reads `TAP THE DIAL TO ACCEPT: 27s`. A press accepts, a 1s hold on the Dial refuses, no press refuses. Nothing is erased before the answer.
3. The Dial writes the image; the button reads `DIAL UPDATE 37%`.
4. The Dial checks the image's SHA-256 (Secure Hash Algorithm, 256 bits), installs it and restarts. The band reads, in green for 30s, `Dial updated to 0.24.1. It connects again by itself.`

Any other end reads `Dial update stopped: <reason>. Previous firmware is running.`, for example `not accepted in 30s, try again` or `arrived damaged, try again`; the Dial keeps the firmware it ran.

A Guition K518 on a release before 0.24.1-rc8 reads no tap, so it accepts no update: flash it once over USB. Below 0.24.1 its row says so, `K518: 0.24.0. Flash it over USB once.`, and takes no hold. The K518 reports 0.24.1-rc3 to 0.24.1-rc7 as 0.24.1, the same as a later rc: the panel offers the update, and after 30s it ends as `not accepted in 30s, try again`.

When the link drops after the last byte, the Dial may be installing: the panel waits up to 60s for its version and reports what it finds, or `Dial did not report after its update. Check its version on UPDATES.` While the update runs, ARM is refused with `Cannot switch to ARMED: a wireless device is being updated. Wait for its end.` and the C6 radio's update waits. The supply's OUTPUT ON, PROG 5V ON and a programmer's start are refused with an alert that names the update, for example `Supply stays off: the Dial update is running. Wait for its end.` The knob does not drive the panel until its link connects again; that gap is no loss error.

The image carries no signature: the Dial accepts any Dial image a nearby device sends once its screen button is pressed or its glass tapped. It refuses another device's image before writing anything. A new image that restarts before its first connection goes back to the one before it; a Dial last flashed over USB before this firmware has no such rollback until it is flashed once over USB.

## The sensor nodes

![The power node asks for its BOOT key](view:updates-node)

The POWER NODE FIRMWARE and BALANCE NODE FIRMWARE rows show the node's version, from its STATUS packet on the current link, and the version of the release the panel runs: `Node: 0.23.18. Release: 0.24.1-rc8.` A node from before 0.24.1-rc8 names no `-rcN`: on a release candidate it reads as the final release, and a panel on that final release does not count its update. The hold needs the bench SAFE, the node bound and linked with its version read, and no other update running.

1. The hold ends the node's own link; WIRELESS shows the node OFF until the update ends. The button reads `POWER NODE UPDATE: CONNECTING`.
2. The node waits 30s for its BOOT key held 1s; the button reads `HOLD BOOT 1s ON THE NODE: 27s` and the band `Hold the node's BOOT key 1s within 30s to accept the update.` No hold refuses. Nothing is erased before the hold.
3. The node writes the image; the button reads `POWER NODE UPDATE 37%`.
4. The node checks the image, installs it and restarts. The band reads, in green for 30s, `Power node updated to 0.24.1-rc8. It connects again by itself.` The node's link connects again from SETUP's values, and the row reads the new version from the node's first STATUS packet.

The power node's row sends the image of the board the node names in its INFO: `rcbench-node-pwr-<version>.bin` to an ESP32-C6-Zero, `rcbench-node-display-<version>.bin` to the ES3C28P display node, `rcbench-node-ws185-<version>.bin` to the round node on the Waveshare ESP32-S3-Touch-LCD-1.85 and `rcbench-node-ws169-<version>.bin` to the 1.69 node on the Waveshare ESP32-S3-Touch-LCD-1.69. For the display node the row reads DISPLAY NODE FIRMWARE, the hold HOLD 2s TO UPDATE THE DISPLAY NODE, the step DISPLAY NODE; its BOOT key is IO0. An image that does not fit the node's board ends before the first byte with `Display node update stopped: image for another board. Previous firmware is running.` For the round node the row reads 1.85 NODE FIRMWARE, the step 1.85 NODE, for the 1.69 node 1.69 NODE FIRMWARE, the step 1.69 NODE. 1.69 node: the cell of the printed case, type 702030 (380mAh), stays in the node and charges over the USB-C socket, with 350mA at most, estimated from three boards. A board the release has no image for, such as the discontinued C6-1.47 node, reads NO FIRMWARE.

A power node's readings and a balance node's reports stop from the hold until the node is back. That gap is no loss: the band shows no `POWER NODE LOST: SWITCH IT ON, OR MOVE IT CLOSER`. Any other end reads `Balance node update stopped: <reason>. Previous firmware is running.` with the Dial's reasons, and the node keeps the firmware it ran. A node refuses the other role's image before writing anything. As under the Dial's update, the supply's OUTPUT ON, PROG 5V ON and a programmer's start are refused, for example with `Programmer not started: the node update is running. Wait for its end.`

## Device images

The panel image carries the IOmcu images only. The C6 radio's, the Dial's and the nodes' images are files of the release the panel runs: `rcbench-c6-2.13.0.bin` (the C6's esp_hosted version), `rcbench-dial-<version>.bin`, `rcbench-dial-k518-<version>.bin`, `rcbench-node-pwr-<version>.bin`, `rcbench-node-bal-<version>.bin`, `rcbench-node-display-<version>.bin`, `rcbench-node-ws185-<version>.bin` and `rcbench-node-ws169-<version>.bin`. A step's hold takes its image from one of three places, and the card names the file:

| Card line | Where the hold takes it |
|---|---|
| `The hold downloads rcbench-dial-0.24.1-rc8.bin from GitHub first.` | GitHub, with a home network kept: `SHA256SUMS` and the file over HTTPS, the file's length held to the device's slot and its SHA-256 to its `SHA256SUMS` line |
| `The hold reads BENCH/UPDATES/rcbench-dial-0.24.1-rc8.bin from the SD card.` | the SD card's `BENCH/UPDATES`, after a failed download or without a home network; the control reads HOLD 2s TO UPDATE FROM THE SD CARD. A `SHA256SUMS` beside the file is checked when it names it |
| `rcbench-dial-0.24.1-rc8.bin is downloaded and checked.` | the memory, until the panel restarts |

The control shows `DOWNLOADING 43%`, `CHECKING THE FILE` or `READING THE SD CARD`. The image passes the senders' checks: the device's chip and project, its own SHA-256, the role for the Dial and the nodes, the release's version. Then the update starts by itself, once the radio is off, within 20s. ARMED, the supply, a log run, STOP, WI-FI and CANCEL UPDATE end a download; no download starts while ARMED. CANCEL UPDATE also drops the update the hold asked for; an image that still passes stays for the next hold. No output changes for any of it.

![The Dial's step after a failed download](view:updates-step-dial-card)

A failed attempt shows on the card with a code: `Download failed (D10): No connection to GitHub.`, `SD card failed (S02): BENCH/UPDATES/rcbench-dial-0.24.1-rc8.bin is not on the SD card.`, `Check failed (V05): The file is version 0.23.18; this release has 0.24.1-rc8.` The next hold takes the next place: the card after a download, GitHub after the card. The codes are listed in the [Screens reference](https://github.com/subtilitas/rcbench/wiki/Screens-setup#device-images).

## Current limitations

- How long the check and the download take on a real network is not measured.
- How long the C6 radio's update takes is not measured. A shipped C6 took it over SDIO to 2.13.0 on 2026-12-18 (panel v0.24.1-rc6).
- How long the Dial's update takes is not measured.
- How long a node's update takes is not measured.
- A first DNS (Domain Name System) server of the home network that does not answer delays each name lookup by about 7s after a join, out of the check's 30s: lwIP asks that server 4 times, up to 7s, before the next.
- TESTING: GitHub answers 60 API requests an hour for each public address without an account, shared by every device behind it. The panel sends no retry.
- TESTING reads the 5 newest releases by date. A release older by date than those is not seen, however high its version.
- The release list holds the 5 newest releases by date (`per_page=5`). A 0.22.x patch release with 5 or more releases published after it is not found, on either setting.
- Panels on 0.23.18 and older set to TESTING show `GitHub sent an answer the panel cannot use: try again later.` while a release candidate (`v0.24.0-rc1`) is among the 5 newest releases, and are offered no release. Such a panel takes one release by hand: upload on the Wi-Fi page, or the web flasher over USB.
- Panels on 0.21.0 to 0.23.18 ask for 10 releases and refuse an answer over 262,144 bytes. Whenever GitHub's answer for the 10 newest releases is over 262,144 bytes, TESTING ends with `The download is too large for the panel.` there. Such a panel then takes the next release once by hand: `rcbench-panel-p4-vX.Y.Z.bin` and its `.sig` uploaded on the Wi-Fi page, or the web flasher over USB.
- No certificate's dates are checked: mbedTLS is built without its expiry check (`CONFIG_MBEDTLS_HAVE_TIME_DATE` off, ESP-IDF's default).
- A release whose assets are not named `rcbench-panel-p4-vX.Y.Z.bin` and `SHA256SUMS` cannot be downloaded.
