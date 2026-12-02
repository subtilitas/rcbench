# sprechtext: German pronunciation page

A static web page for the German narration of the rcbench build film (rbmod V2 carrier). The speaker picks, for each
of 38 special terms (part names, abbreviations, pin names, English UI words), the spoken form to use in the recording.
The page writes the choices into a file `german.dat`, which the speaker downloads and sends back.

- Page: <https://subtilitas.github.io/rcbench/sprechtext/>
- Terms and variants: [`data/terms.json`](data/terms.json)
- File format: [`docs/Format.md`](docs/Format.md)

<!-- coverage -->Line coverage of `dat.js`: 98.8 % (84 of 85 lines).<!-- /coverage -->

## Use

1. Open the page. Each term shows one line of the German script where it occurs.
2. Tick one variant per term, or type an own form into the field. An own form wins over a tick.
3. Press "german.dat herunterladen" and send the file.

Choices stay in the browser's local storage until "Alles zurücksetzen". A saved `german.dat` loads back with
"german.dat laden".

## Read a german.dat

```bash
node -e 'const d=require("./dat.js");console.log(d.parse(require("fs").readFileSync("german.dat","utf8")).picks)'
```

## Development

Requires Node.js 24. No dependencies. Run the commands below inside `sprechtext/`.

```bash
node --test "test/*.test.mjs"                       # tests
node tools/coverage-readme.mjs          # update the coverage line above
node tools/coverage-readme.mjs --check  # fail when the coverage line is stale (CI)
python3 -m http.server 8000             # serve the page locally at http://localhost:8000
```

## Workflow

The job `sprechtext` of `.github/workflows/pages.yml` runs the tests and the coverage line check, and keeps
`index.html`, `dat.js` and `data/terms.json` as an artifact. The deploy job of the same workflow publishes them in
`sprechtext/` of the rcbench GitHub Pages site.

## Limitations

- The page needs JavaScript and a browser with `fetch` and `Blob` downloads. On iOS before 13 the download opens as
  text in a new view instead of saving a file.
- Choices are stored per browser. Another browser or a private window starts empty; "german.dat laden" restores them.
