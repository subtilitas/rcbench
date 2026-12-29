# Contributing to rcbench

Read these rules before making a substantial change. CI (continuous
integration) enforces the checks that can be automated.

## Licensing rule

**Protocols are implemented from published specifications or from captures of
the wire, never from another implementation.**

Nearly every open implementation of the protocols this bench speaks (ESC
(electronic speed controller) serial, receiver buses, telemetry) is GPL (GNU
General Public License) or AGPL (GNU Affero General Public License), and this
repository is MIT (Massachusetts Institute of Technology). A decoder written by
reading GPL source cannot be relicensed by rewording it.

- Work from the specification, a datasheet, or a capture of the wire.
- If you have read a GPL implementation of the thing you are writing, say so in
  the pull request; somebody else writes it.
- Permissive references may be read for confirmation: PX4's decoders (BSD,
  Berkeley Software Distribution licence) and the MIT reference code for
  SRXL2, JETI EX Bus, DShot and DroneCAN. The code here is written
  independently of them.

A protocol with no published description and no capture of its wire is not
implemented. The programming protocol of KST and Chaservo servos has no
published description and is written from captures made on hardware the
project owns, and so is that of Hitec's classic servos. The parameters of ESCs with BLHeli_32 firmware and remote
configuration over JETI EX Bus are recorded as not planned for this reason.

## Safety-relevant code

These rules apply to any code that can drive an output. The reasoning is
in [Safety](docs/Safety.md).

- **Fail safe by absence.** When a signal stops, stop driving. Never require a
  message to arrive in order to be safe.
- **Refuse and clamp are different answers.** A configuration mistake (an
  endpoint no servo can take) is refused, atomically, leaving the previous
  value. A command outside its range is clamped.
- **A stop latches.** Nothing switches back to ARMED on its own, including the link coming
  back.
- **The IOmcu does not ask permission** to protect hardware. It acts and
  reports afterwards.

## What CI checks

`./rc` runs what CI runs. It runs on Linux and in Git Bash on Windows with Python
3.11 or newer, as `./rc` or as `python rc`:

```bash
./rc setup             # the tools this machine lacks; --install gets those that need no administrator rights
./rc check --changed   # before a push: every CI job the change concerns, the cheap ones first
./rc test arming       # the tests whose name matches; without a pattern all of them
./rc build iomcu panel # firmware images, with the options and image checks of CI
./rc render overview   # a screen into docs/img/; with --de the German one into docs/img/de/
```

`./rc help` names the other commands, among them `size`, `release` and `list`, and
`./rc help check` the options of one.

`./rc check --changed` ends with what did not run and why: a tool this machine
lacks, a test case that was skipped, what is left to CI with the command that
runs it, and the jobs the change does not concern. It exits with 0 when
everything it started ran and passed, 1 when a check failed and 2 when one could
not run. `--base` names the branch a pull request goes to when that is not `main`;
`--plan` names the jobs and runs none. `./rc check --fast` runs the checks of
every change alone.

The commands stand in `.github/workflows/`. `tools/checks.toml` adds to each job
the paths it concerns, its needs, and the reason when `rc` leaves it to CI. A
new job needs a table there; `./rc list --check`, a step of `ci.yml`, fails
without one, and on a step that is neither a check nor named there.

CI uses cppcheck 2.17.1 and clang-tidy 22.1.8; another release finds other
things. `./rc list tools` names a release that differs.

cppcheck also runs over `firmware/` and the pin drivers in
`protocols/*/rp2350/`, with the warning, performance and portability
classes and without the style class; the two commands are in
`.github/workflows/ci.yml`. clang-tidy does not run over `firmware/` or a
pin driver: it needs the ESP-IDF and pico-sdk headers.

CI runs the checks in parallel jobs on Ubuntu 26.04: the build and
ctest, the sanitizer run, the coverage check, the checks that hold prose and
generated files to the tree, and the frame-cost ceilings. The job named
`Host suite, coverage and the checks that hold prose to the tree` ends last
and fails when any of them, the tools' pytest cases or the file manager's
browser test does not succeed; the branch ruleset requires it.
The upload of the coverage report to Codecov runs in a job of its own that
the required job does not need: an outage of Codecov fails that job and
blocks no merge. The coverage gate is `coverage.py --check`, which runs
offline in the required set.
clang-tidy runs in 3 parallel jobs over a third of the files each, joined by
`Lint and static analysis`. cppcheck runs in 4 over `shared/`, `protocols/` and
`test/host/` and in one over `firmware/` and the pin drivers; the job named
`cppcheck` joins them and is the check the branch ruleset requires.
`tools/ci_shards.py` splits the files, and its `--check` fails unless every C
file is in exactly one job of each analyser: a new folder with C files needs an
entry in `ROOTS` there. cppcheck keeps its build directory between runs. A pull
request that changes `shared/text/include/ui_text.def` makes cppcheck read about
nine tenths of the files again.
Only a run on `main` saves the directory; a pull request restores it.

A pull request builds the firmware images its changes can reach
(`tools/ci_changes.py`). The tool follows the CMake files of each project, so a
module added there needs no entry. A file no list knows starts every image. The
checks `IOmcu`, `Panel` and `Doxygen comments` hold for the base they ran
against: a run on a pull request whose base is not `main` reports them as
`... (base is not main)`, so after its base is changed to `main` the pull
request needs the label `ci` again.
The panel is built in the configuration of a release on every pull request that
reaches it: `release.yml` and `ci.yml` call the same `panel.yml` and
`iomcu.yml`.

The coverage figures are gcov's counts for the gcc of that runner. The table
per file is in the summary of the CI run and in its `coverage` artifact. The
READMEs state the total in whole percent. When the check asks for a new one,
write it from the artifact: `python3 tools/coverage.py --from-json coverage.json`.
Coverage that falls a little with each change ends at this check: once it is
more than 1 percentage point below the figure, only a commit that lowers the
figure in both READMEs passes, and the pull request says why. The floors have no
tolerance. Codecov compares each pull request with its base and holds the lines
it adds to 90%; its result blocks no merge.

