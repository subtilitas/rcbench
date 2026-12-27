# rcbench inlay creator

This static page designs the inlay of a transport box for the bench and its
nodes: a slab as high as the box, with one blind pocket for each device. The
user prints the inlay in TPU (thermoplastic polyurethane) or mills it from
foam. The page writes the design as a STEP file (Standard for the Exchange of
Product data, ISO 10303-21) and as a binary STL file (stereolithography). It
is served at `/rcbench/inlay/` on the repository's GitHub Pages site, beside
the configurator at `/rcbench/`, the web flasher at `/rcbench/flash/` and the
log viewer at `/rcbench/logs/`. The page runs in the browser: it loads no
other origin, uploads nothing and needs no account. The user guide is
[Inlay creator](../docs/Inlay.md).

## What it makes

The inlay is 2.5D: a rectangular slab with straight-walled pockets open at
the top, every face planar. The slab stands on z = 0 with its lower-left
corner at the origin; x runs along the box's width, y along its length, z
up. Units are mm.

| Part | Rule |
| --- | --- |
| Slab | width, length and height of the box's inner size, each 50 to 1,000mm |
| Pocket outline | the device's outline seen from above, grown by 0.5mm on every side (the clearance) |
| Pocket depth | the device's height, at most the slab's height less the floor; set per element |
| Floor | at least 3.0mm by default, 1 to 20mm, one value for the whole inlay |
| Wall | at least 3.0mm by default, 1 to 20mm, between two pockets and between a pocket and the box's edge |

The clearance is 0.5mm and is part of the outlines in
`src/catalogue.json`; the page does not change it. A device taller than
the depth allowed stands out of its pocket by the difference; the pane shows
the amount.

## Use

1. Enter the box's inner width, length and height in mm, and, if needed,
   the least floor and wall.
2. Choose how many of each element the inlay holds. An element may be
   added more than once.
3. ARRANGE shows the box from above, to scale, with the chosen elements in
   a tray beside it. Drag an element into the box with the mouse or a
   finger. A tap or click chooses an element; the pane then shows its X, Y,
   rotation and depth.

| Pane field | Meaning |
| --- | --- |
| X, Y (mm) | the element's reference point from the box's lower-left inner corner; the reference point is the center of the device outline's bounding box, without finger holes |
| Rotation (degrees) | counter-clockwise seen from above, about the reference point; any value; `-90` and `+90` turn by a quarter |
| Depth (mm) | 1mm up to the slab's height less the floor; AS DEEP AS THE DEVICE returns to the device's height |
| Width, length, height | rectangle and circle only; a circle takes a diameter |
| Finger holes: count, diameter, angle 1, angle 2 | 0 to 2 round holes, 10 to 40mm across (default 2 holes of 20mm), as deep as the pocket; each is typed as an angle in degrees, counter-clockwise from the element's right side in its own frame, so that the holes turn with the element; the default angles are the middle of the two long sides (90 and 270 degrees for a wide device, 0 and 180 for a tall or round one); FINGER HOLES AS DEFAULT restores them |

### Touch

The page switches to its phone layout at 900px width or less, and on a
screen with a coarse pointer at 500px height or less (a phone turned
sideways). Desktop windows wider than 900px keep the layout above.

- The screen is the plan. The bar at the top holds BACK, the status of the
  checks, STEP and STL; the status reads OK, Empty or the number of
  problems, and a tap on it lists the problems.
- The elements that wait are chips, at least 52px tall, in a strip above
  the plan. A tap on a chip puts the element at the free place nearest the
  box's center that keeps the least wall to every pocket and to the box's
  edge (the box's center when none is free) and chooses it.
- A tap on an element chooses it; a tap on empty plan chooses nothing. A
  touch on an element that is not chosen only chooses it: a slide that
  starts there never moves it, and pans the plan. A one-finger drag that
  starts on the chosen element moves it. A mouse keeps its rule: a press
  chooses and drags.
- An element is chosen by a tap on its outline or within 22px of it. An
  element smaller than 44px across reaches half of what it lacks to 44px
  farther.
- One finger on empty plan pans, two fingers pan and pinch to zoom; the
  buttons + and - zoom by 1.5, the fourth button shows the whole box. The
  zoom runs from 0.8 to 12 times the scale that fits the box. The plan has
  `touch-action: none`: a gesture on it never scrolls the page.
- The element's pane is a sheet fixed to the bottom of the screen (to the
  right in landscape, below the bar): X and Y with - and + buttons of
  52px (a held button repeats after 450ms every 70ms, 5 times the step
  after 12 repeats), rotation, -90 and +90, depth, BACK TO TRAY and REMOVE,
  and a close button; the finger holes are a fold that is shut on a phone. Rotation is typed in its box; there is no rotation
  gesture. The fields use `inputmode="decimal"` and 16px text, so that iOS
  does not zoom. A zoomed plan pans so that the chosen element lies in the
  part of the plan the sheet leaves free; the whole-box view fits into it.
