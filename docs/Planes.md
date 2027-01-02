# Planes

<sub>**English** · [Deutsch](Planes-de.md)</sub>

![A glider on the panel: every servo is a dot at its surface](img/plane-edit.png)

A plane has up to 16 servos. Each has to turn its surface by the right angle
and must not press against a stop. PLANE does that for the whole plane: it keeps
which servo sits where, runs the servos one after the other, writes the end
points into them and shows left against right at the end.

**What you need:**

- the RCbench with an SD memory card in the panel;
- the plane with its servos built in. They plug into the programming port (J1), 4 at
  a time. It always gives 5V;
- only if you want to set angles: the [angle node](Nodes-angle.md), a small add-on
  device that lies on the surface and measures how far it turns.

The RCbench writes end points into servos of KST, Chaservo and Hitec. It finds the
stops of any servo. As an extra, a [servo node(9x)](RemoteServo.md) takes 9 servos at
a time.

Before you plug a servo in:

- unplug the plane's own battery, and take the propeller off or unplug the motor
  controller from the motor;
- take the servo leads out of the receiver. The RCbench alone feeds and moves the
  servos.

The next ten steps go from the plane to servos that are set. Behind them,
[In detail](#in-detail) has every rule, limit and file.

## From the plane to the set servos

### 1. Create the plane

![The types](img/plane-type.png)

SERVO > PLANE lists the planes on the card. Tap NEW PLANE and choose what it is.
For servos on the table there is SERVOS, NO PLANE.

![The questions of a new plane](img/plane-new.png)

Tap NAME and type it. Answer how many ailerons, flaps and so on it has: the
drawing follows each tap. SERVOS PLUG INTO stays at ON THE BENCH, which is the
RCbench; with a servo node you choose the node there. CREATE writes the plane to the card and opens its drawing.

### 2. Give each surface its servo

![A glider with its servos](img/plane-edit.png)

Every servo is a dot on the drawing. Tap a dot, then name the servo that sits
there, in one of three ways:

- SCAN reads the QR code on the servo's
  [label](Servo.md#labelled-servos-filing). The next dot without a servo is
  chosen by itself, so you go through the plane label by label.
- SELECT shows the servos the card knows. Its row NEW ID gives a servo without a label the next id.
- TYPE opens the keyboard.

![SCAN waits for a label](img/plane-edit-scan.png)

The id is how the RCbench finds the servo's earlier runs again. NEXT goes to the
next dot that lacks something.

### 3. Say where each servo is plugged in

PORT gives the chosen servo its place: J1-1 to J1-4 on the programming port, from
left to right, or S1 to S9 on the servo node. The dot then shows it. If J2-1 is
assigned on [OUTPUTS](Screens-setup.md#outputs), J1-4 does not work. With more servos
than places, leave the rest without one: the RCbench asks for them later, in step 8.
An RCbench without the carrier calls the places `P1` to `P4`.

### 4. Set the angles

![The angles of each group](img/plane-edit-angles.png)

ANGLES sets how far the surfaces have to turn. Left and right share one set, so
the two ailerons get the same angles. Type the angle up and the angle down, for a
rudder left and right. TOLERANCE is how far off a surface may be and still pass.
SAVE writes the plane to the card.

### 5. Choose what is to be done

![The choice of the run](img/plane-batch-runs.png)

Tap BATCH. A batch is one run for every servo of the plane.

| You want | Choose |
| --- | --- |
| every surface to reach its angles | RUDDER AUTO, with the angle node |
| to know whether a linkage presses against a stop, and change nothing | LIMIT RUN, SEARCH ONLY |
| end points a little before the stops, without the angle node | LIMIT RUN, SEARCH+PROG |
| speed and current of each servo | AUTOMATIC TEST; not on J1, because its 5V are fixed |

RUDDER AUTO and SEARCH+PROG write the end points into the servo itself. The other two
write nothing.

You set no voltage for the center, RUDDER AUTO and LIMIT RUN: they feed every servo with
5.0V, one for high voltage too. AUTOMATIC TEST runs at 4.8V and 6.0V and then from 5.0V
down, on a servo node and on an RCbench without the carrier, and every servo plugged in
gets that. If one of
them must not have 6.0V, switch off `Step 6.0V` in SERVO > TEST > OPTIONS before you
start, or leave that servo unplugged and without a PORT.

Leave the pulses at STANDARD but for two kinds of servo. A tail servo with its center at
760us needs NARROW 760: STANDARD drives it into its stop. A Hitec servo needs WIDE for a
run that writes. One batch has one choice for all its servos ([Runs and
pulses](#a-batch)). START A NEW BATCH.

### 6. Bring every servo to its center

![All servos to the center](img/plane-batch-center.png)

Leave the angle node off here, and see that every surface can move. Hold the button
for 2s. The servos go to the center one after the other, each at its own full speed: the
RCbench cannot know where a servo stands, so it cannot start slowly. Keep hands and tools
clear of every surface. Then look at the linkages: the angles count from where the
surface stands here.

Take a linkage off the servo arm first when the surface would press against a stop with
the servo at its center. Put it back once the servo stands there.

SUPPLY names the voltage that the hold switches on, 5.0V here. On a servo node(9x) paired with the
panel, APP MODE on, this hold is the only one, here and in the steps 7 and 8. The servos
then move with nobody beside them: look at the plane before each hold. With APP MODE off or
older firmware the node asks on its own screen too
([A plane on a servo node](#a-plane-on-a-servo-node)).

### 7. Run servo by servo

![Ready for GO](img/plane-batch-ready.png)

The card names the surface that is next. For RUDDER AUTO, clip the angle node flat onto
it, one edge parallel to the hinge. A red row says what is missing; tap it for the
reason. When none is red, hold GO for 2s, then hands off. Before an AUTOMATIC TEST,
SUPPLY names every voltage of the run.

![Which way did it move](img/plane-batch-way.png)

At the first RUDDER AUTO of a surface the RCbench moves it a little and asks which
way it went. Answer as seen from behind.

![A pass, and where the node goes](img/plane-batch-pass.png)

The result says PASS, or what happened and what to check. Where an error of the
RCbench is behind it, a line between them names its site, `ERROR LINK`; the
batch's file keeps the number of the reason alone. Then the card names the
surface the node goes to next. Below it TRAVEL USED says how much of the servo's travel
the angles of this surface use. Under 80% it gives two ways out: a shorter servo arm or
a longer rudder horn, each with its factor. Change one of them, then tap REPEAT
([Travel used](Servo.md#travel-used)). STOP switches every output off at once, whenever it is
pressed. A run that fails after it wrote leaves other values in the servo: the card says
so. RESTORE on SERVO > KST, or SERVO > HITEC for a Hitec servo, gives the old ones back.

### 8. Plug in the next servos

![Plug the next servo in](img/plane-batch-plug.png)

When servos without a port are left, everything is off and the card says which servo to
plug in. The first port is marked for a servo without one: J1-1 on the rbmod carrier,
`P1` on another board. Choose the port, unplug the servo there, plug the new one in and tap PLUGGED
IN. Take the angle node off: the new servo goes to its center with a 2s hold of its own.
After that, go on as in step 7. The rudders come last with RUDDER AUTO: lay the plane on
its side for them, as the card says.

### 9. Read the summary

![The summary of a batch](img/plane-sum.png)

SUMMARY sets left against right. The headline is green when every servo has passed, or
is free of stops after SEARCH ONLY. An angle in red is off by more than the TOLERANCE. A
servo that still holds the values of a failed run has RESTORE under its name; one whose
angle source did not answer has WITHOUT ANGLES. The line
at the bottom names what to do next. Tap a row for all of its figures; REPEAT there runs
that servo again.

The summary says what the batch checked. It does not say that the plane may fly:
try the surfaces with your transmitter before you do.

### 10. Look at it later

Everything is on the card after each servo. A batch cut short goes on with
CONTINUE BATCH. LOGS on the panel shows every batch under PLANES.

On a computer, open the [log viewer](https://subtilitas.github.io/rcbench/logs/)
in a browser, tap OPEN FOLDER and choose the SD card. It shows the same summary,
and each servo's run by a click. On a phone, pick the plane's `plane.csv`, its
`batch_NNN.csv` and the run files together with OPEN FILE. The files stay on your
device.

## In detail

Each part below holds the rules behind the steps.

## The list

![The planes on the card](img/plane.png)

The PLANE tile at the top of the [SERVO hub](Screens-bench.md#servo) opens the list of
the planes on the card, by name, 5 a page. A row shows the name, the type, how
many positions have a servo, and the target. A tap opens the plane. NEW PLANE
starts a new one.

A file that does not read shows its folder's name, the line and the reason in
red. It does not open: repair or delete `plane.csv` in FILES. A file of a newer
firmware opens after an update of the panel. Folders in `Planes` with a name no
plane can have are counted in a line under NEW PLANE. Without a card the list
says so, and a card put in is read at once.

## A new plane

| Type | Questions |
| --- | --- |
| GLIDER | ailerons 1 or 2 a wing, flaps 0 to 2 a wing, airbrakes 0 or 1 a wing, tail cross, T or V, other servos 0 to 4 |
| MOTOR PLANE | ailerons 1 or 2 a wing, flaps 0 to 2 a wing, tail cross, T or V, elevator servos 1 or 2, other servos 0 to 4 |
| AEROBATICS | ailerons 1 or 2 a wing, elevator servos 1 or 2, rudder servos 1 or 2, other servos 0 to 4 |
| DELTA | elevons 1 or 2 a side, rudder servos 0 to 2, other servos 0 to 4 |
| HELICOPTER | swash plate servos 3 or 4, other servos 0 to 4; the tail rotor has one servo |
| SERVOS, NO PLANE | how many, 1 to 4 |

![A motor plane with every surface asked for](img/plane-motor.png)
![An aerobatic plane](img/plane-aero.png)
![A delta](img/plane-delta.png)
![A helicopter](img/plane-heli.png)
![Servos on the table](img/plane-table.png)

- **The name** is the plane's folder on the card: at most 23 characters, without
  those a card's file name refuses. Ä, Ö, Ü and ß count 2. CREATE is grey until
  the plane has one. A name that is on the card already is refused, in any case of
  its letters.
- **SERVOS PLUG INTO** gives the plane one target: the bench, or the bound
  [servo node](RemoteServo.md). With no node bound, BIND A SERVO NODE opens its
  entry in WIRELESS; the home tag comes back.
- While the file is written, the page stands still.

EDIT PLANE on the drawing opens the same page for a plane on the card. A surface
taken away keeps its servo until SAVE and has it again when it comes back before
that. The file has no place for it, so SAVE asks first and names how many
positions and groups of angles go: CANCEL or SAVE WITHOUT THEM. A change between
the bench and a node clears the ports; with ports set, the panel asks before
that.

![EDIT PLANE of a plane on the card](img/plane-edit-page.png)

### Another name, and off the card

- **RENAME** opens the keyboard with the plane's name. The rules are those of a
  new plane: a name that is on the card already is refused, in any case of its
  letters. The plane keeps its batches, and LOGS shows them under the new name.
  Changes have to be saved first.
- **DELETE PLANE** asks on a card that names the plane, and wants a 2s hold
  there. `plane.csv` and every batch of the plane go for good. The servos' own
  folders and their runs stay. A file that a person put into the plane's folder
  stays too, and the folder with it.

![The question before a plane goes](img/plane-edit-page-delete.png)

Both are refused while the bench is ARMED or an output is on, and while a
batch's result is not on the card yet. A card that holds another plane of the
same name keeps it: open that one from the list first. FILES renames and deletes
a plane's folder as well.

## Servos and ports

A cyan ring and a cyan surface mark the position chosen.

| Dot | Meaning |
| --- | --- |
| `+`, grey ring | no servo |
| `--`, cyan ring | a servo, no port |
| `P2` or `S4`, filled cyan | a servo and its port |
| green with a check, amber with a triangle, red with a cross | the result the file holds for it: passed or free, binds, failed |

The card on the right belongs to the chosen position:

- SCAN goes on until END SCAN or the last position. The same label again within 3s
  counts once. While SCAN is on, a label does not change the active servo. SCAN needs
  the scanner switched on in SETUP > SENSORS.
- SELECT lists the servos the card has a folder for, `Servos/<id>`, the highest
  serial first, at most 96; with more on the card the list says so. The first
  row takes the servo off.
- NEW ID, the second row of that list, gives the chosen position the next id. Its prefix is ID
  PREFIX of SERVO, its serial one over the highest that a folder in `Servos` or a servo of this
  plane has, as [NEW ID of SERVO](Servo.md#labelled-servos-filing) counts. The tap writes the empty
  folder `Servos/<id>`, and BATCH is grey until the card has answered; SAVE writes the id into
  the plane. The active servo stays the one it was.
- TYPE starts with the prefix typed last. OK writes the empty folder `Servos/<id>` where there is none,
  so the id is in SELECT from then on and no NEW ID repeats it. A scanned id gets its folder the same way.
- PORT lists the target's ports with the position that has each.
- Both lists stand over the half of the drawing the chosen position is not in, so its dot stays in sight.
- ANGLES opens the throws of the position's group. A servo that moves no surface
  has a name of up to 23 characters there instead; Ä, Ö, Ü and ß count 2.
- NEXT stops at a position without a servo or without a port. With the one shown the only one left,
  the button is grey and reads `ONLY THIS ONE IS OPEN`.

![The ports of the servo node](img/plane-edit-port.png)

The bench's list writes a name of up to 20 cells in 10 x 20. With a longer one in the
list, `QUERRUDER RECHTS AUSSEN` has 23, all its names are in 8 x 16 beside their ports.

A line under the target names what is not there: a servo node that is not the
bound one, or a port the bench does not have.

A port reads `S4` on a servo node and `J1-2` on the rbmod carrier. On a board
whose pins are chosen it reads `P2`: PROG PORT 2, whose GPIO is on
[OUTPUTS](Screens-bench.md#port-names). While the version of the carrier is not
read, its ports read as on every screen by their wire, `GPIO 13`. The plane's file always holds the number of the link, `P1` to `P4`: on the carrier
P n is J1-(5 - n), so `P1` is J1-4 ([Carrier: Connectors J1 and J2](Carrier.md#connectors-j1-and-j2)).

An id and a port stand at one position at a time. One that is taken is refused,
and the band names the position that has it.

A port of the bench that cannot give the pulse has the reason in amber under it, and can be
chosen all the same: the plane is stored, and a batch refuses to run on that port. On the
rbmod carrier J1-4 reads `PWM SLICE IN USE` while J2-1 carries a PWM output, and every
port `IOMCU TOO OLD` with an IOmcu older than protocol 4.48. On a board wired by hand a
port reads `PORT WITHOUT A PIN` or `NOT ON SERVO PWM`.

## Angles per group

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

## A batch

BATCH in the footer of the drawing runs every servo of a saved plane, one after
the other: PROG PORT 1 to 4 for a plane that plugs into the bench, S1 to S9 for
one [on a servo node](#a-plane-on-a-servo-node).

One kind of run is chosen for the whole batch:

| Run | What it does | Who takes part |
| --- | --- | --- |
| RUDDER AUTO | sets the end points so that each surface reaches its angles ([AUTO end points](Servo.md#auto-end-points)); measures with the [angle node](Nodes-angle.md) | the surfaces; a servo without one is skipped by name |
| LIMIT RUN | finds where each servo binds ([LIMIT RUN](Servo.md#installed-mechanical-limit)); SEARCH ONLY writes nothing, SEARCH+PROG writes the end points | SEARCH ONLY: every servo; one that answers no programmer is searched from PULSE MIN to PULSE MAX. SEARCH+PROG: KST, Chaservo and Hitec |
| AUTOMATIC TEST | speed, current and voltage steps | every servo; not on a carrier whose ports have 5V fixed; on a servo node with STANDARD pulses |

![LIMIT RUN chosen, with SEARCH ONLY](img/plane-batch-runs-limit.png)

One choice of pulses holds for every servo of the batch, whatever SERVO is set
to:

| Pulses | PULSE MIN / CENTER / MAX | For |
| --- | --- | --- |
| STANDARD | 1000/1500/2000us | analog and digital servos, 50Hz |
| NARROW 760 | 660/760/860us | tail servos with a center of 760us |
| WIDE | 800/1500/2200us | servos whose range lies past 1000 to 2000us; a Hitec servo needs it for a run that programs |

The choice is stored with the batch. PULSE names it before every hold, in amber
when it is not STANDARD: pulses made for another servo drive this one into its
stop. RUDDER AUTO drives 1000 to 2000us and does not go with NARROW 760. For a
plane with one narrow tail servo, leave that servo out by a tap on its dot. Then
run it in a LIMIT RUN or an AUTOMATIC TEST batch of its own with NARROW 760 and the
others left out. The two helicopter types of SERVO are not in this choice.

START A NEW BATCH gives it the next number, 001 to 999. CONTINUE BATCH
goes on with the last one where it stopped.

### Before the first servo

One 2s hold brings the servos to PULSE CENTER, one port after the other, one pulse at a
time; then every output is off. The first pulse is PULSE CENTER itself, as nothing tells
the bench where the servo stands: the servo goes there at its own speed. The ramp of the
runs starts from there. PORT names the ports of the hold and
SUPPLY the voltage it switches on: 5.0V, or the rail as it is measured where the bench
switches no supply. A tap on a dot leaves that servo out before it gets a pulse, a
second tap takes it in again; a servo without a port can be left out here as well. ONLY
ONE SERVO and then a tap on a dot runs that servo alone and leaves the others out. With one
servo left the button is gone; a tap on another dot takes that servo in again. PORT writes the
ports of one connector of the carrier as `J1-1/2/3/4`.

PORT is red, and the hold grey, while one of its ports gives no pulse: J2-1 of the
carrier shares PWM slice 0 with J1-4, the IOmcu is older than protocol 4.48, or on a
board wired by hand the port has no pin or is not on SERVO PWM. After
a change of the port the meter's row is red with `BEING SET` for 3s at most, while
the INA3221's channel is set for it; the hold is grey until it is over.

A servo that draws less than 20mA all the way, or more than 150mA at rest, is
named: REPEAT, SKIP, or go on after a look at it. On the carrier the 5V reaches every
slot of J1 and the pulse one of them, so the card asks for the slot first:
`Is the servo in the right slot, J1-1, and the right way round?` The servos behind it wait for
a new hold.

When the last batch had a servo plugged in at another port than the plane says,
the panel first asks to plug it in as drawn. It names the ports it drives next, each
with its position and its servo, and another one before its own turn. No such port is
driven before PLUGGED IN AS DRAWN, and the question comes again until then, also in a
new batch and before a servo is run again from the list at the end. A port counts from
the moment the panel names it for a plug, so a power loss before PLUGGED IN is covered.
When the file of the last batch is gone or not
readable, it names every port, and the pulses have to be chosen on the page of
the runs first.

From the hold to its last port, the panel's link to its IOmcu lost or a fault on
the band ends the row in the frame that shows it. A meter silent for more than 120ms between
two ports ends it too. All outputs go off, and the reason names the link, the
fault or the meter. The rest waits for a new hold. GO's start on a node port ends
the same way, up to the first pulse. A fault or a missing link that stood before
the hold does not end the first start. The control task counts each loss of the
link and each new fault, so one that is over before the next frame of the panel
ends the start as well. The link is polled every 50ms and the faults are read
every 500ms, every 50ms while the band shows HWSTOP: a fault that stands for
500ms is seen, one that comes and goes between two reads is not. START on SERVO NODE > TEST's own tab is watched the same way until
its rail and ports are on.

### The center set by hand

FINE CENTER is not in the panel's images: which way a KST or Chaservo servo turns when its
NEUTRAL changes is not measured. `SERVO_FINE_KST_SIGN` in `servo_fine.h` closes it, and no batch
shows the step. With the direction known it works as follows.

After CENTER's row each surface has the step right before its own RUDDER AUTO: FINE CENTER with the
angle node off, then the node on and the run, then the node off and the next surface. A rudder's
comes with the plane on its side. It is for each KST or Chaservo servo at a programming port of the
bench or at a port of the plane's servo node. It needs STANDARD pulses, and on the bench a supply that
the bench switches. A servo plugged in later has it in place of CENTER.

1. Everything is off. STANDS STRAIGHT leaves the servo as it is. The 2s hold switches the supply on
   for every servo plugged in, on a node with port switches for this one alone, and brings this one to
   PULSE CENTER at full speed.
2. The servo holds. Set the linkage by hand, and the rest with `-` and `+`: 2us a tap, 8 steps a second
   while held, 40us at most each way.
3. The 2s hold writes the pulse as the servo's new center and reads it back. Hands off: the servo's
   power goes off and on twice.
4. The servo holds PULSE CENTER with its new center. STANDS STRAIGHT goes on, ADJUST goes back to `-`
   and `+`, and a 2s hold brings the old center back: the one this run read first, not the one it wrote
   last. In a run started anew that is the center the run before left.

All outputs go off at each end, also after STANDS STRAIGHT. The page then reads SWITCHING OFF, and
EVERYTHING IS OFF once that is read. On a servo node that is: SAFE, the rail off and under 3.0V, no
port on. What still reads on after 2s is named, POWER IS ON, with what to do; after a lost link the
page reads POWER NOT READ, and the node switches off by itself.

These end the step by themselves: 10min without a touch, with the last 60s counted down; more than
1.0A for 1500ms; 3.0A in one sample; a pulse that the IOmcu does not take for 300ms, on a servo node
400ms; and what ends every run.

On a servo node paired with the panel the hold on the panel is the only one. The start stands as long as
the run goes: the panel confirms it every 5s, and without that the node switches off after 30s. The node's
own stall stop is set to 3.0A for 400ms for this run, in place of 1.0A for 400ms, since a person pushes at
the linkage; the 1.0A for 1500ms are judged on the panel.

A write cut between the two registers of the center leaves a value that is not known. FINE CENTER and
CENTER of a batch then do not start on that port, whatever servo is on it. On SERVO, tab KST: READ ALL,
then RESTORE, or discard the record ([An interrupted write](ServoProgrammer.md#an-interrupted-write)).

A run that is stopped behind its write leaves the new center in the servo. RESTORE on SERVO, tab KST,
brings the old one back, and the batch then counts the servo as unchanged. A new center opens a PASS of that surface again.

RUDDER AUTO changes the travel, and with it the place of a servo whose center is off PULSE CENTER. In
the simulation its last check fails with reason 316 from about 16us on, at goals of 20° and 18° and a tolerance of
0.5°; on a servo this is not measured. REPEAT then opens this step again.

### Servo by servo

- SUPPLY names what the hold switches on, for every servo plugged in, since they share
  the supply. An AUTOMATIC TEST has its voltages there in the order of the run:
  `4.8/6.0/5.0-3.0V` are the steps 4.8V and 6.0V and then the brown-out test, down from
  5.0V. A position with a `supply_v` of its own in `plane.csv` runs at that one voltage.
  When the voltages change under the finger, the hold ends.
- A supply that is already on at another voltage is named in amber, `5.0V (7.4V ON)`:
  the hold sets it to the first voltage of the run. Where the bench switches no supply,
  SUPPLY shows the rail as it is measured.
- When a servo plugged in has a `supply_v` of its own that is lower than the highest
  voltage of an AUTOMATIC TEST, and that is over 5.0V, SUPPLY is red with its port, and
  GO does not start. A skipped servo that is still plugged in counts too. There are
  three ways out: unplug the servo, clear its PORT and go on with CONTINUE BATCH; change
  its `supply_v`; or switch off `Step 6.0V`.
- Above 6.0V SUPPLY is amber and names the ports of all servos plugged in: only servos
  for high voltage (HV) take that.
- The first run of a position moves the servo by at most 100us and asks UP or
  DOWN, LEFT or RIGHT for a rudder, seen from behind. The answer is stored with
  the plane once the run has passed. After a STOP, a FAIL or an error the next run
  asks again. Without an answer the run ends after 30s.
- DIRECTION names the stored answer before the hold, and a PASS names what the surface
  reached and which way each pulse moves it. When that is wrong, ASK
  DIRECTION AGAIN, or ASK DIRECTION before the hold, drops the answer and the PASS that came by
  it. Both show only while an answer is stored.
- A later run compares its first move with that answer. When the surface did not
  move, moved about the other axis of the node, or went the other way, the run
  ends before anything is written.
- Every run finds the hinge line by its first move and reads the angle about it from
  there on. The node's axis next to it, X or Y, is stored with the answer. NODE AXIS and
  NODE SIGN of SETUP > WIRELESS > ANGLE NODE stay as they are.
- A run whose first move shows no usable line ends before anything is written and says why:
  [where the node sits](#where-the-node-sits).
- READY's ANGLE counts from where the node stood as the page opened, not from level:
  `-1.0° FROM START`, from 10° on without a decimal. The run takes its own zero at PULSE CENTER.
- LIMIT RUN and AUTOMATIC TEST go without angles when the angle source of SERVO, an AS5600 for
  example, is switched on and does not answer at the start of a servo. READY then has the row ANGLE
  in amber, `NO READING`; the run, its result and SUMMARY say `WITHOUT ANGLES`. Each servo is judged
  anew. A source that is lost during a run ends it ([Servo](Servo.md#a-silent-angle-source)). RUDDER
  AUTO keeps the hold back.
- When the servo read is not the one of the last batch, or not of the maker its
  label names, the run asks before the first write, with every output off.
- When the label names no maker, a run that writes asks for it once: KST /
  CHASERVO, HITEC D-SERIES, OTHER HITEC, or NONE OF THEM. The last one skips the
  servo, since the bench cannot program it. The next batches keep the answer.
- LIMIT RUN with SEARCH+PROG asks before it writes an end below 40% of its side's travel
  ([Method](Servo.md#method)), over the drawing of the plane. An end that is left makes the row
  FAILED, `LOW END NOT WRITTEN, 21%`; the other end is written only where a failed run before has
  found which value limits which side. Without an answer the
  run ends after 300s and the row stays open.

![An end near the center](img/plane-batch-near.png)

From the end of a run, CENTER included, until its port is back the card reads SWITCHING OFF and
EVERYTHING IS OFF, as in [FINE CENTER](#the-center-set-by-hand), and has no STOP RUN. While another
servo of CENTER's row follows without a hold, HANDS OFF and STOP RUN stay under it.

STOP RUN and STOP act on the press. A STOP, a FAIL and an error switch every
output off, and the batch waits. The angle node comes off, and the servo goes to
the center again before its next GO. Nothing starts without a 2s hold.

When a run that writes ends with a FAIL or an error after a write, the servo holds other
values than before. The card names them, `LEFT 120>96  RIGHT 120>104`, and how they come
back: `RESTORE IN KST BEFORE A NEW RUN`. A run that
passes afterwards ends that.

| Result | Meaning |
| --- | --- |
| PASS, green | the run passed |
| FAIL, red | the servo or its linkage failed; the card says what happened and what to check |
| FREE, green | SEARCH ONLY: no end binds |
| BINDS, amber | SEARCH ONLY: the pulses at which the servo binds. A servo that binds within 30us of PULSE CENTER gets reason 321 and what to check: such an end is no end of the travel |
| ENDED BY AN ERROR, red | the bench ended the run; the position comes again at the end |
| STOPPED, NOTHING WRITTEN, amber | no result; the position comes again at the end |

![LIMIT RUN before GO](img/plane-batch-limit-ready.png)
![The search under way](img/plane-batch-limit-running.png)
![SEARCH ONLY: both ends of this servo bind](img/plane-batch-search-binds.png)

After SEARCH ONLY the card says `The servo's values were not read: check its wire and power.`
for a servo without programming, and SUMMARY has the line SERVO VALUES with `NOT READ`.
In `batch_NNN.csv` its cells `family` and `model` are empty. The ends found hold all the
same.

AT REST is the current of every servo plugged in with the supply on and no
pulse, measured before each run. Above 200mA it is shown in amber. The 200mA are
chosen, not measured.

### Where the node sits

A batch reads the angle node, whatever ANGLE SOURCE says. The node measures the
angle by gravity:

| Surface | Plane | Node |
| --- | --- | --- |
| aileron, flap, airbrake, elevon, elevator | upright | flat on the surface, one edge parallel to the hinge, either way round |
| V tail | upright, up to 60° between the hinge line and level | the same |
| rudder | on its side; the batch asks for it once and takes the rudders last | the same |

| What the card says | When | What to do |
| --- | --- | --- |
| `The surface is too steep` (907) | the node's face is more than 60° off level: the row ANGLE shows TOO STEEP in red. After the first move: the hinge line is more than 60° from level, or the run's way would turn the node to within 4° of upright. Once the servo is read: the pulse range the run gives it would turn it to within 3.4°. The run ends before a write | lay the plane so that this surface is level |
| `The angle node sits askew` (908) | the hinge line is 27° or more off every edge of the node, measured by the first move for any stand of the plane | turn the node until one edge is parallel to the hinge |
| `The angle node barely moved` (901) | the surface turned under 1.0°, or too little to know the hinge line well enough for a throw to 1% | is the node firm on this surface, and does the servo move it; on the carrier first: is the servo in the slot of J1 that the card names |

A run reads the true angle of the surface about its hinge. Its first move shows the
hinge line by gravity before and after, and from there on the search, the targets, the
checks after a write, the angle on show and the files are of the angle about that line.
Every run finds its own line, also with the direction stored. A node up to 27° off the
line and a hinge up to 60° from level add no error of their own. The report and the CSV
name the line, in degrees from the node's axis next to it.

| What limits the angle | Size |
| --- | --- |
| the noise of the line, at 95% | under 1% of the throw, else the run ends (901): a throw of 20° at a hinge of 45° needs a first move of 0.9° with the surface level across the hinge and of 1.7° with it 10° off (calculated) |
| the node's two angles in 0.01° steps | 0.02° at most, up to 4° from upright (calculated) |
| the node raised off the surface along the hinge line | not seen by the run: on a V tail at 45° a throw is up to 10% off with the node raised 5°, up to 23% with 10°; on a level hinge 0.4% and 1.4% (calculated). The node has to lie flat on the surface |

Where on the surface the node lies does not matter: every point of it turns by the
same angle.

### More servos than ports

Positions without a port come after those with one. A servo plugged in later goes to the
center on its own hold. The dots show the port each servo has in the batch; the ports
stored with the plane stay.

With RUDDER AUTO the rudders come last, with the plane on its side: the angle
node measures by gravity.

### A plane on a servo node

![One hold for the ports of the node](img/plane-batch-node-center.png)

The batch runs on the servo node(9x) the plane is stored with. RAIL ON names all that the hold
switches on: the rail with its voltage, the port, and ARM. The rail is 5.00V; SUPPLY has
the voltages of an AUTOMATIC TEST.

| The node | Holds of 2s |
| --- | --- |
| paired with the panel, APP MODE on | the panel's alone. It counts for one run, with its port's servo and the voltages named; in CENTER for every port of the row |
| APP MODE off, or older firmware | ACCEPT THIS PANEL on the node after each new link and after a STOP, then the panel's hold and ARM FOR ONE RUN on the node for each run, in CENTER once for the row. The page says HOLD ON THE NODE TOO, and nothing moves before the hold there |

On a carrier without port switches the voltage reaches every servo plugged in, not only
the one of the run: SUPPLY says so, and the node's screen shows ALL PORTS ON. Unplug what
must not get it.

While a run goes, the node's screen shows the port, the panel's name, what has power and STOP. A STOP on
the node, or a lost link, ends the run, the set-up and CENTER's row at once. A STOP on a node
paired as above also sets the panel's STOP: hold STOP on the panel for 2s, then hold for the
run again. Nothing goes on by itself. A second panel cannot take the node:
`ANOTHER PANEL OR PHONE HAS THE SERVO NODE`.

![The node asks first](img/plane-batch-node-accept.png)

The page shows ACCEPT THIS PANEL as the node draws it; ASK AGAIN opens it again after
its 10s. It arms nothing. Until then the panel cannot read the node's ports.

The panel sets the port up by itself after the hold: SOURCE BENCH, a programming
port or a PWM slot on the port's pin, the voltage, the rail, the port. After the
run, whatever its end, it switches rail and port off, reads both off, and gives
back what the port had before.

| Ends while the port is set up | What the panel does |
| --- | --- |
| a result, STOP RUN, the screen left | off at once, then the port as it was |
| STOP, an error of the bench | off at once; the port goes back once STOP is reset and the node has accepted the panel, by itself or by a hold there |
| the node's link lost | the node switches off by itself 300ms after the last KEEPALIVE; the port goes back with the next link, once the node has accepted the panel, by itself or by a hold there |
| the angle node lost | a run that measures the angle ends, rail and port off; CENTER and LIMIT RUN without it go on |
| the panel restarted | the port goes back once the node is linked, accepted, SAFE and off; a notice says so |

What stood before is in the panel's flash, with a checksum, before the first
change. The panel gives it back only while the node is SAFE, the rail and every
port are off, and no other run or programmer uses the node.

- The end of the run itself gives the voltage's set point back, from the run's own
  last step. When that write is not taken within 3s, or the port goes back later
  after a STOP, an error, a lost link or a restart, the set point is not raised any
  more: it stays or goes down, and a notice names both values.
- A port that somebody changed or bound elsewhere in between stays as it is, and a
  notice says so.
- A port whose SOURCE was OFF ends at OFF, also when somebody set PASS-THROUGH since;
  the notice then says SOURCE OFF. One that was at BENCH with a free pin
  can end at PASS-THROUGH: the node sets that itself after a lost link or a STOP.
- When the node refuses the way back 3 times, 5s apart, the port stays as it is,
  and a notice says so. No answer is no refusal: the panel then tries again
  every 5s.
- A stored line that does not read is never given back. The page says so, and no run
  starts before LEAVE THAT PORT SO. Look at OUTPUTS first.

While a port goes back, the hold on this page is grey with the reason BUSY, and
SERVO's own runs on the node are refused with BUSY.

Nothing starts, with the reason on the page:

- when another node is bound than the plane's: the page names both. USE THIS NODE
  moves the plane over once the batch's file is read, and every port is to be
  looked at first;
- when the node's firmware has no channel stream, or its board is not a servo node(9x);
- when the port drives a throttle, PPM or S.BUS on OUTPUTS, or DSHOT on a
  programming port, or a BEC feeds it: the panel names it and does not move it;
- when all 4 programming ports of the node are taken by something other than a
  servo's pulse, or no OUTPUTS slot is free for an AUTOMATIC TEST;
- while a port waits to go back. LEAVE THAT PORT SO drops what is stored, and the
  port stays as the run set it.

### The end

The pairs stand first, then the single servos, two a line. The headline names the
run and counts what passed, failed, was skipped and is open. Green also means that
the plane is still the one the batch ran on; after a change it is amber. A position
with another servo since counts as open. The line under the rows names the most
urgent step: values to restore, a failed servo, one that binds, an open or a skipped
one.

| Run | Left and right | Difference |
| --- | --- | --- |
| RUDDER AUTO | the throws up and down, rudder left and right, in ° | of the throws |
| LIMIT RUN | the ends, UP first; `1084-1937us` where the direction is not known | of the distances of the ends from the PULSE CENTER, up with up |
| AUTOMATIC TEST | travel time, holding current and highest current | of each of the three |

![A LIMIT RUN batch: one end binds](img/plane-sum-limit-binds.png)

One figure has a verdict: a throw is red when it is more than the TOLERANCE of its
[group](#angles-per-group) off the angle asked. The tolerance is the one the run was
made with. No limit is set for the rest, so a difference is shown without color.

The page of a pair, opened by a tap on its row, adds TRAVEL USED and CHANGE for
RUDDER AUTO: the share of the side that uses more of the servo's travel, and the factor of
the servo arm or the rudder horn.

A difference needs a finished run on both sides, of the servo and with the angles the
plane holds. In place of a difference the row says why there is none:

| Text | Meaning |
| --- | --- |
| AXIS / HINGE LINE | one throw is read about the [hinge line](#where-the-node-sits), the other about the axis of the node |
| AXIS NOT KNOWN | one throw comes from a file of format 1, which does not say what its angle is about |
| DIRECTION NOT KNOWN | LIMIT RUN: whether 1000us is up is known from a RUDDER AUTO, and one side had none |
| TWO VOLTAGES | the two tests ran at different supply voltages |
| REST HIGH, NO REST | one rest is over 200mA, or was not measured; the figure is that of all servos and is drawn faint |
| OTHER SERVO, OLD ANGLES | the position has another servo, or the group other angles or another TOLERANCE, since that run |

On the bench the current of AUTOMATIC TEST is that of all servos on the supply. The
current at rest, measured before the run with the servos still, is subtracted: ABOVE
REST. On a servo node the figure is the port's own, and nothing is subtracted. A node
gives no travel time; the column shows `-`.

![One pair of the summary](img/plane-sum-one.png)

A row with its `>` opens the page of its servos: every figure, the angle asked and the
tolerance, what the current is measured on, the reason of a failed run and what
to do. REPEAT runs that servo again, OPEN THE RUN opens the run's CSV in
[LOGS](Screens-bench.md#logs). A repeat replaces the row; the file of the earlier run stays.

A run that failed after a write leaves its values in the servo. The row keeps the two
values before them, `VALUES BEFORE`, until one of these happens:

- a later RUDDER AUTO, or LIMIT RUN with SEARCH+PROG that sets an end, passes. AUTOMATIC
  TEST and SEARCH ONLY set nothing in the servo and leave the values in the row, and so
  does a SEARCH+PROG that finds both ends free;
- RESTORE on the KST or HITEC page puts them back;
- a later run of the position reads exactly the old values in the servo.

A servo that goes to another position of the plane takes its values along. One that is
taken off the plane for a batch and put back on later comes without them: RESTORE on its page
has them, for the last 8 failed runs. A row that holds some says `RESTORE` in amber under its
name, a pair with the side.

The panel keeps a [record of the servo](Servo.md#the-values-before-a-failed-run) with the id
the servo had in the failed run. When the record closes, the row learns of it, also after a restart
and with other failed runs in between. With no record left, or values put back by hand or from a
file, the row learns of it with the next run of the position.

SUMMARY in BATCH shows the last batch again, and [LOGS](Screens-bench.md#logs) under PLANES
any batch. There it reads only, and says when a later batch exists. It is drawn from the
batch's file: a plane changed since shows its batch as it was, with `THE PLANE WAS
CHANGED SINCE` and the rows that are out of date drawn faint.

![The list at the end](img/plane-batch-end.png)

LIST names each position with its result and its throws, its ends or its
reason. REPEAT runs one servo again. While a position is open, the page counts
the open ones in amber: RUN is for one of them, CONTINUE for the next one.

When the card did not take a result, leaving the batch asks: SAVE AGAIN, LEAVE
WITHOUT IT or STAY. After LEAVE WITHOUT IT the result stays with the plane in the
panel, and SAVE on the drawing writes both files. A restart loses it. When the
card holds another plane of this name, nothing is written before HOLD 2s:
OVERWRITE.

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
  over at once: CANCEL, READ AGAIN, or a 2s hold on OVERWRITE. When READ AGAIN
  fails, the plane and its changes stay.

## The files

The set-up is `Planes/<plane>/plane.csv`, at most 4,096 bytes, with a checksum in
its last line. A save writes the whole file anew: comments a person added to it
go. A save writes `plane.new` beside it, removes `plane.csv` and renames the new
file. A card that loses power between the last two steps holds the plane in
`plane.new`, and the panel reads it from there.

A power loss or a card pulled out during RENAME or DELETE PLANE leaves the plane
as it was, or the new state:

- DELETE PLANE first writes an empty `plane.del` into the folder, then it removes
  `plane.csv`. Until that file is gone the plane is whole, and after it no plane is
  there. The batches go next, 16 at a time, `plane.del` and the folder last. After a
  power loss in between, the next list takes the rest. An empty folder can stay: the
  list does not show it, and a new plane or RENAME can take its name.
- A plane that you copy back into its folder from a backup is safe: with `plane.csv`
  there, `plane.del` means nothing. Copy `plane.csv` first: beside a `plane.del`
  without it, batches are what is left of a deleted plane, and a list removes them.
- RENAME gives the folder its new name. `plane.ren` with both names is in it
  meanwhile. A power loss at that moment can leave one folder under both names, the
  old one perhaps short, such as `DISCUS~1`. Both lead to the same files.
  The list then shows the new name alone, and RENAME and DELETE PLANE are refused.
  Where the power loss left one name, the list takes `plane.ren` out and the rename is
  finished, or did not happen.
- FILES and the panel's Wi-Fi page refuse DELETE, RENAME and MOVE of such a folder and of the files
  in it while both names are on the card: a file deleted under one name is gone under the other, and
  with one name changed the two would be two planes with the same files. Where one name is left, they
  take `plane.ren` out and do what they were asked, also in a folder without `plane.csv`.

To get out of two names for one folder, do not remove one of them: the files of
both go with it. Copy the folder to a computer first, before you accept any repair of the card
that the computer offers: a repair can empty one of the two names. Then delete both
names on the card there. If the second one does not go, have the card checked first,
then delete it. Have the computer check the card for errors, delete `plane.ren` in the
copy, and copy the folder back under one name only. Both names copied back with
`plane.ren` in them are two folders the panel refuses as before.

A repair without that copy can leave the plane under the short name alone. The list
counts that folder with those no plane can be: give it a name in FILES, and the plane
is back in the list. The other name can then lead to no folder of its own. RENAME, a
new plane and DELETE PLANE are refused for it: "THE CARD'S FOLDER OF THIS NAME IS
DAMAGED". Remove that name on a computer.

A file of a deleted plane that does not go, one marked read-only for example, is
said in the band. The plane is deleted all the same, and FILES shows the file in the
folder.

The results are on the card after every servo: `plane.csv` holds the batch's
number and each position's result, `batch_NNN.csv` beside it a line per servo
with the goals, the throws, the ends, the currents, the servo as the run left it
and the name of the run's own file. At most 8,192 bytes, with a checksum. The
next GO waits until the last result is on the card. A power loss costs at most
the run under way. The bench writes no automatic log beside the runs of a batch, CENTER
included ([Servo](Servo.md#labelled-servos-filing)).

`batch_NNN.csv` is format 5; the panel reads formats 1 to 4 as well. A row of format 4 ends
after `angles`, one of format 3 after `neutral_was_dus`, one of format 2
after `restore_2`; one of format 1 has no
travel time, no holding current and no current beside the ends. The line `plane` holds
the type, the wiring and the counts of the plane,
`plane,glider bench 2 2 1 0 1 1 0 0 0 0 4`. After `run`, a row of format 5 has:

| Column | Value |
| --- | --- |
| `line_deg` | the hinge line off the node's axis, °; empty for an angle about the axis, `unknown` for a row that came from format 1 |
| `travel_ms`, `hold_ma` | AUTOMATIC TEST: travel time and holding current |
| `free_1000us_ma`, `free_2000us_ma` | the current beside each end, the surface free |
| `way_1000us` | what 1000us gives, `up` or `down`; on a rudder `up` is left; empty when not known |
| `current_of` | `rail` for all servos, `port` for the port of a servo node |
| `supply_v` | the supply voltage of the run |
| `restore_1`, `restore_2` | the two values before a failed run that wrote; empty with nothing to restore |
| `left_1000us_pct`, `left_2000us_pct` | LIMIT RUN: the share of the travel, %, of an end that a person chose not to write; empty for none |
| `center` | the center set by hand: `straight` as it was, `set` with a new one written; empty while nobody has said that the surface stands straight |
| `neutral_was_dus` | the servo's NEUTRAL before the first new center, 0.1us; empty for none |
| `angles` | LIMIT RUN, AUTOMATIC TEST: `none` for a run whose angle source was switched on and did not answer at the start; else empty |
| `used_1000us_pct`, `used_2000us_pct` | RUDDER AUTO: the share of the servo's whole travel each angle uses, 1 to 999%; empty for none |
| `arm_x`, `horn_x` | RUDDER AUTO: the factor of the servo arm, or in its stead of the rudder horn, that makes the travel fit, 0.1 to 9.9; empty for no advice |

The line `pulses` of `batch_NNN.csv` is `standard`, `narrow_760` or `wide`;
`narrow_760` with `rudder_auto` is refused. The line `check` names the ports to
look at before anything is driven, `check,P1 P3`, or `check,none`. A row
of a position that is not on the plane is left out.

A number in the column `reason` is one of the
[reason codes](Servo.md#reason-codes), or one of the batch:

| Code | Reason |
| --- | --- |
| 901 | the first move was too small for the angle node or for its hinge line |
| 902 | the first move went about the other axis of the node |
| 903 | the first move went the other way |
| 904 | the run did not take the hinge line the first move showed |
| 905 | AUTOMATIC TEST: a move showed no movement in the current |
| 906 | the bench cannot program the servo |
| 907 | the surface is too steep for the angle node |
| 908 | the angle node sits askew on the surface |
