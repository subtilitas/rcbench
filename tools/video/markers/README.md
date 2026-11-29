# Cut markers

`cut-markers.html` is a page for placing cut markers on a soundtrack by ear. It runs in a browser from the file, on a phone or a desktop. The marker list it gives sets the shot times of an intro (`../intros/`).

## Use

1. Open `cut-markers.html` in a browser.
2. LOAD TRACK picks an audio file from the device. The page draws its waveform. The file stays on the device.
3. PLAY starts the track. SHORT, MEDIUM and LONG place a marker at the playhead, also while the track plays.
4. LIST shows the markers by time and as JSON. COPY puts the JSON on the clipboard.

## Display

- Scope: the waveform with the playhead fixed in the centre. It shows 6s; `-`, `+` or a pinch set 2s to 20s. A drag moves the track.
- Overview: the whole track in one line with every marker. A touch jumps to that time.
- Readout: the time in seconds with 2 decimals and the frame at 30 frames a second.
- CLICK plays a tone of 30ms at 1900Hz on every mark during playback.
- A beat grid from a tempo in beats per minute and a first beat is in LIST. It is off at the start.

## Markers

| Type | Shape | Meaning | Placing |
|---|---|---|---|
| Short | 3 triangles | a triplet of 3 cuts | the first press sets the first mark, the second the last. The middle mark lies halfway between them. |
| Medium | square | one take of 1s to 5s | one press |
| Long | circle | one take of 6s or more | one press |

A take runs from its mark to the next mark, the last one to the end of the track. The page shows each take's length. It flags a medium take outside 3s to 5s and a long take under 6s.

A touch on a marker selects it. The edit row then moves it by 1 frame (0.033s) or 0.1s, changes its type, deletes it or plays from 1s before it. UNDO takes back up to 60 changes.

## The list

```json
{"track": "The Challenger", "length_s": 95.53, "fps": 30,
 "markers": [
  {"t": 0, "type": "long"},
  {"t": 36.019, "type": "short", "marks": [36.019, 37.016, 38.012]},
  {"t": 50.019, "type": "medium"}
 ]}
```

Times are in seconds with 3 decimals. LOAD LIST takes a copied list back in. The browser's storage keeps the markers per track name and length.

## Limits

- The middle mark of a short marker cannot be moved on its own. A triplet with uneven steps needs separate markers.
- The page flags a medium take under 3s. The intros use medium takes from 1s.
- A press during playback carries the reaction time of the person. The edit row and CLICK correct it.
- CLICK fires from the display's frame loop; its timing error is up to 1 display frame, about 17ms at 60Hz.
- The page loads its two fonts from Google Fonts and falls back to the system font without a network.
- No test covers the page.