- The setup has - and + buttons on the box fields (10mm, 0.5mm for floor
  and wall) and on the counts; ARRANGE sticks to the bottom of the screen.

The plan labels each element with its number and name, in the page's
language. The label is set in the pocket's bounding box at 8 to 12px:
on one line when the font stays within 80% of the best layout, else wrapped
at spaces into 2 or 3 lines, else turned by -90 degrees (it reads upwards)
for a tall narrow pocket. Horizontal layouts win a tie. The name is never
shortened; a pocket too small for it at 8px shows it at 8px over its edge.

Typed values move the element at once. Keys act on the chosen element:
the arrow keys move it by 1mm, with Shift by 10mm; `R` turns it by 90
degrees, `Shift+R` by -90 degrees; `Delete` removes it. An element dropped
outside the box returns to the tray. An element in the tray is not
exported.

### Finger holes

Every pocket has 2 finger holes by default, so that the device can be taken
out. A hole is a disc of 20mm (10 to 40mm) whose center lies on the device's
outline: the ray from the reference point at the hole's angle leaves the
outline there (the farthest point when the ray leaves it more than once).
Half of the disc widens the pocket. The pocket's opening is the union of
the outline and its discs (48 sides each, the edges outside the circle);
the hole is as deep as the pocket and every face stays planar, so the STEP
and STL writers take the union polygon like any outline. The union is made
by `src/fingers.ts`, which keeps the pieces of each boundary that lie
outside the other and joins them; a void that the discs close off inside the
pocket is filled, so a pocket never has an island. The checks (outside,
overlap, wall) run on the union, so a hole that comes closer to a neighbour
or to the box's wall than the least wall fails them. The plan draws each
hole as a dashed circle. The hash holds `fc,fd,a1,a2` after `h` when they
differ from the default (2, 20, default angles); a link without them gets
the default holes, so an older link shows pockets with holes.

Three checks run on the pockets' outlines, with the clearance included:

| Check | Fails when |
| --- | --- |
| outside | a point of the outline lies outside the box |
| overlap | two outlines touch, cross or hold each other |
| wall | the distance between two outlines, or between an outline and the box's edge, is under the least wall |

A failing element is drawn dashed in red and named under the plan. The STEP
and STL buttons stay off while one check fails or no element is in the box.
They write `inlay-<W>x<L>x<H>.step` and `.stl`, for example
`inlay-300x200x60.step`.

The design is in the URL's hash and in `localStorage` (`rcbench-inlay`). The language picked with the buttons
is in `localStorage` under `rcbench.lang`, the key the configurator, the flasher and the log viewer share
([`web/shared/README.md`](../web/shared/README.md)).
The link reproduces it: a new browser with the link shows the same box,
elements, places and depths. The hash holds `box=W,L,H`, `floor`, `wall`,
`e=kind,x,y,rot,depth,w,l,h;...` (x and y empty for an element in the
tray, `w`, `l` and `h` for the free shapes only) and `a=1` for the arrange
screen.

An element whose kind the catalogue does not hold is left out of the design.
The setup screen then shows one line in the page's language that gives the count
and the names of the left-out elements (`goneOne` and `goneMany` in
`src/i18n.ts`). The stored design is overwritten with the first change the user
makes, not before. The kind `c6147` of the discontinued C6-1.47 node has a name
in both languages; any other kind shows as its id, cut at 40 characters.

## Elements

`tools/inlay_catalogue.py` writes the elements from the models in
`hardware/mechanical/models/`. An element is the complete device as it is
packed: the outline is the top-down silhouette of the union of every part
that is part of it, and the height is the z extent of the same parts. Each
device lies with its bottom face down and its display, if it has one, up.

