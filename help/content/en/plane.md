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

SERVOS PLUG INTO is the bench or a [servo node](servo.md#servo-node). CREATE writes the plane to the card.

## 2. Give each surface its servo

![A glider with its servos](view:plane-edit)

Tap a dot on the drawing, then name its servo: SCAN reads its label, SELECT shows the servos the card knows, TYPE opens the keyboard. PORT says where it is plugged in. With more servos than ports, leave the rest without one.

| Dot | Meaning |
| --- | --- |
| `+`, grey ring | no servo |
| `--`, cyan ring | a servo, no port |
| `P2` or `S4`, filled cyan | a servo and its port |
| green, amber, red | passed or free, binds, failed |

## 3. Set the angles

![The angles of each group](view:plane-edit-angles)

ANGLES sets how far the surfaces turn. Left and right share one set. TOLERANCE is how far off a surface may be and still pass, RESERVE and LENGTH are those of [AUTO end points](servo-rudder.md). SAVE writes the plane to the card.

## 4. Choose the run

![The choice of the run](view:plane-batch-runs)

BATCH is one run for every servo.

| Run | What it does |
| --- | --- |
| RUDDER AUTO | sets the end points so that every surface reaches its angles; needs the angle node |
| LIMIT RUN, SEARCH ONLY | finds whether a linkage presses against a stop, and changes nothing |
| LIMIT RUN, SEARCH+PROG | writes end points a little before the stops |
| AUTOMATIC TEST | measures speed and current |

Leave the pulses at STANDARD unless a servo needs others.

## 5. All servos to the center

![All servos to the center](view:plane-batch-center)

Keep the angle node off. One hold of 2s brings the servos to the center, slowly, one after the other. Look at the linkages: the angles count from here. A tap on a dot leaves that servo out.

## 6. Servo by servo

![Ready for GO](view:plane-batch-ready)

The card names the surface. For RUDDER AUTO, clip the angle node flat onto it, one edge parallel to the hinge. A red row says what is missing; tap it for the reason. Hold GO for 2s, then hands off.

![Which way did it move](view:plane-batch-way)

At the first RUDDER AUTO of a surface, say which way it moved, seen from behind. STOP switches every output off at once.

![Plug the next servo in](view:plane-batch-plug)

When servos without a port are left, the card says which one to plug in. The rudders come last with RUDDER AUTO, with the plane on its side.

## 7. The summary

![The summary of a batch](view:plane-sum-rauto-fail)

SUMMARY sets left against right. An angle in red is off by more than the TOLERANCE; nothing else has a verdict. Tap a row for its figures and the reason, REPEAT there runs the servo again. RESTORE under a name says that a failed run left its values in the servo: put the old ones back on SERVO > KST or HITEC.

The summary says what the batch checked. It does not say that the plane may fly.

## Later

Everything is on the card after each servo. CONTINUE BATCH goes on with one that was cut short, [LOGS](logs.md) shows every batch under PLANES. On a computer the log viewer shows the same summary in the browser: open the SD card there with OPEN FOLDER.

## Unsaved changes

![The question on unsaved changes](view:plane-edit-leave)

Until SAVE, changes are in the panel only, and a restart loses them. The home tag asks: STAY, DISCARD or SAVE. A file that was changed on the card since it was read is written over only by a hold of 2s.
