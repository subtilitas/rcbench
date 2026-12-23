# Planes

<sub>**English** · [Deutsch](Planes-de.md)</sub>

SERVO > PLANE holds the set-up of a plane: its type, how many surfaces it has,
which servo sits at each of them, the port the servo is plugged into, and the
throws of each group of surfaces. A set-up is a file on the SD card and is there
again after a restart. The screen starts no run and drives no servo.

## The list

![The planes on the card](img/plane.png)

The PLANE tile at the top of the [SERVO hub](Screens.md#servo) opens the list of
the planes on the card, by name, 5 a page. A row shows the name, the type, how
many positions have a servo, and the target. A tap opens the plane. NEW PLANE
starts a new one.

A file that does not read shows its folder's name, the line and the reason in
red. It does not open: repair or delete `plane.csv` in FILES. The screen renames
and deletes no plane; FILES does both on the plane's folder. A file of a newer
firmware opens after an update of the panel. Folders in `Planes` with a name no
plane can have are counted in a line under NEW PLANE. Without a card the list
says so, and a card put in is read at once.

## A new plane

![The types](img/plane-type.png)

![The questions of a new plane](img/plane-new.png)

1. Choose the type: GLIDER, AEROBATICS, MOTOR PLANE, DELTA, HELICOPTER, or
   SERVOS, NO PLANE for up to 4 servos on the table.
2. Tap NAME and type it. The name is the plane's folder on the card: at most 23
   characters, without those a card's file name refuses. Ä, Ö, Ü and ß count 2.
3. Choose the counts. The drawing beside them follows each tap.

   | Type | Questions |
   | --- | --- |
   | GLIDER | ailerons 1 or 2 a wing, flaps 0 to 2 a wing, airbrakes 0 or 1 a wing, tail cross, T or V, other servos 0 to 4 |
   | MOTOR PLANE | ailerons 1 or 2 a wing, flaps 0 to 2 a wing, tail cross, T or V, elevator servos 1 or 2, other servos 0 to 4 |
   | AEROBATICS | ailerons 1 or 2 a wing, elevator servos 1 or 2, rudder servos 1 or 2, other servos 0 to 4 |
   | DELTA | elevons 1 or 2 a side, rudder servos 0 to 2, other servos 0 to 4 |
   | HELICOPTER | swash plate servos 3 or 4, other servos 0 to 4; the tail rotor has one servo |
   | SERVOS, NO PLANE | how many, 1 to 4 |

4. Tap SERVOS PLUG INTO and choose the bench, for PROG PORT 1 to 4, or the bound
   [servo node](RemoteServo.md), for S1 to S9. With no node bound, BIND A SERVO
   NODE opens its entry in WIRELESS; the home tag comes back. One plane has one
   target.
5. CREATE writes the file and opens the drawing. It is grey until the plane has
   a name. A name that is on the card already is refused, in any case of its
   letters. While the file is written, the page stands still.

EDIT PLANE on the drawing opens the same page for a plane on the card. A surface
taken away keeps its servo until SAVE and has it again when it comes back before
that. The file has no place for it, so SAVE asks first and names how many
positions and groups of angles go: BACK or SAVE WITHOUT THEM. A change between
the bench and a node clears the ports; with ports set, the panel asks before
that.

## Servos and ports

![A glider with its servos](img/plane-edit.png)

Each position is a dot on the drawing. A tap chooses it; an amber ring and its
amber surface mark the choice.

| Dot | Meaning |
| --- | --- |
| `+`, grey ring | no servo |
| `--`, cyan ring | a servo, no port |
| `P2` or `S4`, filled cyan | a servo and its port |
| green, red | the result the file holds for it: passed, failed |

The card on the right belongs to the chosen position:

- SCAN waits for the QR code on the servo's
  [label](Servo.md#labelled-servos-filing). Each label read goes to the position
  shown, and the next one without a servo is chosen, until END SCAN or the last
  position. The same label again within 3s counts once. While SCAN is on, a
  label does not change the active servo. SCAN needs the scanner switched on in
  SETUP > SENSORS.
- SELECT lists the servos the card has a folder for, `Servos/<id>`, the highest
  serial first, at most 96; with more on the card the list says so. The first
  row takes the servo off.
- TYPE opens the keyboard. It starts with the prefix typed last.
- PORT lists the target's ports with the position that has each.
- ANGLES opens the throws of the position's group. A servo that moves no surface
  has a name of up to 23 characters there instead; Ä, Ö, Ü and ß count 2.
- NEXT goes to the next position without a servo or without a port.

![SCAN waits for a label](img/plane-edit-scan.png)

![The ports of the servo node](img/plane-edit-port.png)

A line under the target names what is not there: a servo node that is not the
bound one, or a port the bench does not have.

An id and a port stand at one position at a time. One that is taken is refused,
and the band names the position that has it.

## Angles per group

![The angles of each group](img/plane-edit-angles.png)

A group is all ailerons, all flaps, all airbrakes, all elevons, the V tail, the
elevators, or the rudders; the left and the right side share one set. Servos in
no plane have a set each. The values are those of [AUTO end
points](Servo.md#auto-end-points):

| Column | Range |
| --- | --- |
| UP and DOWN, LEFT and RIGHT for a rudder | 0.5° to 90.0°, more than twice the tolerance |
| TOLERANCE | 0.1° to 5.0° |
| RESERVE | 0% to 50% |
| LENGTH | 10mm to 500mm, 0 is none |

The first throw typed is taken for both directions. TOLERANCE and RESERVE start
from RUDDER AUTO's settings.

## Saving

SAVE in the footer writes the changes; until then they are in the panel only,
and the PLANE tile on the hub shows NOT SAVED. The home tag asks with unsaved
changes: STAY, DISCARD or SAVE. Another way off the screen keeps the plane and
its changes in the panel until the next visit; a restart loses them.

![The question on unsaved changes](img/plane-edit-leave.png)

The band names the plane in green for 4s once its file is on the card.

![A plane saved: the band in green](img/plane-edit-saved.png)

- A card pulled out leaves the plane in the panel. SAVE writes it once a card is
  in.
- A full or a write-protected card is named in the band. The file on the card
  stays as it was.
- A file that another hand changed on the card since it was read is not written
  over at once: STAY, READ AGAIN, or a 2s hold on OVERWRITE. When READ AGAIN
  fails, the plane and its changes stay.

The file is `Planes/<plane>/plane.csv`, at most 4,096 bytes, with a checksum in
its last line. A save writes the whole file anew: comments a person added to it
go. A save writes `plane.new` beside it, removes `plane.csv` and renames the new
file. A card that loses power between the last two steps holds the plane in
`plane.new`, and the panel reads it from there.
