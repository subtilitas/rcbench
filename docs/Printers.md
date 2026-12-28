# Label printer files

<sub>**English** · [Deutsch](Printers-de.md)</sub>

A printer file describes one Bluetooth LE (Low Energy, BLE) label printer
to the panel: how a scan finds it, its GATT (Generic Attribute Profile)
layout, its head, its image stream, its commands, its answers and the
steps of a job. The file is text and holds data only. Nothing in it is
executed, looked up as a symbol or used as a path. The format is
[protocols/printers/README.md](../protocols/printers/README.md); the engine
that runs a file is [protocols/prnengine](../protocols/prnengine/README.md).

The firmware carries one file, `supvan-t50m-pro.prn` for the Supvan T50M
Pro, built in. Further files go on the SD (Secure Digital) card. Without a
card only the built-in file exists: the panel keeps no printer file in its
flash.

## Printers with a file

| Printer | File | Where it comes from | Labels |
| --- | --- | --- | --- |
| Supvan T50M Pro | `supvan-t50m-pro.prn` | built in; also in the release's bundle | 15 to 48mm wide, 20 to 100mm long; the printer reports the roll; PRINTED when its labels-left count drops by 1 |
| ORGSTA S001 | `orgsta-s001.prn` | the release's bundle (PRINTER FILES) or the card | 12mm wide, the narrow layout; length and gap not measured, the file offers 12 x 30mm; PRINTED when busy goes high, then low |

The ORGSTA S001 has a 96-dot head: 12mm at 8 dots/mm. A label under
15mm wide takes the narrow layout:

| Label | QR (Quick Response) code | Under the code |
| --- | --- | --- |
| at least 75 dots wide, under 15mm | 3 dots a module, centered, 4 dots from the top; version 1 is 75 dots with its quiet zone, version 2 (an id of 21 to 23 characters) 87 dots, version 3 99 dots | DUT NAME alone in the largest face that holds it in 1 or 2 lines, else the id's prefix and serial; the test label keeps `RCBENCH` and the version |
| under 75 dots, or a code taller than the label less 28 dots | none: `LABEL TOO SMALL: PUT A LARGER ONE IN` | |

On 12 x 30mm (96 x 232 dots) version 1 sits at x 10 and the text starts
83 dots from the top: `KST_X10-` in 10x20 and `0000A` in 16x28, or `WING
LEFT` in two lines of 16x28. Both need about 20mm of label; 30mm leaves
about 90 dots free. Whether a phone or a scanner reads a code of 3-dot
(0.375mm) modules off a printed label is not known: the station checks
it on the S001.

Read printer asks for the status; paper out ends it with `NO LABEL`. The
file's print job:

1. Status (0x10) until busy is clear, 5s. Paper out ends the job with
   `NO LABEL` here and in the polls of step 5.
2. Speed 3, density 9, a lead of 8 dots.
3. The raster: 12B lines, in chunks of at most 288B, each frame written in
   pieces of at most 180B.
4. The gap search over 408 dots.
5. Status every 100ms: busy set within 3s, then clear within 15s, is
   PRINTED. Without both, the job ends SENT: no proof either way.

The S001 reports no open cover. With the cover open its status stops and
it refuses the next write (ATT, attribute protocol, error 0x0E); the file
maps both to `NO ANSWER: SWITCH IT OFF AND ON`. Not known for the S001: the ranges
of speed and density, the compressed raster type 0x07, more than one
label a job, and the length and gap of its labels (the file offers one
roll of 12 x 30mm with no gap).

## Where a file goes

| Place | What it holds |
| --- | --- |
| `BENCH/PRINTER/CONF/` | the card's printer files, `<id>.prn`, at most 16 |
| the firmware | `supvan-t50m-pro.prn`, version 1 |

- A file's name is its id and `.prn`: the file with `id niimbot-b1` is
  `niimbot-b1.prn`. Another name is E17.
- A file holds at most 8,192B, at most 256 lines of at most 120B each.
- The panel reads the folder at start and on RESCAN FILES (SETUP >
  WIRELESS > PRINTER, Driver). A file copied, changed or deleted later is
  read at the next of the two.
- FILES copies, deletes and edits files in the folder as in any other
  folder of the operator's. The folder itself stays: FILES does not
  delete or rename it. A file saved in the editor is read at the next
  start or RESCAN FILES; the editor says so after the save.
- The 17th `.prn` file and every one after it is not read: the driver list
  shows `E31: n NOT READ`. Which 16 the panel reads is the
  order the card lists them in.
- A file the card does not hand over whole is E32.

## Which file drives a printer