The check `Web apps` of `pages.yml` reports on every pull request that
carries the label `ci`. It passes when the pull request touches no web part
(the paths are in `tools/pages_changes.py`), and fails when a web job that is
needed failed, was cancelled or was skipped.

A change fails if:

- coverage drops below 94% overall, or any single file below 85%;
- the branches taken in `shared/safety`, in `shared/outputs` or in the files that
  read input from outside drop below the group's floor, or those of one file
  below the floor of a file (`BRANCH_FLOORS` and `BRANCH_LOW` in
  `tools/coverage.py`). The message names the file and its value;
- a C file under `shared/`, or under `protocols/` outside a module's
  `rp2350/` folder, is in no `CMakeLists.txt` of its module
  (`tools/module_sources.py --check`), lies in a folder whose files lie in
  subfolders ([A file in a subfolder](docs/Building.md#a-file-in-a-subfolder)),
  is not compiled into the host suite, is linked by no test or, under `shared/`,
  is reached by no source under `firmware/`, or the coverage figure in `README.md` or `README-de.md` is more
  than 1 percentage point from the measurement;
- a C file under `firmware/node/main`, `firmware/nodecore`, `firmware/devota` or
  `firmware/rpbb/core` is neither compiled into the host suite nor named in
  `NO_HOST_TEST` of `tools/coverage.py`, or is both;
- a module under `protocols/` breaks a rule of
  [Where code goes](#where-code-goes): `tools/check_protocols.py` names the
  file and the include, the header that does not compile as C11 or C++17,
  or the part that is missing;
- the text two pin drivers of `protocols/` share, between the marks
  `same text`, differs between them (`tools/check_same_text.py --check`);
- a module includes a header of its own or a higher level, or one its line in
  `tools/layers.txt` does not name: `tools/check_layers.py --check` names the
  file, the line and what to do
  ([Layers](docs/Building.md#layers));
- a file begins with a word its folder's line in `tools/prefixes.txt` does not
  name, or a header declares a function with a short form (`nsp_`) that stands
  there for another header, or not at all: `tools/check_prefixes.py --check`;
- a module's CMake file does not name a module it includes, or names one it
  includes nothing of: `tools/check_cmake_edges.py --check`;
- a C file names a register, a flag or a minor of the link and does not include
  the header of its page, or includes the header of a page it names nothing of:
  `tools/check_link_pages.py --check`; `--write` corrects the include lines;
- a screen's render changes and the committed images in `docs/img/` were not
  regenerated with `tools/render_ui.py`. Review the new images before
  committing them;
- the panel image is larger than the smaller of its two update slots, or
  the panel build lacks the IOmcu image, the touch injector or exFAT, or
  the build without the injector holds its code;
- an IOmcu core's deepest chain, one interrupt and 256 bytes exceed
  its stack ([Performance](docs/Performance.md#stacks)), or a stack figure
  or a count of calls not followed that Performance or `testbench/OPEN.md` gives
  differs from the build;
- a file over 1,000 code lines (lines that are not blank and not
  comment-only) is not in `tools/check_sizes.txt` with the reason it stays
  whole, a listed file is at or under 1,000 code lines, or a listed
  line count is outside its tolerance;
- a string overflows where it is drawn, in English or in German, and is not
  one of the overflows `tools/render_ui.py` lists as known;
- a page states a protocol version, a timing, a pin, a coverage floor, a
  stack margin, a servo test constant or an ESP-IDF or pico-sdk tag that
  differs
  from the constant in the headers, the tools or `ci.yml`. A reworded
  sentence takes its entry in `FACTS` in `tools/check_docs.py` along;
- a compile command of the sanitizer build lacks one of
  `-fsanitize=address,undefined`, `-fno-sanitize-recover=all` and
  `-fno-omit-frame-pointer`;
- a case under `test/tools/` fails;
- a C file the pull request adds has a Doxygen warning, a line it changes
  carries one, a C file it changes has no `@file` block, the tree has a
  warning that `tools/doc_check_baseline.txt` does not list, or the
  baseline lists one that the tree does not produce ([Comments](#comments));
- a source file has no SPDX (Software Package Data Exchange) line, a wiki page
  has no German counterpart, or a link goes nowhere;
- a page counts "more than N" of what the tree has fewer of; `STATUS.md` names
  a suite CMake does not build; the list of suites in `test/host/CMakeLists.txt`
  is not one name a line, sorted; a suite has no
  `@brief` (`python3 tools/gen_status_suites.py --check`); `STATUS.md` has more
  than 4,000 words. Counts that grow with every change are floors
  in the pages; `python3 tools/check_docs.py --figures` prints them;
- a released section of `CHANGELOG.md` differs from the one at its tag and is
  not pinned in `tools/changelog_changed.txt`, or two unreleased entries have
  the same first 60 characters or share 65% of their words;
- the module tree in `docs/Building.md`
  disagrees with what CMake builds;
- a test fails to build under `-Wall -Wextra -Werror -Wshadow -Wconversion
  -Wno-sign-conversion`, the flags of the libraries;
- clang-tidy or cppcheck reports a finding in `shared/`, `protocols/` or
  `test/host/`, or ruff reports anything. clang-tidy treats every warning as an
  error (`WarningsAsErrors`) and cppcheck exits with 1 on any finding
  (`--error-exitcode=1`). The disabled checks are listed with their reasons in
  `.clang-tidy`, `test/host/.clang-tidy` (the tests only) and
  `.cppcheck-suppress`; suppress a false positive inline with the reason, not
  by widening the list. `test/host/render_screen.c` and `bench_frame.c` are
  not in the clang-tidy run; cppcheck reads them.

The suite also runs under AddressSanitizer and UBSan
(UndefinedBehaviorSanitizer). Run a parser change that way before pushing; the
parsers are fed malformed input by design.

The `esc_parity` test of the suite needs Python 3. It reads 3000 changed
profiles with `tools/gen_esc_profiles.py` and with the card reader and
fails on a file the two read differently. A change to a rule of one of the
two changes the other in the same pull request. A failure prints the seed,
the case number and the file:

```bash
python3 test/host/fuzz_parity.py test/host/build/esc_parse_dump --seed 1 --count 1500
```

Formatting is not enforced. Match the file you are in.

## Mutation check

`tools/mutate.py` changes one line of `shared/` or of a core under
`protocols/` at a time in a copy of the
tree, builds the host suite and runs it. The copy holds `shared/`,
`protocols/`, `test/host/`, `firmware/iomcu/` and
`tools/gen_esc_profiles.py`. It takes the lines the working tree
changes against the merge base with `origin/main` (`--base` for another
ref, `--files` for every line of the files named) and makes three kinds of
change: a comparison flipped to its neighbour, an integer or an upper-case
constant beside a comparison plus 1 and minus 1, and an assignment through
a pointer, to a member or to an element dropped. A change the suite passes
with is a survivor: no test tells that line from the changed one.

```bash
python3 tools/mutate.py                       # this change
python3 tools/mutate.py --list                # the mutants, without a run
python3 tools/mutate.py --files shared/safety/heartbeat.c --max-mutants 0
```

It runs at most 60 mutants and stops starting new ones after 1200s; a run
ends within 2700s. The working tree is not written. CI runs it on every
pull request and puts the survivors in the job summary; a survivor does not
fail the job. Answer each survivor of a change with a test, or say in the
pull request why the two lines behave the same.

`mutation.yml` runs the mutants of every line of `shared/safety` and
`shared/outputs` (more than 10,000 mutants) each Sunday at 03:17 UTC and on
demand. It has no mutant limit and runs in 12 shards. 6 of them run at a time.
`shared/safety` leads the list, `arming.c`, `heartbeat.c`, `stop_latch.c`,
`touch_loss.c` and `prog5v_lost.c` at its head, and shard i takes every 12th
mutant from place i (`--first`, `--shard i/12`). A shard starts no mutant after
18000s, stops one build or suite run after 600s and ends within 21000s. At 84s a
mutant on a hosted runner a shard runs about 214 mutants: every mutant of
`shared/safety` runs every week, and a part of those of
`shared/outputs`. That part starts a tenth of its list further with each run
(`--turn`), so 10 runs in a row reach every file. A shard that leaves mutants
unrun says so in a warning annotation and in its summary, with the count for each
file. The result is the job summaries and the artifacts `mutation-full-0` to
`mutation-full-11`. `tools/check_mutants.py` prints the counts; `--check` holds
these sentences to them in CI, and `--update` writes the shards, the budget and
the mutants of a shard.

### Accepted survivors

`test/mutation_accepted.toml` lists the survivors that are known, each line of
code with the reason. The last job of `mutation.yml` compares the run with it:

- a survivor in `shared/safety` that is not in the list fails the run;
- a survivor in `shared/outputs` that is not in the list is named in the
  summary;
- an entry whose mutants the suite kills is named in the summary: take it out;
- a shard without a result fails the run.

Answer a new survivor with a test that fails on the changed line. Where the two
lines do the same, or the difference is wanted, add an entry:

```sh
gh run download RUN_ID -D results            # the artifacts of the run
git checkout COMMIT                          # the commit it ran on
python3 tools/mutation_accepted.py --entries results
```

It prints each new survivor as an entry with an empty `reason`. Copy the entry
to its place in the list, sorted by path, function and line, and write the
reason: why the change makes no difference, or which case is missing. An entry
names the line by its function and its code, not by its number.
`python3 tools/mutation_accepted.py --check` runs in CI and fails on an entry
whose line is not in the tree: a change of that line takes the entry along.

## Where code goes

- `shared/` is pure C with no vendor SDK (software development kit): no ESP-IDF
  (Espressif Internet-of-Things Development Framework), no pico-sdk, no
  FreeRTOS types. It compiles into the panel firmware, the IOmcu firmware
  and the host suite from one directory. Everything that decides something
  belongs there, so it is tested on the host.
- `protocols/` holds one module per interface to external hardware: a
  wire protocol, and the RP2350 PIO (programmable input/output) program
  that puts it on a pin. A module is built in other pico-sdk projects, C
  and C++, without the rest of this repository. `protocols/<name>/` holds
  three parts:
  - a core in C11 that includes C standard headers and its own headers
    only, declares its interface inside `extern "C"`, and is tested by the
    host suite;
  - the pin driver in `protocols/<name>/rp2350/`: the `.pio` program and
    the C around it. It includes the module's core and pico-sdk headers
    only. Its header includes no pico-sdk header. A driver on a
    fixed-function block of the chip, such as an I2C block, has no `.pio`
    program, and its `README.md` says "no PIO program";
  - a `README.md`: what the module does, its constraints with numbers, its
    interface, the CMake lines that add it to another project, and a section
    "Tests" with the suites that hold it;
  - a `LICENSE`: the repository's, and behind it the terms of each file that
    stands under others, with the file's path and the SPDX id.

  A module's `CMakeLists.txt` builds the library `rcbench_<name>` and, in a
  pico-sdk build, the INTERFACE library `rcbench_<name>_rp2350`. It names no
  other module. A limit a module shares with this project is the module's
  own constant, and the caller holds the two equal with a `_Static_assert`.
  A module without a pin driver says "no pin driver" in its `README.md`.
  `tools/check_protocols.py` checks, per module: the parts above; that no
  include names a path with a `..` component or an absolute path, and that
  `#import` and `%:include` are read like `#include`; an `#include_next`
  fails unless it names a C standard header or, in a C file under
  `rp2350/`, a pico-sdk header, because it reaches the next file of that
  name on the include path, outside the module; a macro include fails,
  because the tool does not expand macros, and so does a token after an
  include operand; the name `__has_include` or `__has_include_next`
  outside a literal fails, as a call and as the body of a macro, and passes
  as the operand of `#ifdef`, `#ifndef`, `#elifdef` and `#elifndef`, and as
  the operand of a `defined` term (`defined NAME`, `defined(NAME)`) on an
  `#if` or `#elif` line that holds nothing but such terms, white space,
  `(`, `)`, `!`, `&` and `|`, the line being the directive's line as GCC
  reads it, which a comment or raw string literal across a line break
  continues; with any other token on that line the name
  fails (`#if X || defined(__has_include)`), because a macro can take
  `defined` into an argument and paste it to another name, and it fails
  after a `defined` joined to the identifier before it (`$defined`); a
  line of only `#` or
  `%:`, any trigraph
  (`??` followed by one of `= / ' ( ) ! < > -`) anywhere in the C (in a
  `.pio` file, the C pioasm writes) and a NUL byte anywhere in the file
  fail, because they can hide an include (ISO C11 and C17 read `??/` as a
  backslash and `??'` as `^`, and GCC reads a NUL as a blank); a leading
  UTF-8 byte order mark, form feed and vertical tab are read, CRLF and a
  lone CR end a line, a backslash followed by blanks and a newline joins
  the lines, and a quote without its closing quote runs to the line end,
  a backslash before that line end escaping nothing, as GCC reads them;
  each file is
  read under the literal rules of ISO C11 and C17 (no raw strings, no digit
  separators, no delimited or named universal character names), C++11 (raw
  strings), gnu11, gnu17 and gnu++11 (raw strings and delimited and named
  universal character names),
  C23 (digit separators), C++14 to C++20 (raw strings and digit
  separators), and gnu23, C++23 and gnu++14 or later (all three), and an
  include found under any of them counts; a raw string literal is one token, with the line continuations
  inside it kept, and a number runs through digit separators (`1'000`,
  but not a `'` before a `.`, a `$`, a universal character name or a
  character outside ASCII), exponent signs (`1e-x`), `$`, universal
  character names (`\u00e9`, `\U000000E9`, and in gnu11, gnu17, gnu23,
  gnu++11 or later and C++23 also `\u{e9}` and
  `\N{LATIN SMALL LETTER E WITH ACUTE}`) and the characters outside
  ASCII that GCC 13 takes into an identifier, the ranges of ISO C11
  Annex D.1 (`1$'a` in C23), and starts at an ASCII digit (0 to 9) after
  any character but a letter, a digit, `_`, `$` and a character of these
  ranges, and in gnu11, gnu17, gnu23, gnu++11 or later and C++23 not after
  a delimited or named universal character name (`é1`, `€1`, `\u{e9}1`
  and `٠1` with the Arabic-Indic digit U+0660 are identifiers); a
  character outside ASCII and outside the ranges ends a number and a name,
  and a number or raw string literal starts after it, as in C (in C23
  `×1'a` is a number, and `ⸯR"(...)"` is a raw string in gnu11); the C of
  a `.pio` file is what pioasm 2.3.0 writes into the generated header, the `% c-sdk {` blocks after the first
  `.program`, found as pioasm lexes the file: a `;` or `//` comment runs to
  the line end, a `;` inside a `/* */` comment ends nothing, a block name
  is trimmed of spaces and tabs and an empty one is c-sdk, a lone CR is a
  character of its line, and a block ends only at `%}` in column 0 with
  spaces, tabs or CRs after it; that every C file of the core compiles by
  itself as strict C11, `-std=c11 -pedantic -Wall -Wextra -Werror`, and
  its object needs no function but the module's own and the ones of C11 in
  the tool's `C_FUNCTIONS`, so `strnlen()` fails also behind a declaration of
  the file's own; that no core file defines a feature test macro
  (`_GNU_SOURCE`), has a pragma but `#pragma once` or a conditional on a macro
  other than `__cplusplus`, `__GNUC__` and the module's own (`ESP_PLATFORM`
  fails); that no code is in a `.C` or `.inc` file or in a second `rp2350/`
  folder; that
  the `README.md` has a heading with "Interface", a heading with
  "Trademark" in it where it names a brand from the tool's `BRANDS` list,
  and the words "no pin driver" where the module has no `rp2350/` folder,
  and "no PIO program" where its `rp2350/` folder has no `.pio` file;
  the Interface heading, "no pin driver" and "no PIO program" count
  outside fenced code
  blocks and HTML comments only, while a brand is matched anywhere in the
  file, in any case, in paths, addresses, code blocks and comments
  included, also inside an identifier, file name or number such as
  `kst_session_t`, `www.futaba.com` or `2kst`, but not next to a letter:
  not inside a longer word such as `KSTART` and not in a CamelCase
  identifier such as `KstSession`; and that every `_Static_assert` in the C files under
  `shared/` and `firmware/` on a module constant is listed in the
  `ASSERTED` table of `tools/protocols_asserted.py` and every listed one exists. Assertions under `test/`
  are not checked. The CMake include directories and link targets of a
  module are not checked: only `REQUIRES` and `rcbench_` library names are
  read. A `__has_include` that a macro pastes together with `##`
  (`CAT(__has_, include)`) passes, and GCC 13 evaluates it as the call.
  In C++ an identifier right after a closing quote is a literal suffix, so
  `""R"(` and `''R"(` open no raw string there, while the GNU dialects of
  C read one; the tool reads them as C does, so an include that such a
  sequence hides in C and that C++11 or later reads is not found
  (`R"(a" /* ")"`, then `""R"(" '/*)" /*'`, hides the include on the next
  line from the tool, and GCC 13 with `-std=c++17` reads it).
  Per module it also checks that the `LICENSE` opens with the repository's
  text and names each file under other terms, that each `.c`, `.h` and `.pio`
  file has its SPDX line, and that the `README.md` has the line
  `add_subdirectory(protocols/<name>)` and a section "Tests" whose suites
  exist in `test/host` or `test/tools`.
  A module `<p>` that decodes a stream of bytes has the form of the others, and
  the tool checks it: `<p>_decoder_t` holds the state and the counters,
  `<p>_decoder_reset()` clears both, and `<p>_decode_byte()` takes the state, the
  byte, the byte's time where a gap ends a frame, and the output, and returns
  true when the output holds a frame. The counters have these names and no others.
  `S.BUS` has `bad_footer`, because its frame has no check value, and
  `witmotion` has `bad_sum`, because its check value is a sum:

  | Counter | Counts |
  |---|---|
  | `frames` | whole frames handed over |
  | `resyncs` | bytes dropped in search of a frame, each one |
  | `drops` | times bytes were dropped, however many went |
  | `bad_crc` | whole frames with a wrong check value |
  | `bad_form` | whole frames with a right check value and impossible contents |

  The first byte of a `witmotion` frame with a wrong sum counts in `bad_sum`
  alone; `crsf`, `sumd` and `exbus` count that byte in `resyncs` too. In a reader
  of a ring the hardware writes, `laps` counts the times the ring was written
  over unread entries, and `overruns` the times the receive FIFO (first in,
  first out) was full. The tool does not check these two.

- Everything specific to this project stays outside `protocols/` and calls
  the module: link pages, the binding of an output to a pin, switching to ARMED, STOP,
  the stores and the screens.
- `firmware/` is hardware access and wiring. A rule in a firmware file belongs
  in `shared/` or in a protocol core, with a test.
- A module includes modules of lower levels only
  ([Layers](docs/Building.md#layers)). A new C file is one entry in its
  module's `CMakeLists.txt` ([A new C file](docs/Building.md#a-new-c-file)).

### The folders of shared/ui

A C file and its private header lie in `shared/ui/<folder>`, a public header in
`shared/ui/include/<folder>`.

| Folder | Holds |
| --- | --- |
| `frame` | router, status band, alerts, STOP, guide, focus, screenshot, splash, home |
| `controls` | buttons, icons, settings lists, tabs, sliders, keypad, keyboard, plot, footer |
| `servo` | SERVO: hub, LIVE, SWEEP, TEST, settings lists, servo label |
| `servo_run` | LIMIT RUN, RUDDER, RUDDER AUTO, the READY card, start and end of a run |
| `prog_servo` | programming of KST and HITEC servos |
| `prog_esc` | programming of an ESC (electronic speed controller): signal wire, throttle stick, YGE |
| `motor` | MOTOR & ESC, BALANCE, the servo node's throttle outputs |
| `supply` | SUPPLY, the supply chip, who holds a supply or a programming port |
| `receiver` | RECEIVER |
| `outputs` | OUTPUTS, LAYOUT, PICK A PIN, board drawing, names of pins and ports |
| `logs` | LOGS: list, graph, table, comparison |
| `files` | FILES, text viewer and editor |
| `setup` | SETUP, settings backup, SENSORS, QR scanner, WI-FI, ABOUT |
| `update` | UPDATES, PANEL UPDATE, IOMCU |
| `wireless` | WIRELESS, SEARCH; IMU, Dial, power, balance and angle node; label printer |
| `servo_node` | the SERVO NODE screen; the servo node's ports as targets, runs and programmers on them |
| `plane` | PLANE |

What draws nothing and words nothing lies below the screens in a module of its own:
the connection to the nodes in `shared/node_link`, the label printer's client and
layout in `shared/label`. `tools/check_layers.py` fails on an include of `shared/ui`
from there.

### The folders of firmware/node/main

A C file and its header lie in `firmware/node/main/<folder>`. `CMakeLists.txt` and
`Kconfig.projbuild` stay in `firmware/node/main`, and the first names the files each
image is built from.

| Folder | Holds | In the images |
| --- | --- | --- |
| `common` | start, Bluetooth LE (Low Energy), console, settings store, role choice, cell reading, sleep, I2C SCAN | all |
| `board` | pins and names of the board, start-up of the 1.85 and the 1.69 node, their key and dimming, display, LED, LED strip | by board |
| `sensor` | the power, the balance and the angle role; the temperature sensors | all but the servo node |
| `screen` | screens, SETUP and graph of the display node and the touch nodes | display, 1.85, 1.69; `node_ui.c` in the servo node too |
| `servo` | servo node: link to the Core2350B, heartbeat, ARM and STOP, run grant, stall stop, rail and ports | servo node |
| `servo_ble` | servo node: bond, state and channel stream, page tunnel and subscriptions, THROTTLE | servo node |
| `servo_screen` | servo node: overview, channel view, MENU, BOND, splash, touch | servo node |

### A branch from before the folders

A branch from before the folders of `shared/ui` and `firmware/node/main` merges the
main branch as usual: git carries its changes into the moved files. Then:

1. A branch that added a C file has a conflict in the folder's `CMakeLists.txt`.
   `git checkout --theirs shared/ui/CMakeLists.txt` takes the main branch's list;
   add the new files to it with their folder (`logs/log_label.c`).
2. `python3 tools/module_sources.py --check` names each file the branch added in the
   old place. `git mv` it to its folder.
3. ``git diff origin/main | grep -E '^\+.*(shared/ui|node/main)/(include/)?[a-z0-9_]+\.[ch]'``
   prints the branch's lines that name an old path: correct them. An
   `#include "x.h"` stays as it is, but for two private headers:
   `servo_rudder_auto_int.h` of `shared/ui` is `servo_rudder_auto_panel_int.h`, and
   its `esc_stick_int.h` is `esc_stick_pages_int.h`.
4. Configure the builds again (`cmake`, `idf.py reconfigure`).

### Moving files

`tools/move_files.py` moves files by a table, one file a line: the old path, a
TAB, the new path. The file name stays. It rewrites the paths in CMake files,
tools, tests, comments, pages and the web sources; the change logs and
`hardware/research/` keep theirs.

```bash
python3 tools/move_files.py moves.tsv            # what changes
python3 tools/move_files.py moves.tsv --apply    # git mv and rewrite
python3 tools/move_files.py moves.tsv --check HEAD
git commit -m "Move the LOGS screens to shared/ui/logs"
python3 tools/move_files.py moves.tsv --left     # what is by hand
```

- The commit holds the renames and the paths alone. `git log --follow` and
  `git blame` follow a file through a rename when its text stays.
- `--check BASE` moves the commit `BASE` in memory and compares every file with the
  working tree. It fails on another file moved, added or changed, and
  on a changed code token of a C file.
- `--left` lists the tasks (`MOVED`, the `@dir` block) and each line that can still
  mean the old place: a pattern, a `glob()`, a name joined to a folder at
  run time, a folder, a Python line over 79 columns. They go into a commit of
  their own. `--check BASE --hand FILE` takes them from a list, one
  `path | reason` a line.
- `--hashes BUILD FILE` before the move and `--objects FILE BUILD` after it compare
  the objects of two builds without their debug information; `OBJCOPY` names the
  `objcopy` of a cross compiler. An object whose code names its own path with `__FILE__`
  differs, and so does one that names its build folder: build both in one folder.
- An open branch merges the move. A file it adds in the old folder is no
  conflict; `tools/module_sources.py --check` names it.

## A new screen

A screen is a `ui_screen_t` table behind a function that a header in
`shared/ui/include/<folder>` declares. Each place below is one that a build
or a check asks for, in the order the work meets them.
`shared/ui/setup/about_screen.c` is a short model, opened by one row of
SETUP > PANEL.

1. **The files.** `shared/ui/<folder>/<name>_screen.c` and
   `shared/ui/include/<folder>/<name>_screen.h`, in a folder of
   [The folders of shared/ui](#the-folders-of-sharedui). A new folder needs a
   row in that table, an `@dir` block in `tools/doxygen/modules_shared.dox`
   and an entry in `ROOTS` of `tools/ci_shards.py`. Both files open with a
   `@file` block with a `@brief` ([Comments](#comments)). A static variable
   takes a comment of its own, also when its type is a `struct` with one.
2. **The table.** `.title`, `.reset`, `.enter`, `.leave`, `.event`, `.cancel`,
   `.render` and `.invalidate`. A screen is drawn once and kept: whatever
   changes what it shows calls `ui_cache_forget()`, and `.invalidate` does the
   same for a change of theme or language. `tools/check_screens.py` fails on a
   table without `.invalidate` and on a `ui_press_down()` that no `.leave`
   drops. `.la_ok` stays false unless the screen drives and reads nothing.
   `.parent` is where the home tag leads when no opener names the screen.
   `.help_count` and `.help_page` give the guide; left NULL, the band shows
   no "?".
3. **The id.** `SCREEN_<NAME>` in `ui_screen_id_t` of
   `shared/ui/include/frame/ui_screen.h`, before `SCREEN_COUNT`, with a
   comment: `tools/doc_check.py` fails on an enumerator without one.
4. **CMake.** The C file in `shared/ui/CMakeLists.txt`
   (`tools/module_sources.py --check`). The header folder is read from the
   tree.
5. **The router.** `shared/ui/frame/ui_router_screens.c` takes the include,
   a `case` in `ui_router_screen()` and a row of `k_openers` for each screen
   that opens it, so that the home tag returns there. The compiler names an id
   without a `case` (`-Wswitch`), and `-Werror` ends the host build on it.
6. **The way in.** A tile, row or button of an existing screen calls the
   screen's open function. The include of the header from another folder
   of `shared/ui` needs an `OPEN` entry with its reason in
   `tools/check_screens.py`; the router and the Dial's table are exempt. A
   row at the end of a settings list moves that list's pictures and any
   test that taps the list's last row (`test_settings_rows.c`,
   `test_about_screen.c` for PANEL).
7. **The texts.** One `UI_TEXT(ID, cells, English, German)` in
   `shared/text/include/ui_text.def` for each row label, help line, body line
   and button. `cells` 0 is measured by `python3 tools/render_ui.py --fit`
   once a view draws the text. The words follow the glossary
   ([Language](docs/Language.md)); `tools/check_texts.py` holds them.
8. **The test.** `test/host/test_<name>_screen.c` with a `@file` block and a
   `Cases:` list, its name in the sorted list of suites in
   `test/host/CMakeLists.txt`, one name a line. `python3
   tools/gen_status_suites.py` prints every suite with its `@brief`.
   Every C file of `shared/` stays at 85% of its lines or above, so the test
   opens the screen, taps BACK and a point beside it, loses a touch event and
   draws the screen in both languages with `ui_router_render()`:
   `ui_router_tick()` draws nothing.
9. **The pictures.** An entry for the name in the table of
   `test/host/render_screen.c`, and a row for each view in `VIEWS` of
   `tools/render_ui.py`: view name, file, screen name, theme. `./rc render
   <view>` writes `docs/img/<file>`, `./rc render --de <view>` writes
   `docs/img/de/<file>`. A view of another screen that shows a changed list
   differs too; `python3 tools/render_ui.py` writes every picture again, and
   each new one is reviewed before the commit.
10. **The web help.** A page `help/content/en/<id>.md` and
    `help/content/de/<id>.md` with the header `screen: <NAME>`, `title` and
    `order`, and each picture as an image whose address is `view:<view>`. A
    line in `COVERED_BY` of `tools/help_site.py` names the page of another screen
    that describes it instead. `tools/help_site.py` has 1,000 code lines, the
    limit of `tools/check_sizes.py`: a page of its own avoids the line.
11. **The wiki.** A section with the pictures of step 9, in English and
    German: a tile of the menu in `docs/Screens-bench.md` and
    `docs/Screens-bench-de.md`, a tile of SETUP in `docs/Screens-setup.md` and
    `docs/Screens-setup-de.md`, a part every screen shares in `docs/Screens.md`
    and `docs/Screens-de.md`, whose list "Where each section is" names it. `tools/check_docs.py` holds each number and
    image link of the text to the tree, and the two languages to one structure.
12. **The change log.** One entry under Unreleased in `CHANGELOG.md`.

The Dial's focus table (`shared/ui/frame/ui_focus_screens.c`) lists the
screens whose items the knob walks. A screen left out of it offers none, and
no check asks for an entry.

`./rc check --changed` runs every check named above. The pull request says
which pictures changed and why.

## The active output

A screen, tab, overlay, prompt or automatic run that drives an output names
that output while it is shown: the pin, the port with its pin, or the supply
with its voltage. A screen that talks to a module over a serial link names
the link's pins as well. Examples of the form, not texts of any screen: `GPIO 4`,
`PROG PORT GPIO 13`, `PD MINI 7.40V`. Nothing bound, a binding not yet read and
a target out of reach show as a warning. The label reads the state the drive
path reads, not the setting that asks for it (`prog_link_target()`, not
`SET_SERVO_TARGET`). A screen added or changed meets the rule and comes
with a host test that holds the label and the drive path's state
equal. A user who cannot tell from the screen what it drives meets a defect
of the screen. The screens that do not meet it are listed in
[STATUS.md](STATUS.md#open-items).

## Style

- Four spaces, no tabs. Match the file you are in.
- Test names are sentences: `a_refused_write_changes_nothing`.
- Comments state the constraint or decision the code depends on, in present
  tense. No history of how the code came to be.

## Comments

C files under `shared/`, `protocols/`, `firmware/panel/`, `firmware/iomcu/`
and `testbench/touch-injector/core/` carry Doxygen comments. The generated
tables (`gfx_font*`, `*_gen.c`, `board_drawing_*`) do not.

- Each file opens with a `@file` block that has a `@brief`. `@file` stands
  alone, without the file's name: `tools/doc_forms.py --write` takes it out.
- Each public function, type and macro group has a `/** */` block with
  `@brief`, a `@param` for every parameter and a `@return` for a non-void
  result.
- A `@return` names the value or its range, `true when the rail is on` and not
  `true then` or `it`. A `@param` with a unit names it: `now_ms The clock, ms.`
- Each file-scope variable, `static` ones too, has a block with a
  `@brief`; a struct member has one or a trailing `/**< */`.
- A `static` helper in a `.c` file has the same block: units and ranges of the
  parameters, and what it returns on an error.
- An enumerator has a trailing `/**< */` or a block above it. One whose name
  says it all goes into `tools/doc_gaps_names.txt` with the reason.
- Every `/**` or `/*!` block has a `@brief`, except a member's trailing
  `/**< */`, a group block (`@{`, `@}`, `@name`) and the `@file` block.
- A brief is an explicit `@brief`. The first sentence of a block is not
  one (`JAVADOC_AUTOBRIEF = NO`).
- A `@brief` holds at most 40 words; the rest is detail below it. A `@param`
  says more than its type (`buf The bytes.`, `v the value`). One trailing
  `/**< */` text stands at most 3 times in a file: a text that fits many
  fields says nothing of any of them.

```c
/**
 * @file
 * @brief Clamp a servo pulse to the endpoints of its channel.
 *
 * SPDX-License-Identifier: MIT
 */

/**
 * @brief Clamp a pulse width to a channel's endpoints.
 * @param ch The channel, 0 to 15.
 * @param us The requested pulse width, in microseconds.
 * @return The pulse width the channel drives, in microseconds.
 */
uint16_t servo_clamp(uint8_t ch, uint16_t us);
```

Python modules, public functions, classes and methods carry a Google-style
docstring: a summary line, a blank line, then `Args:`, `Returns:` and
`Raises:` as they apply. A docstring of more than one line has a `Returns:`
for what the function returns, a `Yields:` for what it yields and a `Raises:`
for each exception it raises or lets a call raise; a one-line docstring is
exempt, and the summary of a function with no further section says all of it.

```python
def read_baseline(path):
    """Read a baseline file.

    Args:
        path: The file; a missing file is an empty baseline.

    Returns:
        Each line with the number of times it occurs.
    """
```

TypeScript and JavaScript of the web apps (`configurator/`, `flasher/`,
`viewer/`, `inlay/`, `web/`) open with a comment of 3 words or more that says
what the file holds. Each exported function, constant, type, interface, class
and enum outside `test/` and `e2e/` has a `/** */` block that says what it is
or does, with the unit and the limits where it has any. A block that repeats
the name ("The limit." above `LIMIT`), speaks in the first person plural or
tells a history does not count.

```ts
/** The pulse width a channel drives, in microseconds: 500 to 2500. */
export function clamp(us: number): number {
```

C and C++ files of `test/host/` open with the file block of the C files above:
`@file`, and a `@brief` that names the behavior or the module the file tests,
or what the helper holds. Shell scripts, CMake files and the workflows open
with a comment of 3 words or more that says what the file does: after the
shebang and the licence line in a script, after `name:` in a workflow.

Two checks hold the rule. They apply to new and touched code and list
the gaps of the rest of the tree, so an old gap does not fail a pull
request and a new one does.

- `tools/doc_check.py --check` runs Doxygen 1.18.0 with the `Doxyfile`
  and compares its warnings with `tools/doc_check_baseline.txt`. A
  baseline line is a file, a message and, after a tab, the text of the
  line the warning names, without the line number: code that moves inside
  a file changes no line, and a gap fixed in one place does not cancel the
  same message new on another line of the file. In a pull request CI passes
  `--base origin/<base branch>` (on a branch run by hand, `--base origin/main`), and these warnings fail, listed or not:
  - every warning in a C file the pull request adds;
  - in a C file it changes, every warning on a line it adds or rewrites
    (`git diff -U0`, new side). A warning stands for the line Doxygen
    reports and the comment block next to it, so a rewritten `@brief`
    or `@param` counts for the function below it;
  - a missing `@file` block or `@brief` in a C file it changes. Doxygen
    reports nothing inside a file without the block;
  - a `/**` or `/*!` block without `@brief` in a new file or on a changed
    line. Doxygen takes such a block as detailed text and warns about
    nothing.

  A renamed or moved file counts as new, so splitting a file documents
  every function that moves. An old gap on a line the pull request does
  not touch stays listed.

  The same run counts what Doxygen does not report
  (`tools/doc_gaps.py`): static helpers without `@param` or `@return`, blocks
  without `@brief`, enumerators without a text, and the three limits above
  (`long_brief`, `type_param`, `same_field`).
  `tools/doc_gaps_baseline.txt` holds the count of each file and kind, and a
  file with more fails. `tools/doc_check.py --update` lowers the counts and
  raises none; `--update FILE` lets those of a file rise, for one that moved.
- ruff's D rules (pydocstyle, Google convention) in `ruff.toml`. Every
  Python file passes every D rule: a missing or malformed docstring is an
  error, and no file is excused.
- ruff's DOC201, DOC402 and DOC501 rules (pydoclint, preview rules of ruff
  0.16.5) in `ruff.toml`. Every multi-line docstring in `tools/` names what the
  function returns, yields and raises; `test/` and `testbench/` are not held to
  them. DOC502 is off, since a `Raises:` section also names what a called
  function raises, such as the `SystemExit` of `die()`. A raise that the
  function itself catches takes a `# noqa: DOC501` after the closing quotes.

Three more checks keep the comments true to the tree. All run in CI beside
`doc_check.py`.

- `tools/check_file_comments.py --check` holds the files of the paragraphs
  above that C and Python do not hold: the opening comment of a TypeScript,
  JavaScript, host-test, shell, CMake or workflow file and the `/** */` block
  of each web export. It also holds the comments and docstrings of C, C++
  and Python (`firmware/`, `shared/`, `protocols/`, `test/`, `testbench/`,
  `tools/`) to the present tense: no number of a pull request or an issue
  (`PR 12`, `(#345)`), no `previously` or `formerly`, no `we` or `our`, and no
  `used to` that tells what a thing did before. Git and `CHANGELOG.md` hold
  the history. A word in quotation marks or backticks is a mention and
  passes. Every tracked file is held to the rules; there is no baseline.

- `tools/check_comment_refs.py --check` fails on a comment that names a
  test (`test_nui`), a call (`sbus_counts()`), a type (`fw_up_state_t`) or
  a file (`node_srv_subq.c`, `shared/outputs/prog_port.h`) that is not in
  the tree, or a macro, variable or function without brackets
  (`RCNODE_SEV_STOP`, `press_pane`) that no code has. A name may be short by
  whole segments (`PORT_WANT` for `LINK_PW_PORT_WANT`). The tool's docstring
  lists what it judges: a name, call or type only when its prefix is one the tree defines in at least 3 places, a
  path only when its first folder is a folder of the tree. A paragraph
  of a comment that names an SDK (ESP-IDF, NimBLE, FatFs, the pico-sdk) may
  name the SDK's symbols and files. Name a thing that lives outside the tree with the
  system it belongs to ("ESP-IDF's `app_startup.c`"). A chip's register, a
  schematic's net or a printer's command goes into
  `tools/check_comment_refs_allow.txt` with its reason; a line there that no
  comment needs fails too.
- `tools/check_api_modules.py --check` holds the module pages of the
  reference. `tools/doxygen/modules_shared.dox`, `modules_protocols.dox` and
  `modules_firmware.dox` have one `@dir` block for each
  module folder (`shared/<name>`, a folder of sources in it such as
  `shared/ui/plane`, `protocols/<name>`, `firmware/<name>`,
  each component of `firmware/panel/components/`): a summary of at most
  25 words and, where the module needs it, a short paragraph. The
  `Level`, `Entry points`, `Uses`, `Used by` and `Documentation` lines of a block, the
  groups and the tables of `tools/doxygen/mainpage.dox` are not in the files:
  Doxygen reads each through `tools/check_api_modules.py --filter`, which adds
  them from the `#include` lines and `tools/layers.txt`. `--check` fails on a
  generated line in a file and `--update` takes it out. A new module folder gets its block in the pull request that adds it.

`doc_check.py` and `tools/install_doxygen.sh` run on Linux on x86-64, as
in CI. On Windows (Git Bash), `doc_check.py` runs with a Doxygen 1.18.0
on PATH or named by `--doxygen`; `install_doxygen.sh` installs the Linux
binary only. `./rc setup --install` puts it into
`~/.local/share/rcbench-tools/doxygen/bin`, where `rc` finds it.

When a gap is fixed, its baseline line goes in the same pull request:

```bash
# Doxygen 1.18.0, as in CI (another release stops doc_check.py with exit 2)
python3 tools/doc_check.py --update
git diff tools/doc_check_baseline.txt    # removed lines only
```

`mkdir -p build/doxygen && doxygen` at the repository root writes the
HTML to `build/doxygen/html/`; GitHub Pages publishes it as the
[C API (application programming interface) reference](https://subtilitas.github.io/rcbench/api/).

## Writing

Applies to the wiki, the READMEs, `STATUS.md`, code comments, commit messages,
pull requests and issues.

- Describe the system as it is, in present tense. No development history, no
  "we", no "previously" or "now". Version history is in `CHANGELOG.md` and git.
- No self-assessment. A defect that affects a user is documented as a current
  limitation with the condition that triggers it.
- No marketing words (powerful, seamless, robust, blazing, comprehensive,
  simply, just, easy). No exclamation marks, no emoji.
- Facts carry numbers and units: pin numbers, voltage ranges, timings, buffer
  sizes, error codes. An adjective that could be a number is a missing number.
- Short sentences, one idea each. Expand every acronym on first use in each
  document.
- Lead with what a thing does and its constraints, then how to use it. A
  command or a code block beats a paragraph describing one.
- Unknowns are stated as unknown ("not measured", "untested above 40V"), never
  asserted and never omitted.
- Commit messages and pull request bodies: the change and its effect, in the
  imperative mood, without the debugging path.

## Documentation

`docs/` is published to the wiki after CI passes on a push to `main` that
touches it, in English and German. Every page needs both, linked by the switch at the top; the check
enforces it. Write German as German rather than translating sentence by
sentence, and keep technical vocabulary in English: protocol names, mode names,
register and field names.

The wiki is the user manual. `STATUS.md` says what works, what is
limited and under which condition, in at most 4,000 words. What a host suite
holds goes into the `@brief` of its file and the block below it. A figure still
to be measured on hardware goes into [testbench/OPEN.md](testbench/OPEN.md). `CHANGELOG.md` records version history;
`CHANGELOG-0.9.md` covers versions 0.9.1 and older.

A new entry goes under `Unreleased`. `CHANGELOG.md` merges with `merge=union`
(`.gitattributes`): of two branches that change one place git keeps the lines of
both and reports no conflict. `tools/check_changelog.py --check` finds the two
wrong results of that, an entry in a section that is released and an entry that
stands twice. A correction of a released section is pinned with
`python3 tools/check_changelog.py --pin VERSION REASON`.

## Pull requests

One change per pull request, with CI green. A push to a pull request starts no CI run. A maintainer adds the label `ci` once the head's reviews are clean, and that starts the run; a later head needs the label taken off and added again. The required check that is a single job (`Doxygen comments`) fails on any other label within 2min, the five that join other jobs fail on their skipped needs, and nothing is built: a skipped required check would count as passed. After another label the head needs `ci` taken off and added again. Only such a pull request run counts for the branch rules' required checks: a run started with `gh workflow run ci.yml --ref <branch>` reports its checks on the commit, and the pull request does not take them. A pull request from a fork runs the same way, with GitHub's read-only token and no secrets. State the change and its effect.
