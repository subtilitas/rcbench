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
| `prn_drv` names an id no file loads | none: PRINT, Read printer and Test label end with `NO PRINTER FILE` and make no link |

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
matched none reads `NO PRINTER FILE MATCHES (n HEARD)`.

## The Driver row

| Value | Means |
| --- | --- |
| `T50M PRO V1 BUILT IN` | the built-in file drives the printer |
| `NIIMBOT B1 V2 CARD` | a card file drives it |
| `FILE ERROR E07 LINE 12` | no file of `prn_drv`'s id loads, and its card file is refused at line 12 |
| `NO PRINTER FILE` | no file of `prn_drv`'s id exists |

A tap opens the driver list ([Screens.md](Screens.md), WIRELESS: the label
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
| E15 | a job's step unknown, twice, or the data step misplaced | E31 | a 17th file or later: not read |
| E16 | no `end`, or a line after it | E32 | the file could not be read whole |

E01 to E30 are the reader's ([protocols/printers/README.md](../protocols/printers/README.md),
"Error codes"); E31 and E32 are the card folder's.

A file the reader takes can still end a job with `FILE ERROR`: a value too
large for its encoding, a checksum or length range outside the finished
frame, or a job over 120s.

## Limitations

- The driver of the bound printer is parsed again from the card when it is
  taken. A file changed on the card after the last read and refused at the
  take leaves no driver: `NO PRINTER FILE` until RESCAN FILES.
- The best-matching file in the driver list is judged from the bound
  printer's address and name only; a file that matches by an advertised
  service (`match svc`) is not put first.
- A scan's list names the files of the last read. RESCAN FILES during a
  scan is refused.