| Element | Parts included | Footprint with clearance, mm | Height, mm |
| --- | --- | --- | --- |
| Bench with panel | case body with the scanner mount; XT60 housing and its 2 contacts; M16 emergency stop in its released position, the head standing out of the end wall; panel (inside the case, glass flush with the rim) | 172.2 x 134.0 | 36.8 |
| Power node, INA228 case | bottom plate, frame and display bezel; INA228 module, buck converter and display board lie inside | 92.4 x 59.4 | 28.0 |
| INA228 XT90 module case | printed shell with rounded walls, 4 standoffs and 4 M3 screws; INA228 module with its 2 XT90 connectors, standing above the shell | 86.1 x 54.6 | 19.4 |
| Angle node, 1.85in | case with its flexures; clip under the case (`lcd185_clip` and `lcd185_clip_2_5` have the same outline and height); 1.85in touch display board lies inside, glass flush with the rim | 60.6 x 60.5 | 36.9 |
| Display node box | box and lid (the display board lies inside) | 60.8 x 102.2 | 17.8 |
| Display node box with XT60 seat | box with the XT60 seat and lid (the display board lies inside) | 60.8 x 106.6 | 24.4 |
| Balance node box | box and lid (board and cell lie inside) | 50.3 x 50.6 | 9.9 |
| Balance sensor case | case with its 2 screw wings and lid (the sensor lies inside) | 51.4 x 19.8 | 8.6 |
| Servo node(9x) with display | case (bezel, frame and back) with the servo node(9x) board and the ES3C28P display inside; the servo connectors lie under the display | 105.4 x 61.2 | 30.0 |
| M5Stack Dial in its hand-held base | base, bottom and top part; M5Stack Dial with its ring nut, standing above the base | 73.0 x 73.0 | 47.12 |
| Rotary knob (Dial base bottom, knob case, rotor) | base bottom part, knob case, rotor and bezel (carrier, display, bearings and AS5600 lie inside) | 73.0 x 73.0 | 56.2 |
| Rectangle | size entered | width + 1.0 x length + 1.0 | entered |
| Circle | size entered | diameter + 1.0 | entered |

How the outlines are made:

- STL elements: every triangle of the element's STL files is projected on
  the floor plane and filled into a raster of 0.1mm cells. The raster is
  grown by a disc of 0.5mm, its outer boundary is traced along the cell
  edges, and the Douglas-Peucker rule reduces it to 0.1mm (coarser, in
  0.05mm steps, above 200 points). The outline is counter-clockwise and
  centered on its bounding box. A hole in the silhouette is not followed.
- The bench is `casing/rcbench_case_assembly.stl`, written by
  `tools/inlay_assembly_stl.py` (Open CASCADE, linear deflection 0.1mm):
  every solid of `rcbench_case.step` (the case body, the XT60 housing and
  its 2 contacts) with every placement applied, and the M16 emergency stop
  from `casing/rcbench_estop_in_place.stl`: the E-stop in its released
  position, as placed in the owner's full assembly (button, body, nut and
  shim; 2656 triangles), moved into the case's frame. The head stands
  23.4mm out of the end wall and 24.9mm across, 5.0mm above the pressed
  position that `parts/estop_m16_button.step` shows, so the outline has a
  bump there. The head's lift leaves a gap between it and the shaft in the
  top view; the generator joins them with the head's width (24.9mm), the
  range the head moves in, so that the pocket is one region. The model
  holds the case upside down; the generator turns it by 180 degrees about
  x. The case has no knob, feet or screw heads. The scanner, its lead and
  the panel lie inside the case; the panel (166.0 x 99.2mm in
  `pcb/panel_7b.step`) is smaller than the case body, its place is not
  read and it adds no outline. The glass lies flush with the case's rim,
  so the panel adds no height.
- A part that lies inside the outline adds its height only: the vertex box
  of its STEP file must lie inside the outline's box, in the frame of the
  element's STL files (the display board of the 1.85in node, the Dial with
  its ring nut, the INA228 node's layout).
- The clip of the angle node is part of the element; it lies under the case
  and adds 15.6mm of height. Its silhouette lies inside the case's outline:
  the clip's vertices reach 29.8mm from the node's center, the case's reach
  29.8mm. The light pipe of the case sits in a bore of the case wall; its
  place is not in the models and it adds no outline.
