# web/shared

What the configurator, the web flasher, the log viewer and the inlay creator
have in common. Each app imports these files from its own sources, and its
build holds them: no app loads a file from another address, and the content
security rules of the pages are unchanged. The folder has no dependency.

| File | Content | Used by |
|---|---|---|
| `tokens.css` | The color tokens of the light and the dark theme: page, surface, key, ink, muted, border, accent, danger, ok, warn, note and the backgrounds of the last four. Written by `tools/gen_web_tokens.py`. | all four, through `shell.css` |
| `series.css` | The 8 categorical colors `--s1` to `--s8`, for each theme. | log viewer, inlay creator |
| `nav.css` | The rules of the links to the other pages. Written by `tools/web_nav.py`, which writes them into `web/panel-sim/index.html` too. | all four, through `shell.css` |
| `shell.css` | Imports `tokens.css` and `nav.css`, then the base rules, the header (`.top`), the language switch (`.lang`), the page column (`.page`) and the card (`.card`). | all four |
| `tools.css` | The helper classes `.muted`, `.small` and `.mono`, the primary and the disabled button, the notes (`.note`). | flasher, log viewer, inlay creator |
| `lang.ts` | The two languages, the stored choice, the start language, the switch in the header, the text of a string pair. | all four |
| `size.ts` | The size check of a build, with the budgets of the app as arguments. Not part of any page. | the four `tools/size.ts` |

An app imports `shell.css` first in its `src/style.css` and adds its own rules
and tokens after it. A page that sets a shared token for the printer does so
inside `@media print`.

## Colors

A token has one value in the light theme and one in the dark theme. Apps do
not define a shared token again; `test/tokens.test.ts` fails when one does.
The text and status colors read at 4.5:1 or more on the surface and on the
page background in both themes.

The values are those of the panel. `shared/theme/ui_theme.c` is the one table
of colors; `tools/gen_web_tokens.py` writes `tokens.css`, the tokens of the
help's sheet (`help/site/help.css`), those of `privacy/index.html` and `web/panel-sim/index.html`, and the icon
of every page. Its `--check` runs in CI (continuous integration). It fails when
a file differs from the table and when a pair is under its contrast: 7:1 for
the text and the muted text of the light theme, 4.5:1 for every other ink, 3:1
for a border.

## Shapes

A card is cut at two corners where the browser knows `corner-shape`, else it
has square ones. A key has round corners of 8px. The page's name stands in the
tag of the panel's home key. The chosen part of a choice is raised and has its
word in the accent. The keyboard focus is a line of 3px in the accent.

The configurator's PDF export reads `tokens.css` and its own `src/style.css`
as one text, so the print set and the tokens it does not set again come from
both files.

## Language

All four apps keep the chosen language in `localStorage` under the key
`rcbench.lang`: the text `en` or `de`. The pages share one origin, so a pick
on one page holds on the others.

| Step | Source, first match |
|---|---|
| Start language | `rcbench.lang`; the language of an earlier version of the app; the browser language (`navigator.languages[0]`: German for a value that starts with `de`, else English). |
| A pick | Written to `rcbench.lang`. |

The language of an earlier version is read from these keys when `rcbench.lang`
holds none. The key of the app itself is read first, then the others in this
order. The language found is written to `rcbench.lang`. The old key stays as it
is and is never written again.

| Key | Content | Read as |
|---|---|---|
| `rcbench.configurator` | `{"v":1,"setup":"...","lang":"de"}` | the member `lang`, when `v` is `1` |
| `rcbench.flasher` | `{"v":1,"lang":"de"}` | the member `lang` |
| `rcbench-inlay-lang` | `de` | the text itself |

A value other than `en` and `de`, a text of more than 4096 characters, a text
that is no JSON where JSON is expected, a store that throws and a missing store
read as no choice. A store that refuses the write keeps the page at work: the
language holds until the page closes. The configurator's link carries the
language in the key `l` of its hash; that key wins over the stored choice and
is not stored.

`lang.ts` also holds `pick` (the string of a pair `[English, German]`) and
`fill` (a text with its `{name}` replaced; a name without a value stays).

## Size check

`size.ts` measures a build in `dist/` after `npm run build`. The initial load
is `index.html`, the files it names under the page's address and the static
imports of those scripts (a dynamic `import()` is not followed). The total is
every file of `dist/`, less the folders an app names as outside the budget (the
configurator's `pictures/`). The check fails when a figure is over its budget,
when a folder an app forbids is in the build (the flasher's `fw/`) or when
`index.html` names a file of a folder outside the budget. Each app's
`tools/size.ts` holds its budgets.

## Tests

`test/` holds the tests of the folder. Each app's `npm test` runs them, with
the app's own tests. They cover the language (the old keys, a store that
refuses, the switch), the size check (a build in a folder of its own) and the
tokens (contrast, one definition, the imports of the four apps).
