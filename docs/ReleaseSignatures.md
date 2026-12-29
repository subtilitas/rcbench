# Release signatures

<sub>**English** · [Deutsch](ReleaseSignatures-de.md)</sub>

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
them (the `protocols/prnengine` row of [Input parsing](../SECURITY.md#input-parsing)).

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
([Bonding](Nodes-servo.md#bonding)). The node takes a pairing only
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
([Screens: Device images](Screens-setup.md#device-images)).