- The INA228 XT90 case is `casing/ina228_xt90_case_assembly.stl`, written
  by `tools/inlay_assembly_stl.py`: the 17 solids of
  `casing/ina228_xt90_case.step` and the module `pcb/ina228_xt90.step`
  with its XT90 connectors, which stand 7.85mm above the shell. The outline
  follows the rounded walls.
- The servo node(9x)'s case is not in this repository. Its outline comes
  from the servo node(9x) case model, which is not in this repository: a private
  STL of the case (bezel, frame and back) with the board, display side up,
  lying on its back. Only the outline polygon (the silhouette grown by the
  clearance, 53 points), the height of 30.0mm and the SHA-256 of the file
  are in `src/catalogue.json`. `tools/inlay_catalogue.py` reads the file
  from the folder that `RCBENCH_PRIVATE_MODELS` names; without it, the
  committed entry is kept and `--check` reports that it did not check
  that entry. With it, `--check` rebuilds the entry and compares the
  polygon, the height and the hash.
- The Dial in its base: the height is the base's 32.5mm plus the 14.62mm
  of the Dial's top over the base's top plate (`m5dial.step`, in the base's
  frame). The rotary knob is the base's bottom part, the knob case, the
  rotor and the bezel, 56.2mm high.
- The balance sensor case has two screw wings; its outline follows them.
  The calibration plates are not elements.

