---
screen: none
title: Settings backup and card format
order: 61
---

# Settings backup

The panel keeps its settings in NVS (non-volatile storage) on its own flash. A full flash erases them, and the bindings of the Dial, the nodes and the IMU with them. The settings backup keeps copies on the card, in `BENCH/SETUP`, as text files a person reads and edits.

## Save settings and Load settings

Two rows at the end of [SETUP > SD CARD](setup.md#sd-card):

![SD CARD at the end of its list](view:setup-card-backup)

| Row | What a tap does |
|---|---|
| Save settings | writes the saved settings as `BENCH/SETUP/SETTINGS.TXT`, replacing the one there. The row reads `WRITING`, `WRITTEN`, `CARD FULL` or `FAILED, CODE n`. It takes no tap without a card, and none while SAVE is offered: the file holds what the panel keeps, not an edit. |
| Load settings | opens BACKUP. It takes no tap while ARMED. |

## The automatic copies

Each time the panel writes its settings to NVS with a card in, it also writes a copy: `AUTO1.TXT` is the newest, `AUTO2.TXT` and `AUTO3.TXT` the two before it. A copy is written whole under `AUTO.TMP` first, and only then do the others move on, so a full card leaves the copies as they were. A copy that does not reach the card shows once in the alert band, `The copy of the settings was not written: the card is full. Delete files in FILES.` or `The copy of the settings was not written. Insert the card again (code n).`; the next failure shows again after a copy that worked. A failed copy is no error of the bench: outputs, supply and ARMED stay as they are. While BACKUP shows, a copy waits and is written when BACKUP is left.

## BACKUP

![BACKUP with the newest copy chosen](view:setup-backup)

- Each file shows its date and the panel version that wrote it. `date not known`: the panel's clock was not set; the panel sets it only from the network.
- Tap a file to choose it. HOLD 2s TO LOAD loads it; a release before 2s shows `Hold 2s to load the settings file.` The hold takes no press while ARMED.
- BACK or the home tag returns to SD CARD.
- A card pulled or swapped while BACKUP shows clears the list and the choice. A file written again after you chose it loads nothing: `The settings file changed on the card: choose again.` shows, and the list is read again.

Loading replaces every setting: the file's value, or the default where the file has none. The values take effect at once and are written to NVS when the bench is idle. The answer lists each line the panel refused, with its line number, key, code and reason:

![A hand-edited file loaded, three lines refused](view:setup-backup-loaded)

| Code | Reason |
|---|---|
| 1 | not key = value |
| 2 | unknown key |
| 3 | key given twice: the first line counts |
| 4 | value not readable: not a number, no option, not ON or OFF, a string without quotes |
| 5 | out of range, or a pin the setting does not take |
| 6 | text too long: over 23 bytes |
| 7 | follows another: `sns_scl` follows Sensor SDA |
| 8 | in use, kept |

A file without `end` as its last line is cut short and loads nothing: `refused: code 6`. A file of a newer format reads code 5.

## The offer at start

A panel that starts with nothing but the defaults reads the card's newest file. If it holds other settings, BACKUP opens over the [menu](overview.md) once the bench is SAFE, with that file chosen. HOLD 2s TO LOAD loads it; SKIP or the home tag returns to the menu. No automatic copy is written before the offer is answered.

![The offer at start](view:setup-backup-offer)

## Not in the file

The Wi-Fi home network and its password, HOTSPOT PASSWORD and ACCESS CODE stay out: a card is read on every computer it goes into, and a loaded file must not switch the access code off. Set them again on [Wi-Fi](wifi.md) after a full flash.

## Editing a file

| Line | What it is |
|---|---|
| `rcbench settings, format 1` | the first line: the file's format |
| `Panel: 0.24.1` | the panel version that wrote it |
| `Written: 2026-12-28 14:05:33 UTC` | its date, `not known` without a set clock |
| `pack_cells = 6  # Cells, 1 to 14S` | a setting: key, value, and a comment with its name and range |
| `theme = DARK  # Theme: DARK, LIGHT` | a choice, by the English text of its option |
| `srv_dut = "SERVO"` | a string, in double quotes |
| `end` | the last line |

One line a setting, `<key> = <value>`; `#` starts a comment. A number as written, a switch `ON` or `OFF`, a choice the English text of its option, a string in double quotes. Keep the last line, `end`.

## Format card

The last row of [SETUP > SD CARD](setup.md#sd-card) erases the card and gives it a new file system: FAT32 on a card up to 32GB, exFAT from 64GB. A card up to 2GB becomes FAT16.

![FORMAT CARD with what is on the card](view:setup-format)

1. Read what is on the card. A card the panel cannot read shows no numbers.
2. To keep the files, tap WI-FI: DOWNLOAD FIRST and download the whole card as one ZIP file.
3. Hold HOLD 2s TO FORMAT for 2s. A release before 2s erases nothing.
4. Leave the card in and the panel switched on until `Formatted:` shows.

The line over the buttons says why the hold takes no press: ARMED, a supply on, a run being logged, an open programmer, an update, a file being written, or an open download.

![The hold shut by a download](view:setup-format-held)

The panel's settings and the count of the servo labels stay. SETUP > UPDATES fetches the printer files again. The old files are not overwritten: a recovery program may still find them.

![A write failed](view:setup-format-failed)

After `Stopped:` the card is erased and not formatted. Insert it, tap RESCAN and format it again. If the same message returns, use another card.

## Related pages

- [Setup](setup.md)
- [Wi-Fi](wifi.md)
- [Files](files.md)
