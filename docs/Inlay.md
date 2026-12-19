# The inlay creator

<sub>**English** · [Deutsch](Inlay-de.md)</sub>

The inlay creator is a web page that designs the inlay of a transport box for
the bench and its nodes. The inlay is a slab of foam or TPU (thermoplastic
polyurethane) as high as the box, with one pocket for each device. The page
writes a STEP file (Standard for the Exchange of Product data) and an STL
file (stereolithography) for a 3D printer or a milling machine. It runs in
the browser and sends nothing to a server. It is at
[subtilitas.github.io/rcbench/inlay/](https://subtilitas.github.io/rcbench/inlay/),
in English and German. The page's own documentation, with the file formats
and the sources of every outline, is
[inlay/README.md](https://github.com/subtilitas/rcbench/blob/main/inlay/README.md).

Waveshare, LCDWIKI and M5Stack are names of their owners. rcbench is
independent: it is not affiliated with, endorsed by or sponsored by them. The
names say which boards a device is built on.

## The steps

| Step | What the page asks |
| --- | --- |
| 1. Box inner size | width, length and height in mm, each 50 to 1,000mm; the least floor under a pocket (3.0mm) and the least wall (3.0mm) |
| 2. Elements | how many of each device the inlay holds: the bench with its panel, the nodes, the rsn9 servo node with its display, the M5Stack Dial in its base, the rotary knob, and free rectangles and circles |
| 3. Arrange | the box from above, to scale, with the chosen elements in a tray beside it; drag each into the box, or on a phone tap its chip |
| 4. Export | the STEP and STL buttons, on when no check fails |

## Arranging

A tap or click on an element shows its X and Y in mm from the box's
lower-left inner corner, its rotation in degrees and its pocket depth in mm.
X and Y name the center of the element's footprint. Typed values move the
element at once.

- The arrow keys move the chosen element by 1mm, Shift and an arrow by 10mm.
- `R` turns it by 90 degrees, `Shift+R` by -90 degrees.
- A pocket is as deep as the device is tall, but leaves the floor. The
  depth is changed per element, up to the box's height less the floor.
- A rectangle or circle takes its size and height in the pane.

A pocket follows the outline, seen from above, of the complete device as it
is packed, with every part that stands out (the bench's emergency stop button,
the clips of the 1.85in and C6-1.47 nodes, the Dial on its base), and is
0.5mm wider on every side. The page marks and names an element that reaches outside the
box, two pockets that overlap, and a wall between two pockets, or between a
pocket and the box's edge, thinner than the least wall. The export is off
until none is left. Elements in the tray are not exported.

## Finger holes

Every pocket has 2 round finger holes, 20mm across, so that the device can
be taken out. A hole is as deep as its pocket and its center lies on the
device's outline, so half of it widens the pocket. The pane has the count
(0 to 2), the diameter (10 to 40mm) and, for each hole, its angle in degrees
in a text box. The angle runs counter-clockwise from the right side of the
element, in the element's own frame, so that the holes turn with it. By
default the holes are in the middle of the two long sides. The checks use the
outline with its holes: a hole that comes too close to another pocket or to
the box's wall is named. The plan shows each hole as a dashed circle. A
link made before the finger holes existed shows its pockets with the default
holes.

## On a phone

A window of 900px width or less, and a phone turned sideways, shows the
phone layout. The plan fills the screen. The bar at the top holds BACK, the
status of the checks, STEP and STL. The status reads OK, Empty or the
number of problems; a tap on it shows the list.

- A tap on a chip in the strip above the plan puts the element in the box
  at a free place and chooses it.
- A tap on an element chooses it. A touch on an element that is not chosen
  only chooses it: a slide that starts there moves the plan, not the
  element. A one-finger drag that starts on the chosen element moves it.
  A tap within 22px of an element chooses it.
- One finger on empty plan moves the plan; two fingers move it and pinch
  zooms. The buttons + and - zoom, the fourth button shows the whole box.
- The sheet at the bottom (at the right when the phone is sideways) shows
  X, Y, rotation, depth and the buttons. The - and + buttons beside X and Y
  step by 1mm and repeat while held. The rotation is typed in its box, or
  turned by -90 and +90. The plan moves so that the chosen element stays
  above the sheet.

## Files and link

The files are named `inlay-<W>x<L>x<H>.step` and `.stl`, for example
`inlay-300x200x60.step`. Both hold the same solid: the slab, with each pocket
as a straight-walled blind hole open at the top. The design is in the link
and in the browser's local storage, so a copy of the link shows the same
box, elements and places.

## Limits

- The outline of the rsn9 servo node comes from the rsn9 case model, which
  is not in this repository: 105.4 x 61.2mm with the clearance, 30.0mm
  high. The pocket is the case's, with the board inside.
- A pocket has vertical walls. A rounded or chamfered part is pocketed to
  its widest outline.
- The panel's place inside the bench's case is not read; the pocket is the
  case's outline with the emergency stop in its released position, the head
  standing 23.4mm out of the end wall.
- Not measured: how a printed TPU inlay or a milled foam inlay holds the
  devices. The clearance of 0.5mm is a start value.