The bound printer's driver is the id in the setting `prn_drv`. BIND on
SEARCH writes the id of the file the scan matched; the Driver row's list
changes it. A bench bound to a printer before printer files existed has
`prn_drv` at its default, `supvan-t50m-pro`.

The panel reads a new driver's file on its logger task. A label, test
label or query asked before that file is in force waits for it and reads
CONNECTING; it then runs with the new driver. An abort ends it without a
Bluetooth action.

Of the files of one id, one drives the printer:

| Case | Driver |
| --- | --- |
| a card file of the built-in's id, its version higher | the card file |
| a card file of the built-in's id, the same or a lower version | the built-in file |
| a card file refused | the built-in file of that id, if there is one; the driver list shows the refusal |
| a card file of an id the firmware does not carry | the card file |
| `prn_drv` names an id no file loads | none: PRINT, Read printer and Test label end with `NO PRINTER FILE: SEE UPDATES` and make no link |

So a fixed file reaches the bench without a firmware release: the card
file with a higher `version` takes over, and removing it brings the
built-in file back at the next RESCAN FILES.

## What a scan lists

A scan (Scan for printer, 10s) puts each advertising device to every file
in force. A device is listed when a file's `match` lines hold for it: each
kind of line the file uses must hit at least once (`oui`, `name` or
`iname`, `svc`). The listed row names the device and the file, such as
`T0205C2608247368  T50M PRO  -55dBm`. Of several files, the one of the
highest score wins: `oui` 4, `name` or `iname` 2, `svc` 1, added per kind
that hit. Equal scores go to the built-in file, then to the card file of
the lower id in byte order.

A device no file matches is not listed. A scan that heard devices and
matched none reads `NO PRINTER FILE FITS (n HEARD): SEE UPDATES`.

## The Driver row

| Value | Means |
| --- | --- |
| `T50M PRO V1 BUILT IN` | the built-in file drives the printer |
| `NIIMBOT B1 V2 CARD` | a card file drives it |
| `FILE ERROR E07 LINE 12` | no file of `prn_drv`'s id loads, and its card file is refused at line 12 |
| `NO PRINTER FILE: SEE UPDATES` | no file of `prn_drv`'s id exists |

A tap opens the driver list ([Screens: SETUP](Screens-setup.md), WIRELESS: the label
printer): the files in force, the one that matches the bound printer best
first; the refused card files with their code and line; the card files a
built-in file outranks; the files not read; RESCAN FILES. A tap on a file
in force makes it the driver. The list shows at most 8 rows; a longer one
shows its first 7 and RESCAN FILES. The console's `print files` lists
every file ([BenchConsole.md](BenchConsole.md)).

A printer file of `roll source fixed` describes a printer that reports no
roll. Its Roll row lists the file's rolls; the one tapped is kept in
`prn_roll` as `40x30` and laid out for. The file's first roll is the
default. The row shows the roll picked; a new pick drops the roll the last
job reported.

## Printer files of a release

