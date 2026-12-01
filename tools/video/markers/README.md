# Cut markers

`cut-markers.html` is a page for placing cut markers on a soundtrack by ear. It runs in a browser from the file, on a phone or a desktop. The marker list it gives sets the shot times of an intro (`../intros/`).

## Use

1. Open `cut-markers.html` in a browser.
2. LOAD TRACK picks an audio file from the device. The page draws its waveform. The file stays on the device.
3. PLAY starts the track. SHORT, MEDIUM and LONG place a marker at the playhead, also while the track plays.
4. LIST shows the markers by time and as JSON. COPY puts the JSON on the clipboard.
5. LOAD FRAMES picks a frames file: one still per shot of an intro. PLACE puts the next shot at the playhead (see [Shot frames](#shot-frames)).
6. MUSIC opens the audio library of YouTube Studio (`https://studio.youtube.com/channel/UC/music`) in a new tab. It needs a signed-in Google account. A track downloaded there is loaded with LOAD TRACK.

## Display

- Scope: the waveform with the playhead fixed in the centre. It shows 6s; `-`, `+` or a pinch set 2s to 20s. A drag moves the track.
- Overview: the whole track in one line with every marker. A touch jumps to that time.
- Readout: the time in seconds with 2 decimals and the frame at 30 frames a second.
- CLICK plays a tone of 30ms at 1900Hz on every mark during playback.
- A beat grid from a tempo in beats per minute and a first beat is in LIST. It is off at the start.
- LP low-passes the waveform of the scope (see [Low-pass on the scope](#low-pass-on-the-scope)). It is off at the start.
- Below 960px width the bar shows TRACK and FRAMES for LOAD TRACK and LOAD FRAMES. The bar stays one row down to 800px.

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
 ],
 "shots": [
  {"id": "A1", "t": 0},
  {"id": "A2", "t": 36.019}
 ]}
```

Times are in seconds with 3 decimals. `shots` holds the placed shots by time and is absent when no shot is placed. LOAD LIST takes a copied list back in. A list with `markers` replaces the markers, also when it holds none; a list without it keeps them. A list with `shots` replaces the shot places; a list without it keeps them. The browser's storage keeps the markers per track name and length.

## Shot frames

A frames file holds one rendered still per shot of a film. The page shows the stills on the scope at the times they are placed, to show which picture comes at which point of the music.

```json
{"film": "bench-intro", "source": "tools/video/intros/bench.json at 7c8510898",
 "frame": [640, 360],
 "shots": [
  {"id": "A1", "slot": "long", "desc": "Macro across the emergency stop head, focus pulls to the display glass",
   "text": {"big": "RCBENCH", "small": "MOTOR, ESC AND SERVO TEST BENCH"},
   "img": "data:image/jpeg;base64,...."}
 ]}
```

- `id` is required and unique; a shot without one, or with a repeated one, is skipped.
- `slot` is `long`, `medium` or `short`. `text` is the card text or `null`. `img` is a `data:image/...` URL.
- `frame` is the width and height of a still in pixels. It sets the shape of the thumbnails, 16:9 when absent.
- Other keys are ignored.

LOAD FRAMES reads the file. A frames file pasted into LOAD A LIST in LIST loads the same way. The page tells the two apart by the shots: a frames file's shots carry an `id` and no `t`, a list's shots carry a `t`.

The strip under the overview shows every shot: thumbnail, id, slot, description and card text. It is hidden while no frames file is loaded and while the edit row is open. It scrolls sideways.

- PLACE puts the picked shot at the playhead, also while the track plays. The first unplaced shot in file order is picked at the start and after every place, so placing in order is one tap per shot.
- A tap on a card picks that shot. A placed shot shows its time on the card and PLACE reads MOVE. Placing it again moves it; a shot has one place.

On the scope a placed shot has a blue line at its time, its thumbnail at the bottom, one third of the scope height and at most 120px, and its id on a tab above the thumbnail. A shot's picture holds until the next placed shot. A faint blue band marks that time, and the thumbnail stays at the left edge of the scope while its shot holds. The overview shows a blue tick in its lower half per placed shot.

A tap on a thumbnail selects its shot. A tap near a line selects the nearest marker or shot within 26px; a marker wins when both are equally near. The edit row then moves the shot by 1 frame (0.033s) or 0.1s, snaps it to the nearest cut (any mark, also the middle mark of a short marker), unplaces it or plays from 1s before it. Its text gives how long the picture holds and how far the nearest marker is.

SNAP SHOTS TO MARKERS IN ORDER in LIST puts shot 1 of the file on the first cut, shot 2 on the second and so on; a short marker counts as 3 cuts. Shots beyond the last cut keep their place. UNDO covers every place, move, snap and unplace.

REMOVE FRAMES in LIST unloads the file. The shot places stay.

### Storage of shots

- The shot places are kept per track name and length in the browser's storage, next to the markers.
- The frames file is kept in the browser's IndexedDB under its film name. After a reload the page loads the frames file of the last film from there. Where IndexedDB is not available, LOAD FRAMES is needed again after a reload.
- The images are never put in the browser's localStorage: a file of 1MB to 2MB would exceed its quota.

## Low-pass on the scope

LP draws the scope from a low-passed copy of the track, so kick and bass stand out. Playback stays the unfiltered file. The overview stays unfiltered.

- The cutoff is in LIST, 40Hz to 2000Hz, 150Hz at the start.
- The filter is a second-order low-pass with a linear Q of 0.707, a Butterworth response. The Web Audio API takes the low-pass Q in dB, so the page sets -3.01dB.
- The page renders the decoded track through the filter in an offline audio context, mono at 16kHz. It normalises the result: the loudest point fills the scope.
- The scope shows "filtering..." while a cutoff renders. Each cutoff renders once per track and is kept. A later cutoff wins over one still rendering.
- LP needs a decoded track. With the example, or a file the browser plays but cannot decode, LP is disabled.

## Limits

- The middle mark of a short marker cannot be moved on its own. A triplet with uneven steps needs separate markers.
- The page flags a medium take under 3s. The intros use medium takes from 1s.
- A press during playback carries the reaction time of the person. The edit row and CLICK correct it.
- CLICK fires from the display's frame loop; its timing error is up to 1 display frame, about 17ms at 60Hz.
- The low-pass delays the drawn waveform by its group delay: about 1.5ms at 150Hz and 5.6ms at 40Hz, under 1 frame. The page does not correct it.
- Rendering the low-pass takes time and memory for the whole track at 16kHz mono, about 11MB for 3 minutes. Its duration on a phone is not measured.
- A shot place whose id is not in the loaded frames file still shows on the scope as a line and an id, without a picture.
- A frames file of 34 shots, 954KB, loads in 0.9s in headless Chromium on Linux at 844 x 390px. It is not tested on a phone.
- IndexedDB on a page opened from a file is tested in Chromium on Linux only.
- The page loads its two fonts from Google Fonts and falls back to the system font without a network.
- No test in the repository covers the page.
