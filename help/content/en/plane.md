---
screen: PLANE
title: Planes
order: 24
---

# Planes

SERVO > PLANE sets up every servo of a plane. It keeps which servo sits at which surface, runs the servos one after the other, writes the end points into them and shows left against right at the end. A plane has up to 16 servos.

For the angles you need the angle node, a small wireless display that lies on the surface and measures how far it turns.

## 1. Create the plane

![The planes on the card](view:plane)

NEW PLANE asks what it is, then for its name and its surfaces. For servos on the table there is SERVOS, NO PLANE.

![The questions of a new plane](view:plane-new)

SERVOS PLUG INTO is the bench or a [servo node](servo_node.md). CREATE writes the plane to the card.

EDIT PLANE on the drawing opens these questions again. RENAME there gives the plane another name; its batches stay with it. DELETE PLANE takes the plane and its batches off the card after a 2s hold; the servos' runs stay. Neither works while an output is on. When the panel says that two folders share the plane's files, a power loss cut a RENAME: copy the folder to a computer before you accept a repair of the card, then delete both names on the card. If the second one does not go, have the card checked first, then delete it. Copy the folder back under one name, `plane.csv` first.

## 2. Give each surface its servo

![A glider with its servos](view:plane-edit)

Tap a dot on the drawing, then name its servo: SCAN reads its label, SELECT shows the servos the card knows and gives a servo without a label a NEW ID, TYPE opens the keyboard. PORT says where it is plugged in: `J1-2` on the rbmod carrier, `S4` on a servo node. On a board whose pins you choose, `P2` is PROG PORT 2; [OUTPUTS](outputs.md) shows its GPIO. With more servos than ports, leave the rest without one.

| Dot | Meaning |
| --- | --- |
| `+`, grey ring | no servo |
| `--`, cyan ring | a servo, no port |
| `J1-2`, `S4` or `P2`, filled cyan | a servo and its port |
| green with a check, amber with a triangle, red with a cross | passed or free, binds, failed |

## 3. Set the angles

![The angles of each group](view:plane-edit-angles)

ANGLES sets how far the surfaces turn. Left and right share one set. TOLERANCE is how far off a surface may be and still pass, RESERVE and LENGTH are those of [AUTO end points](servo-rudder.md). SAVE writes the plane to the card.

## 4. Choose the run

![The choice of the run](view:plane-batch-runs)
![LIMIT RUN chosen, with SEARCH ONLY](view:plane-batch-runs-limit)

BATCH is one run for every servo.

| Run | What it does |
| --- | --- |
| RUDDER AUTO | sets the end points so that every surface reaches its angles; needs the angle node |
| LIMIT RUN, SEARCH ONLY | finds whether a linkage presses against a stop, and changes nothing; for every servo, with or without programming |
| LIMIT RUN, SEARCH+PROG | writes end points a little before the stops |
| AUTOMATIC TEST | measures speed and current |

RUDDER AUTO and SEARCH+PROG write the end points into the servo. Leave the pulses at STANDARD, but NARROW 760 for a tail servo with its center at 760us, which STANDARD drives into its stop, and WIDE for a Hitec servo and a run that writes.

## 5. All servos to the center

![All servos to the center](view:plane-batch-center)

Keep the angle node off. One hold of 2s brings the servos to the center one after the other, each at its own full speed: the bench cannot know where a servo stands. Keep hands and tools clear. Look at the linkages: the angles count from here. Take a linkage off first when it would press against a stop with the servo at its center. SUPPLY names the voltage the hold switches on. A tap on a dot leaves that servo out.

## 6. Servo by servo

![Ready for GO](view:plane-batch-ready)

The card names the surface. For RUDDER AUTO, clip the angle node flat onto it, one edge parallel to the hinge. A red row says what is missing; tap it for the reason ([The READY signs](servo.md#the-ready-signs)). ANGLE counts from where the node stood as the page opened, not from level. `BEING SET` at the meter ends by itself, 3s at most. Hold GO for 2s, then hands off.

![Which way did it move](view:plane-batch-way)

At the first RUDDER AUTO of a surface, say which way it moved, seen from behind. STOP switches every output off at once. A run that fails after it wrote leaves other values in the servo: RESTORE on SERVO > KST or SERVO > HITEC gives the old ones back.

On a servo node paired with this panel, APP MODE on, the hold here is the only one; look at the plane first. Without port switches on the node every servo plugged in gets the voltage. STOP on the node ends the run and sets STOP here too. With APP MODE off or older firmware, hold 2s on the node too: ACCEPT THIS PANEL once, ARM FOR ONE RUN after each hold here.

![SEARCH ONLY: both ends of this servo bind](view:plane-batch-search-binds)

![Plug the next servo in](view:plane-batch-plug)

When servos without a port are left, the card says which one to plug in. Tap PLUGGED IN, take the angle node off, and hold 2s for the center of the new one. The rudders come last with RUDDER AUTO, with the plane on its side.

## 7. The summary

![The summary of a batch](view:plane-sum-rauto-fail)

SUMMARY sets left against right. An angle in red is off by more than the TOLERANCE; nothing else has a verdict. Tap a row for its figures and the reason, REPEAT there runs the servo again. RESTORE under a name says that a failed run left its values in the servo, WITHOUT ANGLES that the angle source did not answer at the start of its LIMIT RUN or AUTOMATIC TEST.

The summary says what the batch checked. It does not say that the plane may fly.

## Later

Everything is on the card after each servo. CONTINUE BATCH goes on with one that was cut short, [LOGS](logs.md) shows every batch under PLANES. On a computer the log viewer shows the same summary in the browser: open the SD card there with OPEN FOLDER.

## Unsaved changes

![The question on unsaved changes](view:plane-edit-leave)

Until SAVE, changes are in the panel only, and a restart loses them. The home tag asks: STAY, DISCARD or SAVE. A file that was changed on the card since it was read is written over only by a hold of 2s.