The PRINTER FILES row on SETUP > UPDATES > OPTIONS > Single updates >
WIRELESS DEVICE FIRMWARE ([The wireless devices](Screens-setup.md#the-wireless-devices))
fetches the label printer files of the release the panel runs: one signed text asset, `rcbench-printers-vX.Y.Z.txt`, that
holds every file of `protocols/printers/`. Its line reads
`Release 0.24.0, to BENCH/PRINTER/CONF.`; after a fetch
`0.24.0: 2 written, 1 kept, 0 failed.`, in the warning colour while a
file failed. The fetch takes the device images' download path
([Device images](Screens-setup.md#device-images)): the home network, `SHA256SUMS`, the
file of at most 65,536B and its `.sig`. The hold reads `DOWNLOADING 43%`,
then `CHECKING THE FILES`; it is grey then, while another update or image
is on its way, and when Wi-Fi did not start with the panel. While the
fetch runs the device rows' holds are grey. A download needs what a device image's needs: a home
network, the bench SAFE, no log run, no other update. A fetch also needs
the SD card.

Only a bundle whose signature verifies under the rcbench release key is
read, whatever `RCBENCH_SIGN_ENFORCE` says ([Release signatures](ReleaseSignatures.md)).
Every file in it passes the printer file reader before the first one is
written. A file goes to `BENCH/PRINTER/CONF/<id>.prn` through `<id>.NEW`;
a card file of the id is renamed to `<id>.OLD` until the new file has
its name, and gets its name back when a step fails. A fetch, and each read of
the folder at start and on RESCAN FILES, first undoes a cut: an `<id>.OLD` without `<id>.prn` gets its name back, and an
`<id>.NEW` is removed. While a fetch works in the folder, the whole read waits: no
recovery, no walk and no file read. The panel keeps the index it has and
reads the folder on the first frame after the fetch ends. The same holds
for the driver's read of its file. FILES and the web file manager answer
`BUSY` (HTTP 423) for a call in the folder while a fetch or the folder
read works in it; a fetch or a folder read waits for their calls to end.
Nothing waits in a loop: the fetch, the folder read and the driver's read try again on a later frame. An `<id>.OLD`
that cannot be read or renamed stays as it is: the fetch writes nothing
for that id, counts it as failed and the band says `<id>.OLD kept, not
written over: rename it to <id>.prn.` A file is written
only when the card holds no file of that id or one of a
lower `version`. A card file of the same or a higher version stays; a
card file the reader refuses stays too, so a file being edited is not
replaced. Files of other ids stay. A second fetch of the same release
writes nothing.

A fetch that writes nothing shows its code on the row's line and the band
says `Printer files: nothing written (B13): not signed by the release
key`:

| Code | Cause |
| --- | --- |
| `Dnn` | the download ended without the file: `nn` is the job's end, its words those of UPDATES' download |
| `S01` | no SD card, or the folder could not be made |
| `B01` | the bundle is empty or over 65,536B |
| `B02` | not a bundle of form 1 |
| `B03` | the bundle names another release |
| `B04` | a `file` line out of its form |
| `B05` | no file, or over 16 files |
| `B06` | an id on two `file` lines |
| `B07` | a `begin` line missing or out of order |
| `B08` | a file's block out of its form |
| `B09` | a file's SHA-256 differs from its line |
| `B10` | the printer file reader refuses a file: its id, `E07 LINE 12` |
| `B11` | a file's `version` differs from its line |
| `B12` | no `end-bundle`, or bytes after it |
| `B13` | the release has no signature for the bundle |
| `B14` | the signature does not match the release key |

The card's part runs on the task `prnfetch`
([Performance: Stacks](Performance.md#stacks)). No output changes state for
a fetch.

## Error codes

A refused file shows its code and its line. Line 0 is the file as a
whole.

| Code | Cause | Code | Cause |
| --- | --- | --- | --- |
| E01 | empty, or over 8,192B | E17 | id is not the file's name |
| E02 | a byte outside the set | E18 | frag over `mtu_min` - 3 |
| E03 | a line over 120B | E19 | a speed table out of order |
| E04 | over 256 lines | E20 | no `match` line |
| E05 | no `rcbench printer, format 1`, or a higher format | E21 | `dot0` not at right angles to `feed` |
| E06 | unknown key or sub-key | E22 | `{data}` missing, twice, or outside a frame |
| E07 | a value out of its range or form | E23 | `rows` with `chunk` or `compress lzma_lit` |
| E08 | a key twice | E24 | a step whose lines do not fit together |
| E09 | a required key missing | E25 | `relink` to a step not in the print job |
| E10 | over 16 templates, or a template over its tokens | E26 | `abort` range not in the print job's order |
| E11 | an unknown placeholder or encoding | E27 | `roll source` without its rolls or fields |
| E12 | a range that cannot lie inside its frame | E28 | over 8 answers, 24 fields, 12 errors or 24 steps |
| E13 | a field past its answer's min | E29 | a name with a character outside its set |
| E14 | an unknown template, field or variable | E30 | a table over its capacity |
| E15 | a job's step unknown, twice, the data step misplaced, or `else SENT` before it | E31 | a 17th file or later: not read |
| E16 | no `end`, or a line after it | E32 | the file could not be read whole |

E01 to E30 are the reader's ([protocols/printers/README.md](../protocols/printers/README.md),
"Error codes"); E31 and E32 are the card folder's.

A file the reader takes can still end a job with `PRINTER FILE BAD: LOAD IT AGAIN`: a value too
large for its encoding, a checksum or length range outside the finished
frame, or a job over 120s.

## Limitations

- The driver of the bound printer is parsed again from the card when it is
  taken. A file changed on the card after the last read and refused at the
  take leaves no driver: `NO PRINTER FILE: SEE UPDATES` until RESCAN FILES.
- The best-matching file in the driver list is judged from the bound
  printer's address and name only; a file that matches by an advertised
  service (`match svc`) is not put first.
- A scan's list names the files of the last read. RESCAN FILES during a
  scan is refused.
- A PRINT that ends SENT (no proof) reads PRINTED on the card, as one with
  proof does.
- A label under 75 dots wide is refused (`LABEL TOO SMALL: PUT A LARGER ONE IN`); the T50M
  Pro's file holds its rolls to 15mm and more.
