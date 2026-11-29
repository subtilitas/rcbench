# Intros

An intro is a title film for one component: music, text cards, no voice, 1920 x 1080 at 30 frames a second. Each file here is the shot list of one film.

| File | Component | Shots | Cards | Long | Medium | Short |
|---|---|---|---|---|---|---|
| `bench.json` | the bench: case, panel, rbmod carrier, IOmcu, emergency stop | 34 | 25 | 4 | 21 | 9 |
| `dial.json` | the Dial: M5Stack Dial in the printed base | 21 | 14 | 4 | 11 | 6 |
| `sensor-node.json` | the remote INA228 sensor node with 2 XT90 plugs | 21 | 14 | 3 | 12 | 6 |

No film is rendered. No track is chosen. Every `from` and `to` is `null`.

## Slots

A shot names a slot, not a time. The slots are the marker types of the cut marker tool.

| Slot | Take | Use |
|---|---|---|
| `long` | 6s or more | the opening macro, the exploded view, the end title |
| `medium` | 1s to 5s | one feature card on a jump cut. A card of two lines needs 2s or more. |
| `short` | three cuts in a row on one triplet marker | the title and the closing of a case. Short shots come in runs of three. |

The times come from the track: the owner places markers by ear, and each shot takes its time from a marker of its slot. A marker may also time a text line or a movement inside a shot.

## Structure

The three films share one order.

| Part | Slots | Content |
|---|---|---|
| A | long | macro view, fade in from black |
| B | short | three hard cuts of the whole component; the title stands on the third |
| C | medium | the component turns; one feature card on each jump cut |
| D | long, short | the exploded view. On the bench a triplet names the three boards. |
| E | medium | cards on the parts inside |
| F | short | the component closes in three cuts |
| G | medium | last cards |
| H | long | end title, 3 link codes, 4 credit lines |

In the end title the picture alone fades to black over the last 2.5s. Title, link codes and credits stay to the last frame.

## Keys

| Key | Content |
|---|---|
| `models` | the STEP models and screen sources of the film |
| `shots[].slot` | `long`, `medium` or `short` |
| `shots[].view`, `move` | camera view and movement |
| `shots[].text` | `big` of 22 characters at most, `small` of 34 at most or `null` |
| `shots[].source` | the file, and the line, that holds the card's fact |
| `end` | title, link contents, credit lines |
| `open` | what is not settled or not known for this film |

## Source

`tools/gen_intros.py` holds the three lists as data and writes the files. `tools/gen_intros.py --check` exits with 1 when a file differs from that data. A list that has its times set is edited in its JSON file from then on, and its data in the generator is removed.

The markers come from `../markers/cut-markers.html`.

## Check

```
tools/intro_check.py
```

It checks slots, runs of short shots, card lengths and that each `source` names a file. Once times are set it checks each take against its slot, that the shots join and that the last one ends at `length_s`. The line number of a `source` is not checked.

## Limits

- The views are written from the models' descriptions. No view is tried in a 3D scene.
- `open` in each file lists the points that need the owner or a measurement.
- The rsn9 intro is not here: its shot list is `projects/rcbench/rsn9/intro/` in the kicad repository.
