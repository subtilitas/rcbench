# german.dat format 1

UTF-8 text with LF line ends. Written by `GermanDat.build` in `dat.js`, read by `GermanDat.parse`.

| Line | Content |
| --- | --- |
| 1 | `# rcbench-sprechtext german.dat` |
| 2 | `format 1` |
| 3 | `terms N`, where N is the number of terms in `data/terms.json` when the file was written |
| 4 and later | one line per term: `id`, TAB, choice, TAB, spoken form |

Choice values:

| Choice | Meaning | Spoken form |
| --- | --- | --- |
| `1` ... `n` | variant number, 1-based, in `data/terms.json` order | the variant's text |
| `own` | the speaker's own text | that text |
| `-` | nothing chosen | empty |

Tabs and line breaks inside a spoken form are written as single spaces. An own text wins over a ticked variant.

Example:

```
# rcbench-sprechtext german.dat
format 1
terms 38
rcbench	1	Er Zeh Bensch
xt60	own	Ix Teh sechzig
can	-	
```

`parse` rejects a file whose first three lines differ from this layout, a term line without exactly 3 fields, a
choice that is not a number from 1, `own` or `-`, and a file whose number of term lines differs from N. The error message names the line number.