The outlines of the models are those of the STL files. Where
`hardware/mechanical/README.md` gives a larger box than the STL (the Dial
base's bottom part: 77.9mm there, 72.0mm in the STL), the page follows the
STL.

## The files

The writers work from one list of planar faces (`src/solid.ts`): the
bottom, the 4 side walls, the top with one inner loop for each pocket
opening, and for each pocket its wall faces and its floor.

| File | Content |
| --- | --- |
| STEP | ISO 10303-21, schema AUTOMOTIVE_DESIGN (AP214), unit mm. One `MANIFOLD_SOLID_BREP` in one `CLOSED_SHELL`. Every face is an `ADVANCED_FACE` on a `PLANE`, the top face with one `FACE_BOUND` for each pocket. Every vertex is one `VERTEX_POINT`; every edge is one `EDGE_CURVE` on a `LINE`, used by two faces once in each direction. Coordinates are rounded to 0.001mm. |
| STL | binary, mm: 80 header bytes, the triangle count, 50 bytes a triangle. The faces are triangulated with the page's own ear clipping (`src/triangulate.ts`), the top face's holes joined by bridges. A triangle whose doubled area is 1e-9mm2 or less is not written: the triangulator cuts such a triangle only when no other ear is left, then removes it and cuts the edges beside it at its corners. Every stored normal has length 1 and follows the triangle's winding. The mesh is closed: every edge is used once in each direction, and the volume is that of the slab less the pockets. |

The page has no geometry kernel and no library for the geometry; the writers
are `src/step.ts` and `src/stl.ts`. The STEP writer does not triangulate: its
faces are the loops themselves, each without doubled or collinear points, so
it has no face without area.

## Build

Node.js 24 or later.

```bash
cd inlay
npm ci
npm run typecheck   # tsc --noEmit
npm test            # node --test: the writers, the triangulator, the checks, the hash
npm run build       # writes dist/ for /rcbench/inlay/
npm run size        # 90kB initial and total
npm run single      # build, then dist-single/index.html with script and style inlined
npm run e2e         # Playwright against `vite preview`: 1280 x 800px desktop and 6 phone profiles
python3 ../tools/inlay_catalogue.py          # write src/catalogue.json
python3 ../tools/inlay_catalogue.py --check  # fail when it differs from the models
```

`npm run single` writes the whole page as one HTML file of about 82kB.
It has one script, one style sheet, no dynamic import and no web worker;
the catalogue is part of the script. The file opens from a disk.

`tools/inlay_assembly_stl.py` writes `casing/rcbench_case_assembly.stl`
from the STEP files; `--check` compares the committed file with them (box
within 0.1mm, silhouette area within 0.5%). `tools/inlay_step_check.py` reads a STEP file with Open CASCADE (the
`cadquery-ocp` package) and checks one valid closed solid, its face count
and its volume. `--designs inlay/test/ocp-designs.txt` exports each design
of that file with `inlay/tools/export.ts` and checks it. The CI job
`inlay-step` runs both in `pages.yml`; the deploy does not wait for it.

## Files

| Path | Content |
| --- | --- |
| `src/main.ts`, `index.html`, `src/style.css` | the page |
| `src/i18n.ts` | the texts, English and German |
| `src/state.ts` | the design, depth and outline rules, the hash text |
| `src/scene.ts` | the plan's items and the tray's layout |
| `src/fingers.ts` | the finger holes: ray to the outline, default angles, the union of an outline and discs |
| `src/view.ts`, `src/spot.ts` | the phone plan's camera, zoom, pan, pinch and hit test; the free place for a chip |
| `src/geom.ts`, `src/checks.ts` | polygon distance, outside, overlap and wall checks |
| `src/solid.ts`, `src/triangulate.ts`, `src/step.ts`, `src/stl.ts`, `src/design.ts` | the faces, the triangles, the writers |
| `src/catalogue.json`, `src/catalogue.ts` | the generated elements and their types |
| `tools/size.ts`, `tools/single.ts`, `tools/export.ts` | size budget, the single file, an export for other readers |
| `test/`, `e2e/` | unit tests and the Playwright test |
| `../tools/inlay_catalogue.py` | the generator of `src/catalogue.json` |
| `../tools/inlay_assembly_stl.py` | the bench's and the INA228 XT90 case's assembly STL, from the STEP files and the released E-stop's STL |
| `../tools/inlay_step_check.py` | the Open CASCADE check |

## Tests

`npm test` runs 342 tests (2026-12-21): the triangulator (area, empty
holes, a boundary that is the polygon's), the plan labels (the whole name
of every catalogue element in both languages at 0.3 to 3mm per px), the solid (planar faces; every edge used twice in opposite
directions; Euler's formula V - E + F - inner loops = 2; the outer loop of
each face turning with its normal), the STL (every directed edge matched,
volume equal to the slab less the pockets within 0.1%; on 6 designs, among them the XT60 display node design, no triangle without area, no normal of length 0, every edge used once each way, positive volume), 40 random layouts
of the catalogue's elements and 150 layouts of rectangles on a 5mm grid
(shared x and y values, aligned edges) through both writers, a regression
layout of 4 aligned rectangles, the checks (distance,
containment, wall of exactly the least, wall to the edge), the hash round
trip and clamping, the tray's layout and the texts' placeholders. The
finger holes have 12 tests of the union (a rectangle and a disc, an L
shape, a C shape whose mouth a disc closes, two touching discs, 120 random
catalogue outlines with random holes checked for one simple polygon and for
every sampled point being in the union exactly when it is in an operand,
two holes on every catalogue outline) and 60 random layouts with holes
through both writers. The Playwright test drives the flow in Chromium: it
drags elements into the box, types X, Y and rotation, causes and solves an
overlap, an outside and a thin wall, downloads both files, reloads the page
from its link, shows an exporter error in the Checks panel, and types a
finger hole's angle, count and diameter. The same flow runs with touch
input (taps, `Input.dispatchTouchEvent` drags and pinches) on 6 phone
profiles: Pixel 7 in English and German, iPhone 13 in English and German,
360 x 640px and Pixel 7 sideways (1 test of the whole flow and 2 of the
hit radius and the sheet each, and 1 of the labels; 32 tests in all).
`test/tools/test_inlay_catalogue.py` tests the generator's raster, outline
and STEP reading, and `test/tools/test_inlay_assembly_stl.py` the STL
writer and silhouette of the assembly tool.

Open CASCADE reads the written STEP files as one valid solid whose volume
differs from the page's by under 1e-9 relative, on the 4 designs of
`test/ocp-designs.txt` and on 60 random layouts.

## Limits

- The pocket walls are vertical. A part with a chamfer or a rounded
  underside fits in the straight pocket of its widest outline.
- An outline is the silhouette from above. A part with an overhang above a
  narrower base is pocketed to its widest extent.
- The panel's place inside the bench case is not read; the bench's outline
  is the case's with the emergency stop.
- The emergency stop's turn about its axis is not read; its head is round.
- The servo node(9x) outline is read from a model that is not in this repository; the committed polygon is checked against it only where the model is at hand.
- The checks use the outlines with 0.1mm raster accuracy; the outline is
  within 0.1mm of the traced boundary.
- No cable, connector or lead outside a case is modeled.
- Not measured: how an inlay printed in TPU or milled from foam holds the
  devices; the clearance of 0.5mm is a start value.
