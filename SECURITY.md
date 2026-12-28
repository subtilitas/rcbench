# Security policy

## Reporting

Use GitHub's private vulnerability reporting on this repository (Security →
Report a vulnerability). If that is unavailable, open an issue that says only
that you have something to report and asks for a contact route; do not put the
details in a public issue.

Include what you can: the input that triggers it, the file or function you
believe is at fault, and what you expected instead.

## In scope

Two classes of report apply.

- Unexpected output: any fault that can cause an unintended output or
  defeat a stop, including bypassing a stop, disabling it or re-arming
  silently. These reports receive priority. See
  [Unexpected output](#unexpected-output).
- Input parsing: a file, frame or network answer from outside that a
  parser of the bench mishandles. See [Input parsing](#input-parsing) for
  the parsers.

The sections after Out of scope describe what the bench exposes and how it
protects it: the network interfaces, the release signatures and the parser table.

## Supported versions

`main`. A fix reaches a bench with a later release, stable or testing
([Releases](docs/Building.md#releases)). There are no maintained branches for
older releases. 0.22 is the last release line of the ESP32-S3 panel: such a
panel is offered 0.22.x patch releases only.

## What to expect

This is a hobby project maintained by one person. There is no service level, no
bounty and no guaranteed response time.

- A report is read and answered.
- A confirmed bug is fixed in the open, with a test that pins it.
- Credit in the commit and the release notes if you want it.

## Out of scope

- Physical safety of a bench you built. The design, the parts and the wiring
  are yours; [Safety](docs/Safety.md) states what the design assumes,
  particularly the monostable that gates the outputs.
- Another vendor's device firmware. Bugs in an ESC, a servo or a receiver
  belong to whoever made it. How this bench behaves when one of them sends
  something unexpected is in scope.

## What the bench exposes

rcbench is a test bench with two microcontrollers, a touch panel and an
SD (Secure Digital) card. It has no account system. It stores settings,
recordings and files, including network credentials when a home network
is saved. Both network interfaces use the panel's Wi-Fi radio. The radio
runs only while the bench is SAFE, the supply output is off and no log
run is open.

The first interface is the panel's Wi-Fi page, served over HTTP
(Hypertext Transfer Protocol). It lists and downloads card files, permits
changes according to SETUP > SD CARD > Browser writes, and accepts panel
firmware uploads. It runs only while the WI-FI screen is open and stops
after 10min without a request. The server handles one request at a time
and ends a download if the receiver takes no data for 30s.

The panel either provides a WPA2 (Wi-Fi Protected Access 2) access point
for 1 client or joins a WPA2 or WPA3 home network. Each radio start
generates an 8-character access code. The code protects the page unless
the operator disables it on the panel. After 16 incorrect codes, the
radio switches off. Installing an uploaded image requires a 2s hold on
the panel.
Every request passes the same initial checks whether the access code is
enabled or disabled (`shared/webaccess/include/wa_guard.h`). The `Host` header must name the panel:
`rcbench-XXXX.local`, `rcbench-XXXX` or the IPv4 address the connection
came in on, with no port or port 80; anything else gets 421, which
defeats DNS (domain name system) rebinding. A code entry and an upload
need an `Origin` of the panel's own page or, without one, such a
`Referer`; neither, `null` and any other site get 403, so another web
page in the browser cannot send codes that count toward the 16. An upload
also needs the header `X-Rcbench-Upload: 1`, which the page's script
sends; a browser sends it to another site only after a CORS (cross-origin
resource sharing) preflight, and the panel answers none with an allow. A
read with a body and a code entry over 95 bytes are refused before a byte
of the body is read. With the code off, any device on the network can
still use the page: the checks keep out other web pages in a browser, not
other devices.

The page's writes (`PUT /api/file`, `POST /api/mkdir`, `/api/rename`,
`/api/delete`) take the same checks with an `Origin` and
`X-Rcbench-Upload: 1` required, a body of at most 1,048,576 bytes for a
file and 1,024 for a form, and then the setting Browser writes: OPEN (the
default: a write needs what a read needs, so the access code while it is
on), ACCESS CODE (the code also while it is off),
HOLD (a 2s hold on the panel once a radio session) or OFF. With OPEN and
the code off, any device on the network can make, replace, rename and
delete files on the card. No setting lets a write touch the bench's
folders, the servo programmers' records, the files the logger writes or a
name FatFs would read as another entry (`fm_path_plain()`: no character
outside ASCII, since FatFs folds the case of all of Unicode), and every write
stops at the bench's switch to ARMED.

The second interface is the panel's update client. It requests releases
from GitHub over HTTPS (HTTP over TLS, Transport Layer Security), using
the saved home network. The panel does not serve its Wi-Fi page during
these requests. With a home network kept and REMINDER AT START on
(SETUP > UPDATES), the panel asks once after each start; CHECK FOR UPDATES on
the same screen asks once more. Each check sends one request, which RELEASES
on the same screen chooses, within 30s for the join, the address and the
request together; then the radio goes off. With RELEASES on STABLE, the
default, the request is
`GET https://github.com/subtilitas/rcbench/releases/latest`, and the panel
reads the status and the `Location` header of the redirect, not the body.
With RELEASES on TESTING, the request is
`GET https://api.github.com/repos/subtilitas/rcbench/releases?per_page=5`
to GitHub's REST (representational state transfer) API, with the headers
`Accept: application/vnd.github+json` and `X-GitHub-Api-Version: 2022-11-28`
and no token. The panel reads the status, the `Content-Length` or the
chunked coding, and the JSON
(JavaScript Object Notation) body up to the end of the 5th release, at most
1310720 bytes in pieces of 4096 bytes, keeps the tag under way and the
highest so far alone, and closes the connection. The highest version among
the releases that are no draft is the one offered. GitHub counts the request against its limit of 60 an hour per
address without an account; a 403 or 429 answer ends the check and is
shown, and the panel sends no retry. A request carries the User-Agent
`rcbench-panel` and nothing about the bench; the DHCP (dynamic host
configuration protocol) request of the join carries the panel's name as host
name, as a join from WI-FI does. The version text is read strictly
(`shared/fwupdate` below), and only a release newer than the running build
is offered. A 2s hold on
the panel, after a check found a newer release, downloads that release's
`rcbench-panel-p4-vX.Y.Z.bin` and `SHA256SUMS` into PSRAM (pseudo-static
random-access memory), following at most 3 redirects and only to
`github.com`, `release-assets.githubusercontent.com` and
`objects.githubusercontent.com`. Every server's certificate chain is checked
against ESP-IDF's (Espressif Internet-of-Things Development Framework)
bundle of common certificate authorities. The image's SHA-256 (secure hash
algorithm, 256 bits) must equal its line in `SHA256SUMS`, and every image
check below runs, before the flash is written.

## Release signatures

Every firmware image a release publishes has a detached signature,
`<image>.sig`, beside the asset or beside the member inside its ZIP
archive: the panel application and merged image, the panel's bootloader,
partition table and OTA (over-the-air) data, the IOmcu images (`.bin`,
`.uf2` and the install `.uf2`, RP2350-CAN and rbmod), the C6 radio, the
M5Stack Dial, the power node, the balance node and the display node
(application and merged images), and the label printer files bundle
`rcbench-printers-vX.Y.Z.txt`. The signature is ECDSA (elliptic curve
digital signature algorithm) on curve P-256 over the SHA-256 of the whole
file, in the DER (distinguished encoding rules) form of
`openssl dgst -sha256 -sign`, 8 to 72 bytes. `SHA256SUMS` does not list
the `.sig` files.

The release workflow (`.github/workflows/release.yml`) signs every `.bin`
and `.uf2` file the build jobs hand over and the printer files bundle in
one loop
(`tools/sign_images.sh sign`), with the private key in the repository
secret `RCBENCH_IMAGE_SIGNING` (PEM text). The key is written to a file
created under umask 077 and removed when the step exits. A tag build
without the secret fails before anything is signed. Before the draft
release is created, every image beside the assets and inside every archive
must have its `.sig`, and each must verify against the committed public
key `firmware/panel/main/keys/release_signing_pub.pem`
(`tools/sign_images.sh verify`); a missing signature or a secret whose
public half is another key fails the release. The public key's
fingerprint, the SHA-256 of its DER form, is
`cf9320e466c7961fca210b1d56f49b3f89c1ddc14a92f15bd62778f880f7eda2`.

The panel verifies the signature of its own application image with Mbed
TLS 4.1.0 (`shared/fwupdate/fw_sign.c`) against the same public key,
compiled into the firmware, over the whole image in PSRAM:

- Upload over Wi-Fi: the page takes an optional `.sig` file beside the
  image, checks its size (8 to 72 bytes) and sends it with the upload as
  the hex digits of the query parameter `sig` of `POST /update`. The panel
  verifies it once the image checks pass. The upload's answer and the
  question on WI-FI say whether the image is signed.
- Download from GitHub: after the image, the panel fetches
  `rcbench-panel-p4-vX.Y.Z.bin.sig` over the same allowed hosts. An HTTP
  status other than 200 means no signature; a body outside 8 to 72 bytes
  or a redirect out of form is a signature that does not match. A broken
  connection, STOP or the time budget ends the download and nothing is
  installed.
- PANEL UPDATE shows the verdict while it writes: SIGNED BY THE RCBENCH
  RELEASE KEY, or NOT SIGNED BY THE RCBENCH RELEASE KEY with the reason
  (no signature, or a signature that does not match).

The panel verifies the device images it sends the same way, with the same
verifier and key, before an update takes one
(`shared/devupd/devimg.c`, `firmware/panel/main/panel_devimg.c`):

- Download from GitHub: after the C6 radio's, the Dial's or a node's file
  and its `SHA256SUMS` check, the panel fetches `<file>.sig` beside it,
  with the panel image's rules: a status other than 200 is no signature, a
  body outside 8 to 72 bytes is a signature that does not match, a broken
  connection ends the download.
- SD card: the file `<file>.sig` beside the file in `BENCH/UPDATES`. None
  is no signature; one outside 8 to 72 bytes is a signature that does not
  match.
- The verdict follows `RCBENCH_SIGN_ENFORCE` below. At 0 an image without
  a valid signature is kept and sent after the band says
  `<file> is not signed by the rcbench release key.`, and the step's card
  keeps that warning with the reason (no signature, or one that does not
  match) in the warning colour. At 1 the image is
  refused (`V07`), and nothing is sent.

The panel takes the label printer files bundle only with a signature
that verifies, whatever `RCBENCH_SIGN_ENFORCE` says
(`shared/prnfiles/include/prn_bundle.h`,
`firmware/panel/main/panel_prnfetch.c`). PRINTER FILES on UPDATES fetches
`rcbench-printers-vX.Y.Z.txt` of the release the panel runs, at most
65,536B, with its `SHA256SUMS` line, and `<file>.sig` beside it, by the
device images' download rules. No signature is `B13`, a signature that
does not match is `B14`; either way nothing is written to the card. A
bundle with a signature that verifies is then read strictly: its header
names the running release, every file's SHA-256 matches its index line,
and every file passes the printer file reader (`prn_parse()`) before the
first write. One broken rule writes nothing. Printer files copied to the
card by hand carry no signature; the reader's limits are the boundary for
them (the `protocols/prnengine` row of [Input parsing](#input-parsing)).

What the panel does with an image the release key does not vouch for is
one compile-time switch, `RCBENCH_SIGN_ENFORCE`
(`shared/fwupdate/include/fw_sig.h`). At 0, the setting of every build up
to the stable release that enforces it, the image installs with the single
2s INSTALL hold and the warning on the screen. At 1 it needs a second,
separate 2s hold, INSTALL ANYWAY, on PANEL UPDATE; CANCEL, STOP, ARMED and
leaving the screen drop the image. The release numbering gives the next
stable release as 0.24.0 (an even minor number).

Current limitations:

- The page uses plain HTTP. On a home network, access codes and files
  cross the network without application-layer encryption.
- The saved home-network password is unencrypted in NVS (non-volatile
  storage).
- The release signature warns and does not refuse (`RCBENCH_SIGN_ENFORCE`
  0), for the panel image and for the device images alike. A device image
  without a valid signature, from the SD card's `BENCH/UPDATES` or the
  network, passes the other checks and is sent after the warning. An uploaded image without a valid signature, built as
  `rcbench-panel` for the ESP32-P4, installs after the warning with the
  single 2s hold. A device between the browser and the panel can replace
  an upload, and drop its `.sig`, on the network; the panel then shows NOT
  SIGNED.
- A downloaded image is tied to the release through the certificate
  chain, `SHA256SUMS` and its signature. A party able to publish a
  repository release without the signing key, or to obtain a false
  certificate from a trusted authority, can supply an image that installs
  after the warning.
- A `v*` tag runs `release.yml` and `tools/sign_images.sh` from the tagged
  commit with `RCBENCH_IMAGE_SIGNING` in the signing step's environment.
  Whoever can push a tag can run any code with the key and so read it.
  The repository has one collaborator; the secret is not held in a
  protected environment, and no rule limits who creates a tag.
- The public key is compiled into the panel firmware. Changing the key
  needs a firmware release signed by the old key, or a USB flash; no key
  is revoked.
- The IOmcu images the panel carries are part of the panel application
  image and covered by its signature. The IOmcu checks no signature of the
  image the panel sends it over CAN (controller area network).
- The panel does not verify the signatures of the C6 radio, Dial and node
  images, neither of the ones it carries nor of ones it downloads; those
  updates check the SHA-256 the panel sends (see the wireless devices
  below).
- The web flasher (`/rcbench/flash/`) downloads each release image's
  `.sig` and verifies it in the browser with Web Crypto against the
  embedded release public key, by the panel's rules (P-256 DER signature,
  8 to 72 bytes). It shows "signed by the rcbench release key", "no
  signature" or "signature does not match" before WRITE, and warns only:
  WRITE stays possible in every state. A local file is checked only
  against a `.sig` the user picks beside it; without one the page shows
  "local file, signature not checked". The page and its key come from the
  same GitHub Pages site as the images, so a party able to change that
  site can change the key the page checks against.
- Certificate validity dates are not checked, even after NTP (Network
  Time Protocol) sets the clock. mbedTLS is built with
  `CONFIG_MBEDTLS_HAVE_TIME_DATE` off, the ESP-IDF default. An expired
  certificate is accepted if its chain passes validation.
- `esp_http_client` stores response-header values without its own size
  bound. Only a server whose certificate chain passes validation reaches
  this processing.
- The panel firmware includes an IOmcu image. At the next link-up, it
  offers that image for installation after a separate 2s hold.

Current limitations, the home network:

- The panel's clock is set over SNTP (simple network time protocol) from
  `pool.ntp.org` once a join. lwIP's answer checks are off
  (`SNTP_CHECK_RESPONSE` 0 in ESP-IDF v6.1): the source address and the
  originate timestamp of an answer are not compared with the request. A
  device on the home network that answers first, or that answers the DNS
  lookup of the server's name, sets the clock to any time. The step is
  applied whole, and every log stamp, file time and ZIP time after it
  follows.
- The mDNS (multicast DNS) responder answers a query from a port other
  than 5353 to its sender, without checking that the sender is on the
  local link (RFC 6762 section 11). A host that can route to the panel's
  address gets an answer of at most 512 bytes (`WA_MDNS_MAX`).
- The page's server runs one request at a time and waits 5s at a time for
  a client (`recv_wait_timeout`). A request head has no time limit as a
  whole: a client that sends it 1 byte at a time, each within 5s, holds
  the server until the head ends or reaches esp_http_server's limits
  (`CONFIG_HTTPD_MAX_URI_LEN` 1280 bytes, `CONFIG_HTTPD_MAX_REQ_HDR_LEN`
  1024 bytes), and the page answers nobody else meanwhile.

Current limitation, touch input: every panel image, releases included,
carries the touch injector (`RCBENCH_TOUCH_INJECTOR`, default ON). At
start-up the panel looks once for a device answering at I2C
(Inter-Integrated Circuit) address 0x14 as a GT911 touch controller with
the product ID `9INJ`, beside the glass's controller at 0x5D or alone. The
trigger is a device on the panel's exposed PH2.0 I2C connector, which
carries the touch bus, that answers at 0x14 with that product ID while the
panel starts. A GT911 at 0x14 with any other product ID is the glass when
nothing answers at 0x5D, and is not read beside it. The panel then reads it on every touch poll
and merges its contacts with the glass's, so that device can navigate the
screens, press STOP and hold ARM for its 2s, which drives the configured
outputs without a touch on the glass. If nothing answers at 0x14 at
start-up, the panel never reads or probes 0x14 again until the next start,
and a device attached later is ignored. A panel built with
`RCBENCH_TOUCH_INJECTOR=OFF` never addresses 0x14 as an injector.

Current limitation, the Bluetooth IMU: the BWT901CL's ISSC Transparent
UART service offers no pairing and no bonding, so the BLE (Bluetooth Low
Energy) link to it is not authenticated. The panel connects to the stored
address and finds the service by its public UUIDs (universally unique
identifiers). The trigger is a BLE device in range that wins the
connection to the stored address, by advertising it while the sensor is
off or out of range, and serves the ISSC service: it can send
checksum-valid 0x53 angle frames, which the panel takes as the sensor's
angle. With ANGLE SOURCE IMU, RUDDER AUTO's run measures on those angles
and writes the servo's end points, which the servo keeps. What limits it:
AUTO runs only ARMED, starts only after its 2s hold at the bench, keeps
the current and stall guards of every servo run, and ends on STOP. A
command write the panel sends reaches whichever device holds the link.
RUDDER's zero taken on the IMU is never saved and is gone at the next
restart; only a zero on the wired AS5600 is kept.

Current limitation, the sensor nodes (`firmware/node`): a node offers no
pairing and no bonding, so its BLE link is not authenticated. The trigger
is any BLE central in range that connects while no other central holds
the node: it reads the node's readings, and a write to CONTROL puts the
node to sleep (SLEEP) or switches it off until its RESET key (OFF),
restarts its run extremes (RUN), or on the balance node changes the blade
count (BLADES) or the rpm of the no-index mode (RPM), which changes its
readings. The node drives no output and its
readings feed no protection.

The servo node (`firmware/node`, servo role) bonds with the panel: LE
(Low Energy) Secure Connections only, Numeric Comparison, a 16-byte key,
the keys in NVS (non-volatile storage) on both ends
([Bonding](docs/Nodes-servo.md#bonding)). The node takes a pairing only
inside the 30s window a 2s hold on PAIR on its own BOND screen opens;
outside it the security manager refuses every Pairing Request before a key
exists. A link encrypted without MITM (man-in-the-middle) protection or
with a shorter key is deleted at once. The node keeps 3 bonds at most and
refuses a fourth pairing; no bond is pushed out. The GATT characteristics
carry no encryption flag: the node judges each CONTROL write by its op
and the link (`rcnode_srv_bond_class()`, `node_srv_bond.h`) and refuses
with ATT error 0x80 (`RCNODE_ATT_BOND`).

The phone app pairs the same way, inside the same window, with the number
compared in Android's dialog and on the node. At each connection of a
central whose identity address has stored keys, the node sends a Security
Request, so the link encrypts with the stored key; a central without
stored keys gets none. A failed encryption leaves the keys in place and
the link unbonded. No characteristic requires encryption, so an unbonded
central still reads and sends the writes of the first row.

| Write | Any central, APP MODE on | Any central, APP MODE off | Bonded central |
| --- | --- | --- | --- |
| reads (STATUS, INFO, the stream), SRV_KA, SRV_KAT, SRV_STOP, SRV_SAFE, SRV_POWER OFF, SRV_SOURCE OFF, SRV_PWREP, SRV_WINREP, SRV_TRIP 0xFF (the report), LANG | yes | yes | yes |
| SRV_ARM, SRV_POWER ON, SRV_SETMV, SRV_TRIP, SRV_PEAKS | yes | no | yes |
| SRV_ACCEPT, SRV_SOURCE PASS or BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB, SRV_STALL, SRV_RUN, SRV_GRANT | no | no | yes |

APP MODE is a setting on the node's BOND screen, on by default, kept in
NVS. It lets the phone app arm the node, set the rail's voltage and each
port's critical limit, and switch the rail and ports. An unbonded app
arms with the node's own card hold. A bonded central arms without the
card while APP MODE is on: the node judges the bond from its own link
state on the writing link, at the write and again when the ARM is taken
(encrypted, authenticated, keys stored, 16-byte key; `nbd_bonded()`), and
counts no field the central sends. The node cannot tell the panel from a
phone, so the panel's ARM NODE on a bonded link takes no card either
while APP MODE is on. A
node without any bond takes the panel's own writes from nobody.

The panel starts encryption on each link to the node it holds a key for.
Until the link reads encrypted, authenticated, bonded and with a 16-byte
key it sends only the writes every central may send, and refuses ARM and
ACCEPT of the node. A node without the key fails the encryption: the panel
shows BOND LOST and drives nothing on it.

What bonding stops: an unbonded central's throttle, servo command,
source, set point, tunnel write and ACCEPT; a relay that changes or
replays a write of the panel's link (AES-CCM with its MIC and packet
counter: a changed packet ends the link); a node that is not the bonded
one feeding the panel readings; a pairing without the operator.

A MOTOR & ESC run on the node's outputs needs the bond on both ends:
the panel refuses its ARM on a link that is not bonded, sends SRV_THR and
SRV_SUB on a bonded link only, and takes the bond's end while the run is
ARMED as an error (STOP latched, every output off). The node refuses
SRV_THR, SRV_SUB and SRV_STALL from a link without the bond and writes a
THROTTLE older than 150ms as 0.

Current limitation, the servo node's bond: a relay between panel and
node can hold back or drop the panel's encrypted packets. STOP rides in
every KEEPALIVE of the same length as one without it, so it cannot be
dropped alone. A KEEPALIVE older than 300ms switches every output of the
node off (PANEL LOST), so a held or dropped write ends the run within
300ms. Jamming ends the link the same way. With APP MODE on an unbonded
central still opens the node's ARM card; the card names it
`UNBONDED CENTRAL` in amber, the panel's link `BONDED PANEL`. An operator
who holds a card that names an unbonded central arms the node for that
central: it then gets pass-through and the rail, never the panel's own
writes. APP MODE off removes this.

Current limitation, the bonded ARM without the card: while APP MODE is
on, a bonded phone or panel arms the node, ends its STOP or PANEL LOST
latch and switches the rail on without anyone at the node. The servo
outputs and the rail can be energized with nobody beside them. The
trigger is SRV_ARM from a bonded central in radio range, after its 2s
hold in the app or on the panel; a KEEPALIVE alone never ends a latch,
and every check of the card's hold applies (a KEEPALIVE in the last
300ms without the STOP flag, the IOmcu answering, the all-off writes
answered). A paired panel is accepted by the servo node(9x) in the same way (SRV_ACCEPT),
on a new link and after the panel's own STOP is reset by a person; after a STOP
pressed on the node only once the panel has stopped too. It reads the ports and
switches nothing on. A
run of a batch needs the panel's 2s hold, whose SRV_GRANT binds it to one port
and its set points; without port switches the rail powers every servo plugged
in. The panel's own 2s hold on SERVO NODE switches the rail on too, with no hold
on the node; the node cannot check that a person held, only that the
central has a bond. Physical access to a bonded phone gives this. APP MODE off
restores the card's hold for every central, and ends the link's acceptance and a
run at once where no hold on the node gave it; FORGET ALL on the node
removes every bond. STOP, SAFE and the OFFs from any
central stop a run: a nuisance, never an output switched on. The keys in
NVS are not encrypted and secure boot is not used: physical access to
the panel or the node gives the keys. FORGET ALL on the node and PAIR anew
replace them.

The panel's own ARM of the node names the roles of the run that asks it
(`srv_pair_ask_need()`, `firmware/panel/main/panel_pair.c`): ARM NODE
writes SRV_ARM with every role, the SERVO screen's run on a node port
with SURFACE alone on board 4. A servo run so arms no channel bound as a
motor or as PASS-through throttle, powered or not. A node left ARMED for
every role by ARM NODE stays so.

Current limitation, the panel's Bluetooth clients: the panel binds the
M5Stack Dial, the power node, the balance node and the angle node by their
stored address alone, with no pairing and no bonding. The trigger is a BLE device in
range that wins the connection to a stored address, by advertising it
while the real device is off or out of range, and serves that device's
service and an INFO that names the expected protocol (and for a node, its
role). The panel then takes that device's packets as the real one's:

- M5Stack Dial: its EVENTs. While the bench is ARMED, on MOTOR & ESC a
  detent moves the throttle by the throttle step (0.5%, 1%, 2% or 5%), and
  on the SERVO screens that take the knob it moves the horn by the servo
  step. Each EVENT moves at most 16 detents, and the panel does not limit
  how often EVENTs come, so a run of EVENTs can take the throttle from 0%
  to 100% within 7 EVENTs at the 1% step. A PRESS sets the throttle to 0%
  or the horn to CENTER, and a HOLD disarms or ends an ESC STICK run. The
  device also receives the screen model the panel streams to the Dial: the
  live readings and the run's state. It cannot ARM the bench and cannot
  switch SUPPLY ON, PROG 5V or WRITE: those are the panel's 2s holds. On a
  servo node port the Dial moves the node's servo with the local bench
  SAFE; a Dial lost (1000ms without an EVENT, or the disconnect) while
  that run asks or runs is an error, as while ARMED: every output off and
  the STOP, which ends the node run with SAFE to the node
  (`snl_dial_live()`).
  Turns while SAFE move no output and are not kept for the ARM. While the
  bench is SAFE the Dial's focus reaches the overview, SETUP, the SERVO
  hub and the OUTPUTS board view, so the device can open those screens,
  set any setting a row offers, tap RESET, SAVE and DISCARD, and pick a
  pin's protocol on the OUTPUTS board. It does not reach UPDATES, so it
  cannot open WIRELESS DEVICES, start a device update or tap CANCEL
  UPDATE. That includes the protection
  settings: RESET on SENSORS sets an INA3221 channel's LIMIT to its
  default, and LIMIT 0 turns that channel's overcurrent trip off for the
  runs after it. No 2s hold completes from the Dial, so CLEAR ALL and the
  other holds stay the panel's. What limits
  it: STOP on the panel and the hardware stop act as always, every limit
  and trip of the run applies as to the panel's own knob, and a loss of
  the link while
  ARMED (1,000ms without an EVENT, or the disconnect) switches the bench
  SAFE.
- Power node: its readings. While INA228 SOURCE is NODE they show on
  MOTOR & ESC and the Dial as the bench's voltage, current, power, peaks
  and totals, and go into the run's log, so a false figure reads as the
  real one. They feed no limit or trip. A device that stops sending ends
  the run under the dropout rule, as the real node's dropouts do.
- Balance node: its reports. A capture takes them, so a false report
  produces an ADD and WHERE correction and a CSV row. A CONTROL write the
  panel sends (BLADES, RPM) reaches whichever device holds the link.
- Angle node: its angle frames (`RCNODE_T_ANG`). With ANGLE SOURCE NODE
  they are the servo runs' angle, as the IMU's are with ANGLE SOURCE IMU:
  RUDDER AUTO's run measures on them and writes the servo's end points,
  which the servo keeps; the servo test and the LIMIT RUN judge and report
  them. What limits it is the IMU's: AUTO runs only ARMED, starts only
  after its 2s hold at the bench, keeps the current and stall guards of
  every servo run, and ends on STOP; a device that stops sending ends the
  run as `NODE not answering`, an error. RUDDER's zero and the node's zero
  taken on the node are never saved and are gone at the next restart. A
  CONTROL write the panel sends (ZERO, LENGTH, NAME) reaches whichever
  device holds the link.
- The device update on UPDATES: the panel's update client connects to the
  same stored address, sends the image the hold fetched to whichever
  device holds it, and takes that device's answers and its version as the
  real one's. A false device can show an install that did not happen, or
  a refusal, on the band and in the row; it receives the image the hold
  fetched (the next paragraphs). The device side of the update follows.

The planned remedy is pairing with bonding (LE Secure Connections), a
planned slice that is not built.

Current limitation, the wireless devices' firmware update: the update
service on the M5Stack Dial and the sensor nodes (`protocols/bleota`) has
no pairing, no encryption and no signature. An image is tied to its
transfer by the SHA-256 the central sends in BEGIN, nothing more. The
trigger is any BLE central in range that connects while no other central
holds the device and writes BEGIN with an image of the device's kind: the
device then asks for the physical confirmation, and a person who presses
the Dial's screen button, or holds a node's BOOT key for 1s, within 30s
installs that central's image. Nothing is erased before the confirmation,
and no confirmation is a refusal. What limits it: the confirmation names
the running and the offered version on the Dial; nothing is written before
the image's head names the device's chip and role; ESP-IDF checks the
image's chip, segments and appended SHA-256 before it becomes the boot
slot; and the rollback starts the image before it again when the new one
does not take a connection with its Bluetooth LE stack running. An image
that runs Bluetooth LE and takes a connection stays. The rollback needs the
bootloader built with it: a device flashed over USB before this firmware
takes updates over the air with no trial and no rollback until it is
flashed once over USB. A link that drops, or an ABORT that comes, while the
device installs does not stop the install: the boot slot may already be
switched, so the device restarts into the image when it passed ESP-IDF's
check, and the panel learns the result from the device's version.

Current limitation, the device images the panel sends: the panel image
carries none of the C6 radio's, the Dial's or the nodes' images. A hold
downloads its device's file of the panel's release from GitHub over HTTPS
and checks its length against the device's slot and its SHA-256 against
the release's `SHA256SUMS`, fetched over the same HTTPS path. Without a
home network, or after a failed download, the hold reads the file from
the SD card's `BENCH/UPDATES`. An SD-card image is checked for its size,
the device's chip, project and role, the release's version, its own
appended SHA-256, and against a `SHA256SUMS` on the same card only when
one names it, and against its `.sig`. While `RCBENCH_SIGN_ENFORCE` is 0
the signature only warns: anyone who can write the card can place an
image that passes the other checks, and the step's 2s hold sends it
to the C6 radio over SDIO (Secure Digital input/output), or to the Dial or
a node over Bluetooth LE, where the device's own confirmation still
applies, after the warning on the band and the step's card. At 1 such an
image is refused
([Screens: Device images](docs/Screens-setup.md#device-images)).

## Unexpected output

Report any fault that can cause an unintended output or defeat a stop.
This includes bypassing a stop, disabling it or re-arming silently. Use
the reporting route above and identify the output or stop fault
in the title. These reports receive priority.

## Input parsing

The following modules parse input from outside their own trusted state:

| Module | Input |
| --- | --- |
| `shared/logfile` | CSV (comma-separated values) from an SD card; the figures of LOGS' TABLE hold every bin index taken from a cell inside their table of 256 bins (a pulse span of 3e38us included) |
| `shared/esc` | ESC (electronic speed controller) profile JSON (JavaScript Object Notation) from an SD card; files over 65536 bytes, nesting deeper than 16 levels, objects of more than 64 members and duplicate keys are refused |
| `protocols/kst` | servo configuration text files (line length, field values, the CRC-32 (32-bit cyclic redundancy check) checksum line, type and limits against the connected servo) and servo replies (edge timestamps checked against timing windows; the wire has no parity, checksum or length field) |
| `protocols/hitec` | servo replies on the signal wire: each byte's stop bit and start time, the accept window of the first byte, the spacing of the bytes, the classic `+` bytes, the D series header, length byte, address and sum; the register image read from a servo: every byte a decode or a plan uses known, each stored value checked against its encoding and shown raw when it fits none, the name cells cut at 0x00 or 16 bytes with bytes outside printable ASCII replaced, the serial cells taken as digits only |
| `protocols/escwire` | ESC answers on the signal wire: stop bits, the count of bytes, the CRC (cyclic redundancy check) of a read, the answer byte; the first contact's answer and the settings page read as identification: signature, pin code, bootloader protocol, layout, markers, tags, name region; on the text interface the replies of `info`, `show`, `set` and `save`, up to 1536B (`ew_text.c`); settings text files from an SD card (at most 5280B, line length, CRC-32, field values, every line against the page). Outgoing frames and lines pass the guard (`ew_guard_frame()`, `ew_guard_text()`) |
| `protocols/sbus`, `protocols/sumd`, `protocols/crsf` and `protocols/exbus`, `shared/rxbus` which gives their frames to the panel and the IOmcu, and the receiver decoders that follow them | frames from a receiver: S.BUS by its gap and footer, SUMD by its vendor byte, status, channel count (2 to 32) and CRC-16, CRSF by its sync byte, length (2 to 62) and CRC-8, EX Bus by its header, length (8 to 128), CRC-16 and blocks that fill the packet |
| `protocols/openyge` | ESC telemetry and parameter frames; settings text files from an SD card (`oy_file_parse()`: at most 4620B, lines of at most 64 characters 0x20 to 0x7E, a count of 16 to 64 with one line per index, keys against the field map, values 0 to 65535, the CRC-32 checksum line; an edited file is refused) and their load (`oy_file_load()`: the same type code and count as the table read last, the draft judged by `oy_guard_approve()`) |
| `protocols/dshot` | the ESC telemetry reply: 21 line bits, GCR (group-coded recording) decode, 4-bit checksum, extended telemetry frame types |
| `protocols/pdmini` | replies of the PD (Power Delivery) Mini module on its UART (universal asynchronous receiver-transmitter): command byte, length (fixed per command, or a length byte for text) and CRC8 (cyclic redundancy check) |
| `protocols/witmotion` | frames from a WitMotion inertial sensor on its UART (universal asynchronous receiver-transmitter): the sync byte, a type byte, 4 words and the 8-bit sum of the first 10 bytes; a frame with a wrong sum is dropped and the parser looks for the next sync byte inside the bytes it holds; a decoder refuses a frame of another type |
| `protocols/tps55285` | register bytes of a TPS55285 converter, from the converter to a driver or from an I2C (Inter-Integrated Circuit) host to a model of one: every value of every register 00h to 06h decodes, reserved bits are ignored, STATUS and an undefined address are refused, and every code-to-unit conversion clamps its code or saturates at 32 bits; the target model takes any sequence of bus events (START, byte, read clock, STOP, EN) in any order: an undefined register address is NACKed and the bytes up to the next START are ignored, a byte outside a write is refused, a read outside a read returns FFh, reserved and read-only bits keep their value, and the register address wraps from FFh to 00h; the I2C adapter (`tps55285_i2c.c`) passes each event of an I2C block to the model as it comes, holds no buffer, and its count of bytes ACKed that a TPS55285 NACKs stops at UINT32_MAX |
| `protocols/mcp4728` | the 24-byte read-back of an MCP4728 DAC: taken only when every 3-byte block carries the channel bits in the order A, A, B, B, C, C, D, D and its fixed bit 3 is 0, so an all-FFh read with no device on the bus is refused; codes are 12 bits by mask (`test_mcp4728`) |
| `protocols/supvan` | a label printer's BLE notifications: answers joined to frames of 8 to 128 bytes, bytes before `7E 5A` dropped, a length field outside that range resynced from the next byte (`sv_rx_feed()`); a status or material answer shorter than 20 or 47 bytes, or with another command byte, refused; a roll under 15 x 20mm or over 48 x 100mm refused; an answer to a command other than the one awaited ignored |
| `protocols/prnengine` | label printer description files from the repository and, from slice F4, the SD card (`prn_parse()`): at most 8,192B, 256 lines of at most 120B, bytes 0x20 to 0x7E, TAB and CR before LF; one pass with no heap and no recursion into a fixed 6,080B spec, every table bounded before its write; template ranges checked against the shortest and longest frame before a file is taken; the result held to `prn_spec_check()`; a refusal leaves the spec zeroed with a code E01 to E30 and a line. The printer's BLE notifications (`prn_job_rx()`): joined in a 128B buffer by the file's magic and length rule or one notification a frame, a frame with another tail or checksum dropped, a field read only from an answer at least its key's minimum long, an answer to a key other than the one awaited ignored; every write rendered into the job's own buffers and refused with `PRN_ENGINE` when a range or value does not fit (`test_prn_fuzz`, `prn_parity`) |
| `shared/prnfiles` | the label printer files bundle of a release, downloaded from GitHub (`prnb_read()`): taken only after its signature verifies under the release key; at most 65,536B; its own lines at most 127B of 0x20 to 0x7E, each ending in LF; a header that names the running release; 1 to 16 `file` lines of an id of `a-z`, `0-9` and `-` up to 23 characters, a version 1 to 65535, a size 1 to 8,192B and 64 lower-case hex digits; each file's block taken by its size, ending in LF and `end-file`, its SHA-256 held to its line and the file through `prn_parse()` with its version held to its line; nothing after `end-bundle`; one pass, no heap; a refusal writes nothing and names a code B01 to B14 and a line (`test_prn_bundle`, `prn_bundle_parity`) |
| `shared/plane` | a plane's file from the SD card, `Planes/<plane>/plane.csv` (`plane_file_parse()`): at most 4,096B; line 1 `rcbench plane, format n` with n from 1 to 999, a format above 1 refused; a line `end`, after it a CRC-32 (cyclic redundancy check) line that must fit, or none in a file a person edited; every count the type asks for and every group of surfaces and every position the counts give once, none left out; 6 cells a group and 10 a position and none but empty ones behind them, each taken by its own word, number or port rule and then by the setters of `plane.h`: ids by `servo_id_parse()`, no id and no port twice, a position's name of at most 23 bytes by `fm_name_check()` and without a comma, a supply of 4.8V to 8.4V, a length of at most 500mm, goals inside RUDDER AUTO's ranges, run names by `servo_run_parse()` and a result's of the batch's kind of run; read into the caller's second `plane_t`, no heap; a refusal names a reason and a line and changes nothing |
| `shared/scanner` | the bytes of the QR scanner on its UART (universal asynchronous receiver-transmitter) (`scan_line_feed()`): a code line holds 0x20 to 0x7E only and at most 64 bytes, a line with any other byte is dropped and counted, a line of 65 bytes or more is reported as too long with its first 64 bytes kept, 100ms without a byte drops the open line or frame; an answer frame of the GM861 module starts 0x02 or 0x03 at the start of a line, its header is `00 00`, its length 1 to 97 and its CRC-CCITT (cyclic redundancy check) over the bytes after the first two must match, else it is dropped and counted; the sequencer takes an answer only of the length and, for writes, save and heartbeat, the data byte 0x00 of the request it waits for (`gm861_answer()`) |
| `protocols/phase_tap` | words from the DMA (direct memory access) ring of the motor-phase capture: 31-bit counts extended to 64 bits, overrun detection |
| `protocols/la` | the edges of any line the logic analyser watches, copied out of the capture's DMA ring: every read inside the ring by its size, a lap of the copy found by the last event read and counted as `overflow`, no event stored past the buffer's capacity (`la_run.c`); the UART trigger's decoder over any edge sequence: a start bit high at its middle is a glitch, a low stop bit a framing error that clears the bytes seen, stamps wrap at 2^32 (`la_uart.c`, `test_la_trig`); in the bench console build the `la` lines: pin numbers to 255, numbers to 2^32 - 1, a UART pattern of hexadecimal digit pairs, every value then held to its range by the configuration check, a token cut to 24 characters in a refusal (`la_con.c`, `test_la_console`) |
| `shared/link` | CAN (Controller Area Network) frames between the two boards; link frames on a UART in COBS (consistent overhead byte stuffing) framing (`link_uart_feed()`: at most 16 bytes held before a 0x00, a COBS code past the end, a CRC-16 (cyclic redundancy check) mismatch, a DLC (data length code) over 8, a length other than 7 plus the DLC and an identifier over 29 bits each refused and counted, the bytes before the first 0x00 dropped), and the IOmcu's receive ring a DMA (direct memory access) channel fills (`link_uart_ring_next()`: a reader more than 960 bytes behind counts a lap and drops to the next 0x00); and the board drawing the IOmcu serves (`link_drawing_parse()`: the length is exactly the header, the pads and the shapes; every count, kind and value is in range, and every pad ring and shape lies inside the outline) |
| `shared/can` | CAN controller frames and the CAN self-test status frame |
| `shared/bench` | IOmcu page registers (BENCH, the capability bits of IDENTITY, KST, programming port, SENSE, SERVO_SENSE, SERVO_WIN, SUPPLY, TONE), MT6701 knob angle bytes, SD card servo-file listings, `kst_file_parse` results, and the KST journal file from the SD card: at most 399 bytes, an `RCBENCH KST 1` or `RCBENCH KST 2` header, then either nothing or two images of 64 hexadecimal digits with a port line (a port number of 4 or more refuses the text) and, in version 2, a pin line, and a last line that must match the CRC-16 (cyclic redundancy check) of the text before it; a text that fails any check changes nothing |
| `shared/gfx` | UTF-8 text from the SD card (file names, CSV column names and cells, the text of a report, servo file names, ESC profile names and manual text) and the device-under-test name from NVS (non-volatile storage), decoded for drawing |
| `shared/files` | text files from the SD card as the viewer and the editor hold and colour them, and the names on the card: `text_buf_load_done()` takes at most 1,048,576 bytes and 65,536 line ends and refuses a file with a NUL in its first 4,096 bytes; a leading UTF-8 BOM (byte order mark) is taken off and written back; a byte that starts no well-formed UTF-8 sequence is one unit, as `shared/gfx` draws it; `text_hl_line()` takes a line of any bytes and starts and ends its spans at ASCII bytes only; `fm_path_join()` joins any name the card lists into a path of at most 120 bytes and 16 folders and refuses `.`, `..` and a `/` in a name. The panel links the module: FILES and its text viewer run on it |
| `shared/outputs` | link page writes from the panel (offset, count and values for the OUTPUTS, CHAN_CFG, CHANNELS, SERVO, SERVO_SENSE, SUPPLY, SENSE, TONE, KST, HITEC, programming-port, BIND_CFG and BIND_OUT pages, and the BIND commit, which applies the staged pages only when its CRC-16 matches them; a HITEC command runs only when its CRC-16 matches the staged registers, and a SEND only with the write key), in a build with `IOMCU_CONSOLE` the bench console's command lines from the IOmcu's USB serial port (`page_console_key()`: lines of at most 160 characters, numbers checked against their register's range, every request through the link's page handlers), the output set-up read back from flash, and, on the panel, the OUTPUTS and CHAN_CFG pages and the board number from the IDENTITY page read back from the IOmcu; a binding is read from them only when every slot names a known driver, rate and header pin and the OUTPUTS page renders back unchanged; from CHAN_CFG only the role of each slot's first channel is read |
| `shared/sense` | INA228, INA3221, AS5600 and TMP1075 register bytes (fixed length per register) and the SENSE set-up from the link |
| `shared/rsn9` | register bytes of the servo node(9x)'s HUSB238, TPS55285 and INA3221s: the HUSB238's PD_STATUS0 and PD_STATUS1 (2 bytes; each 4-bit field indexes a table of 16 entries, so every value decodes); TPS55285 and INA3221 registers read back and compared with what was written, never used as an index or a length; a part that does not answer stops the rail |
| `shared/vibe` | the balance node's ADC frames (`vibe_frame_split()`): only whole 4-byte words are read, a word of another channel than the one due stops the split and the caller restarts the demodulator; its ADC samples and index edges (`vibe_demod_feed()`): a sample at 0 or at `adc_max` is flagged clipped; an edge out of order or past the 16-edge queue is dropped and flagged; a revolution counts only at 10 to 4,096 samples and within 1/8 of the locked period |
| `shared/node_link` | the servo node's STREAM notifications over Bluetooth LE: `srv_asm_feed()` joins slices of at most 40 bytes into one packet of at most 243 bytes, takes a slice only from the same notification at the offset joined so far and with the length that is due, and drops the part otherwise (counted); `srv_tun_feed()` takes an answer of the page tunnel only when `protocols/rcnode` decodes it, its tag is the pending job's and it holds no more registers than the job asked for, and counts the others as bad or late |
| `shared/ui` | SD card directory listings, CSV column names and cells, any file of the card up to 1MiB as text in the text viewer (`text_view.c` over `shared/files/text_buf.c` and `text_hl.c`: a NUL byte in the first 4KiB refuses the file, over 65,536 line ends refuse it, a byte that starts no UTF-8 sequence, a control character and a later NUL draw as one `?` cell each, a line is classed in at most 128 spans; the editor writes a file only through a SAVE job to `<name>.NEW` while the bench is SAFE with no run logged, and takes a changed KST file's checksum line out, so a hand-edited file never passes the servo programmer as a servo's own image), and ESC profile names and manual text as drawn, cut and wrapped by character cells; touch coordinates turned into row and key indexes; the M5Stack Dial's notifications (`dial_ctl.c`): an EVENT taken only after the Dial's INFO named protocol 1 and only from its EVENT handle, decoded by `protocols/dialknob`, a repeated seq dropped, the held button and touch states never taken as a press, a scan's report listed only when it advertises the Dial's service; the balance node's notifications (`bal_ctl.c`): a report taken only after the node's INFO named protocol 1 and the balance role, decoded by `protocols/rcnode`, a STATUS on STREAM taken only when it decodes as one and counted as no report, a scan's report listed only when its manufacturer data names the balance role (a name alone never lists), a later report of a listed address only refreshing its RSSI and giving a name to one without; a report shown only for 1000ms after it came (`node_balance.c`); a CSV row appended only after a line end, one written first when the file's last byte is none |
| `shared/la_sr` | a logic analyser capture fetched from the IOmcu over the link (`la_get.c`, `la_sr_cap.c`): the fetch takes LA_CTL's byte count only when it fits the buffer the panel allocated for it, and keeps the capture only when its CRC-32 matches LA_CTL's; the layout is taken only as one of the 4 known (`la_sr_cap_check()`), the bytes must hold count times the layout's size, the stamps are unwrapped modulo 2^32, a change of unselected pins only is dropped, and the file is refused over 64MiB of samples (`LA_SR_CAP`); file numbers come from the names of `BENCH/LA`, `LA`, digits only and `.SR` or `.TXT` in any letter case, a number above 999 capped at 1,000, and past 999 the card counts as full |
| `shared/artwork` | board drawing blocks fetched over the link and drawing records read back from flash (payload checked against a 16-bit CRC and a 32-bit FNV-1a hash before use) |
| `shared/safety` | CONTROL page writes from the link (offset, count and values), which arm and clear the output stage |
| `shared/servo` | the list of the values before failed runs, read back from memory that a restart leaves and from NVS (non-volatile storage) (`servo_orig_get()`): 5 magic and layout bytes, at most 8 records and the count of closed ones held to their limits, the length held to both counts, a CRC-32 (cyclic redundancy check) over the whole; anything else is no list |
| `shared/settings` | setting values and texts loaded from NVS at start-up. Each value is brought to its schema: a switch to 0 or 1, an option out of range and a Sensor SDA (serial data) pin the bus cannot use to the default, a number snapped to its step, where it has one, and clamped to its range. Sensor SCL (serial clock) is derived from Sensor SDA, not read. Each text is cut to 23 characters (the servo id prefix to 17) and terminated. Not checked here: the characters of the text (`shared/gfx` decodes them for drawing), and whether a stored value inside today's range is the one that was saved. The settings files of the card's `BENCH/SETUP` folder (`sf_parse()`): at most 32,768 bytes, read whole; line 1 `rcbench settings, format n` with n from 1 to 999, a format above 1 refused; the last meaningful line `end`, else the whole file is refused; a line of at most 120 bytes, a key of at most 15 characters, each known key once; a value taken only when the schema takes it as written (`settings_takes()`: a switch 0 or 1, an option by its English text, a number inside its range and within half a step of its step), a string in double quotes with `\"` and `\\` escapes and at most 23 bytes (`srv_pfx` 17); a refused line is skipped and kept as a line number and a code, at most 16 of them. A setting a task holds keeps its value. `sb_read()` reads only the folder's four names, into a buffer of 32,769 bytes |
| `shared/touch` | the GT911 touch controller's point list as the panel driver reads it, from the glass at 0x5D and from a device at 0x14 that answered at start-up (`touch_merge.c` merges the two; a contact from 0x14 gets a track ID with bit 7 set): count, track IDs (identifiers), x and y. The panel driver drops a frame whose count is above 5 (`TOUCH_MAX_POINTS`), and `shared/touch` clamps the count to 5 as well; x and y are clamped to the resolution the controller reports at start-up (the LCD (liquid crystal display) size when an axis reads 0 or the read fails), before rotation and mirroring; a track ID repeated in one frame is kept once; a contact that moves more than 120px (`TOUCH_JUMP_PX`, x plus y distance) in one frame becomes a release and a new press. Not checked here: a reported resolution larger than the screen, which passes coordinates beyond the screen to `shared/ui`; a reported resolution of 32,768 or more on an axis, which the driver casts to a negative `int16_t`, so `touch_map_apply` takes a size of 1 and maps every coordinate on that axis to 1 value; and the range of a track ID |
| `shared/fwupdate` | the answers to the panel's requests to GitHub: the newest testing or stable release's tag from the API's answer (`fw_release_scan_feed()`: status 200, a `Content-Length` from 1 to 1310720 bytes or the chunked coding; at most 1310720 bytes scanned, byte by byte, nothing kept but the tag under way and the highest; a JSON array of objects, at most 5 of them read; each object's own `tag_name` key exactly once, a string without escapes, `v` and then `fw_release_parse_version()` on at most 24 bytes, and its `draft` key at most once, `true` or `false`, a draft passed over; nested values and strings passed over; every bracket closed by its own kind, at most 32 levels; a `tag_name` string that is not such a tag or is over 24 bytes is passed over with its release, which counts among the 5, and with no readable no-draft release left the answer ends `FW_REL_VERSION`; a control byte in any string, or any release out of this JSON form, a draft's included, refuses the whole answer); the newest stable release's tag from a `Location` header (`fw_release_parse_tag()`: printable ASCII without space, at most 75 bytes, `https://github.com/subtilitas/rcbench/releases/tag/v` and then `fw_release_parse_version()`: MAJOR.MINOR.PATCH, digits only, each 0 to 65535 in at most 5 digits without a leading zero, then optionally `-rc` and N from 1 to 255 without a leading zero, nothing after it); a redirect's `Location` (at most 2048 bytes of printable ASCII, `https://` and one of the 3 listed hosts exactly, at most 3 redirects); the HTTP status (200, or 301, 302, 303, 307 and 308 as redirects; anything else refused); the `Content-Length` (required, above 0, not with chunked transfer, at most the slot or 4096 bytes for `SHA256SUMS`); and `SHA256SUMS` (`fw_release_parse_sums()`: at most 4096 bytes ending in a line feed, every line 64 lowercase hexadecimal digits, a space, a space or `*`, and a name of letters, digits, `.`, `-` and `_`, optionally after `./`; exactly one line for the image's name). A panel firmware image uploaded over Wi-Fi or downloaded from GitHub: refused before it is stored when it is larger than the slot (7,936KiB, 8,126,464 bytes); then the ESP image header (magic byte, chip ID of the ESP32-P4, a segment count from 1 to 16, every segment's length within the file), the application description (magic word, project name `rcbench-panel` with its terminator, a version of the form MAJOR.MINOR.PATCH or MAJOR.MINOR.PATCH-rcN), the hash flag, the appended SHA-256 over the whole image and no bytes after it. An image that fails any check is not offered for install; a downloaded one also when its SHA-256 differs from its `SHA256SUMS` line or it names another version than its release |
| `shared/webaccess` | requests to the Wi-Fi page: the `Host`, `Origin`, `Referer` and `X-Rcbench-Upload` headers (`wa_guard()`: a host part of at most 63 bytes, the panel's names in any letter case, its dotted address, port 80 or none, no IPv6 literal, `http://` only), the `Cookie` header up to the server's 1024-byte header limit, the URI (uniform resource identifier) path of a card file (percent decoding; `..`, an absolute path, a backslash, an encoded `.` or `/` that forms a traversal, NUL, a name over 255 characters and a path over 384 bytes are refused, and the path stays under the card's mount point), the access code from the form and the cookie (8 characters, compared in full), the upload's declared length, and mDNS (multicast domain name system) queries: at most 512 bytes, every label and compression pointer checked against the packet's end, at most 16 pointer hops |
| `protocols/hc05` | answer lines of an HC-05 Bluetooth module on its UART (universal asynchronous receiver-transmitter): a line held to 95 bytes, the rest dropped; `OK`, `FAIL`, `ERROR:(hh)` with 1 or 2 hex digits; `+INQ:` lines (an address of 1 to 4, 1 to 2 and 1 to 6 hex digits, a class of 1 to 6 and an RSSI of 1 to 4, any other form dropped, at most 8 devices kept); the remote device names of `+RNAME:`, cut to 31 bytes with each byte outside printable ASCII shown as `?`; the version text, cut to 23 bytes the same way |
| `protocols/rcnode` | packets from a sensor node over BLE, and on the node the CONTROL writes from any central: every packet's length fixed by its type byte, an unknown type refused, a balance phase of 3600 or more and a quality over 100 refused (and never encoded), a status's sensor state past the last refused, an info's protocol or role of 0 refused; a control write's length fixed by its operation, a RUN tag of 0, a blade count outside 1 to 12 and an rpm over 60000 refused, an operation the node's role does not take refused, an SRV_KA flag other than bit 0 and an SRV_ARM value of 0 refused, a servo state frame's panel field over 3 and arm field over 4 refused; advertising reports: each AD (advertising data) structure held to the report, a length past the end refusing the report |
| `protocols/bleuart` | advertising reports and GATT (generic attribute profile) answers from any BLE (Bluetooth Low Energy) device in range, passed in by the host stack: each AD (advertising data) structure held to the report (a length 0 ends it, a length past the end drops the rest), a 16-bit UUID (universally unique identifier) list read in pairs and a 128-bit list in 16-byte steps, names ended at their first NUL and cut to 23 bytes with each other byte outside printable ASCII shown as `?`, a report listed only when it advertises the machine's profile's service; at most 8 devices listed and 32 other addresses remembered; an event of more than 40 data bytes taken as at most 40, a notification longer than that and one on another handle or connection not passed on; a GATT answer whose token is not the step's under way dropped; only the STREAM characteristic's CCCD and the CMD characteristic's value are ever written (the ISSC profile's 1E4D and 8841, the Dial's EVENT and SCREEN, the update service's CTRL for both); the update service's DATA chunks are written by the panel's own code beside the machine; a PARAM value kept to its first 20 bytes; the stored address text read only in the form `00:0C:BF:08:19:29 P` |
| `protocols/bleota` | on a device (the M5Stack Dial, a sensor node), the CTRL and DATA writes of any central in range: a control write's length fixed by its op (BEGIN 14 bytes, HASH 18, END, ABORT and POLL 1), an unknown op refused, a HASH part over 1 refused; BEGIN refused with a code before anything is erased for another protocol version or a flag not defined, another device's kind, a size of 0 or over the slot (3,145,728 bytes on the Dial, 1,572,864 on a node), and the running version without the reinstall flag; a BEGIN while a transfer stands refused; nothing erased before a press on the device within 30s; a chunk of 5 to 244 bytes, taken only at the next offset and below the credit limit, the rest dropped and counted; nothing written before the image's first 296 bytes name the device's chip ID and its role (`bleota_head_check()`: the image magic, a segment count of 1 or more, the application descriptor's magic, the role's magic, kind and protocol after it), another chip or role refused as `E_KIND` and anything else as `E_IMAGE`; the SHA-256 of every byte written compared with BEGIN's before the boot slot is set, and ESP-IDF's own image check after it; 10s without a write, a lost link or an ABORT closes the slot and keeps the running image, except during the install, whose result decides (200,000 random writes in `test_bleota`). On the panel, the device's notifications: 12 bytes exactly, an event other than 0x81 to 0x84 refused, a FAIL code past 14 refused, a CREDIT code past 1 (the gap mark) refused, a CREDIT whose limit lies before its next offset refused |
| `protocols/dialknob` | packets between the panel and an M5Stack Dial over BLE (Bluetooth Low Energy), in both directions: each of the eleven kinds held to its exact length, 20 bytes at most; every field to its range (touch 0 to 239, battery 2,000 to 5,000mV or 0 with its flag, throttle 0 to 10,000, temperatures -40 to 125°C, pulses 0 or 400 to 2,500us, angles, steps 1 to 100, a VALUE_META's min at most its max and its step at least 1, a SCALE's travel 0 to 1,800 and its two pulse ends both 0 or 400 to 2,500us in order); reserved bits and bytes 0; a reading without its valid bit 0; text fields UTF-8 without an overlong form, a surrogate, a code point above U+10FFFF or a control character, and NUL after their first NUL; a decoded packet encodes to the same bytes (1,000,000 random packets in `test_dialknob`); the panel's turn tracker drops a repeated seq and takes a counter difference of more than 16 detents, a packet more than 300ms after the last and the first after a connect as a reference that moves nothing |
| `shared/dial` | the Guition JC3636K518C's touch and encoder as the Dial firmware reads them: each read of the CST816S as up, down with x and y, or failed (`dk518_glass_read()`); a finger count over 1 is a failed read (`cst816_lifted()`), and 2 reads in a row without a finger lift it (`DK518_UP_READS`); a failed read keeps the last state, and the 5th failed read in a row (`DK518_READ_FAILS`) ends the touch under way without a gesture, and a finger read before the glass is empty again gives HOLD alone (`dk518_still_again()`); 500ms of failed reads reset the part; 600ms of them, or 5 in a row a second time within 3,000ms, and the knob counts no detents and sends no EVENT for 1,200ms at least and until 1,000ms passed without 5 in a row (`dk518_watch_step()`); x and y above 359 are taken as 359 before the scale to 0 to 239 (`dk518_touch_scale()`); the levels of the encoder's two lines after each edge, as a pair 0 to 3 (higher bits ignored), and the edge's time: a line counts one detent after its first fall behind 3ms high without an edge, once it was low for 300us in total; a shorter spike, its bounce, its rise and a line that only stays low count nothing more (`dk518_enc_edge()`, `dk518_enc_poll()`) |

The table holds the modules detected from public-header function names
under `shared/` and `protocols/`, plus an explicit set in
`tools/security_parsers.py` for modules whose external input the naming
rule does not detect. The explicit set is empty: the CST816 and FT5x06
decoders' `_decode` functions bring `shared/touch` under the naming rule. `tools/security_parsers.py --check` compares both sets with the
table. CI (continuous integration) runs this check.

The test suite runs under AddressSanitizer and UBSan
(UndefinedBehaviorSanitizer) in CI. A crash, a read past the end of a buffer or an infinite loop
reachable from any of these inputs is a bug worth reporting.
