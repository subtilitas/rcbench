#!/usr/bin/env python3
"""Answer the weekly mutation run: which survivors are new.

`mutation.yml` runs `tools/mutate.py` over shared/safety and shared/outputs in
shards.  A mutant the host suite passes is a survivor.
`test/mutation_accepted.toml` lists the ones that are known, each with the
reason it is no news:

    [[accepted]]
    path = "shared/safety/heartbeat.c"
    in = "heartbeat_init"
    line = "if (window_ms > HEARTBEAT_MAX_GAP_MS) {"
    changes = ["> -> >="]
    reason = "At the limit both sides set the window to the limit."

An entry names a line by its function (empty outside of one) and its code
without comments and with one space for each gap, so it stays valid when the
line moves.  `changes` holds `before -> after` of each accepted mutant of that
line, or `drop` for a statement taken out; a line that gives the same change
at two places lists it twice when both survive.

    python3 tools/mutation_accepted.py --check
    python3 tools/mutation_accepted.py --judge DIR --shards N [--summary F]
    python3 tools/mutation_accepted.py --entries DIR

`--check`, in CI, fails on an entry without a reason, on one that names no
mutant of the tree, on two entries for one line and on entries out of order.
A change of a listed line therefore takes its entry along.

`--judge` reads the results of a run, the `*.json` files `mutate.py --json`
wrote into DIR, for the tree they were made from.  It exits 1 on a new
survivor in shared/safety, and when a shard's file is missing or the results
do not match the tree.  It names new survivors elsewhere, the mutants of
shared/safety that did not run, and the entries whose mutants the suite kills
now, and does not fail on them.

`--entries` prints the new survivors as entries to complete with a reason.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import collections
import json
import pathlib
import re
import sys
import tomllib
from typing import NamedTuple

import check_mutants
import mutate

REPO = pathlib.Path(__file__).resolve().parent.parent
LIST = "test/mutation_accepted.toml"
# A new survivor below this folder fails the run.
STRICT = "shared/safety/"
FIELDS = {"path", "in", "line", "changes", "reason"}


class Place(NamedTuple):
    """A line of code, named so that it stays valid when it moves."""
    path: str
    function: str   # the function that holds it, or ""
    code: str       # the line without comments, one space for each gap


class Name(NamedTuple):
    """The name of a mutant; two mutants of one line can share it."""
    place: Place
    change: str     # "before -> after", or "drop"


class Bad(Exception):
    """The list or the results cannot be used; the message says why."""


# --------------------------------------------------------- the names --

SIGNATURE = re.compile(r"\b([A-Za-z_]\w*)\s*\(")


def functions(code: list[str]) -> list[str]:
    """The function each line of a C file is in.

    A function's brace stands at the start of its line, as everywhere in the
    tree; its name is the first word before a parenthesis since the last
    declaration ended.

    Args:
        code: The lines with comments and literals blanked.

    Returns:
        One name a line, "" outside of a function.
    """
    out, head, inside = [], "", ""
    for line in code:
        if line.startswith("}"):
            out.append(inside)
            inside = head = ""
            continue
        if line.startswith("{") and not inside:
            m = SIGNATURE.search(head)
            inside = m.group(1) if m else ""
        elif not inside and not line.startswith("#"):
            head += " " + line
            if line.rstrip().endswith(";"):
                head = ""
        out.append(inside)
    return out


def names(path: str, text: str) -> dict[tuple[int, int, str, str], Name]:
    """Name every mutant of a file.

    Args:
        path: The file, from the root of the repository.
        text: Its content.

    Returns:
        {(line, column, kind, after): name}.
    """
    code = mutate.mask(text).split("\n")
    inside = functions(code)
    out = {}
    for m in mutate.file_mutants(path, text):
        place = Place(path, inside[m.line - 1],
                      " ".join(code[m.line - 1].split()))
        change = ("drop" if m.kind == "drop"
                  else f"{m.before} -> {m.after}")
        out[m.line, m.column, m.kind, m.after] = Name(place, change)
    return out


def tree_names(root: pathlib.Path) -> dict[tuple, Name]:
    """Name every mutant of the weekly run's files.

    Args:
        root: The repository.

    Returns:
        {(path, line, column, kind, after): name}.
    """
    out = {}
    for path in check_mutants.weekly_files(root):
        text = (root / path).read_text(encoding="utf-8")
        out.update({(path, *key): name
                    for key, name in names(path, text).items()})
    return out


# ---------------------------------------------------------- the list --

def read_list(text: str) -> tuple[collections.Counter[Name], list[Place]]:
    """Read the list of accepted survivors.

    Args:
        text: The TOML text.

    Returns:
        (how often each name is accepted, the places in the list's order).

    Raises:
        Bad: The text is no such list.
    """
    try:
        data = tomllib.loads(text)
    except tomllib.TOMLDecodeError as err:
        raise Bad(f"{LIST}: {err}") from err
    if set(data) - {"accepted"}:
        raise Bad(f"{LIST}: a table that is not [[accepted]]")
    accepted: collections.Counter[Name] = collections.Counter()
    places = []
    for n, entry in enumerate(data.get("accepted", []), 1):
        if set(entry) != FIELDS:
            raise Bad(f"{LIST}: entry {n} has the fields "
                      f"{', '.join(sorted(entry))}; want "
                      f"{', '.join(sorted(FIELDS))}")
        changes = entry["changes"]
        if not isinstance(changes, list) or not changes or not all(
                isinstance(v, str) for v in
                [*changes, *(entry[f] for f in FIELDS - {"changes"})]):
            raise Bad(f"{LIST}: entry {n}: changes is a list of texts, every "
                      "other field a text")
        place = Place(entry["path"], entry["in"], entry["line"])
        if not entry["reason"].strip():
            raise Bad(f"{LIST}: {show(place)} gives no reason")
        places.append(place)
        accepted.update(Name(place, change) for change in changes)
    return accepted, places


def show(place: Place) -> str:
    """A place as one phrase for a message."""
    where = f" in {place.function}()" if place.function else ""
    return f"{place.path}{where}: `{place.code}`"


def list_problems(accepted: collections.Counter[Name], places: list[Place],
                  tree: dict[tuple, Name]) -> list[str]:
    """What is wrong with the list for this tree.

    Args:
        accepted: How often each name is accepted.
        places: The places in the list's order.
        tree: What tree_names() gives.

    Returns:
        One line per problem.
    """
    out = []
    if places != sorted(places):
        first = next(a for a, b in zip(places, sorted(places), strict=True)
                     if a != b)
        out.append(f"{LIST}: {show(first)} is out of order; the entries are "
                   "sorted by path, function and line")
    out += [f"{LIST}: {show(place)} has {n} entries; want 1" for place, n in
            sorted(collections.Counter(places).items()) if n > 1]
    exist = collections.Counter(tree.values())
    for name, n in sorted(accepted.items()):
        if n > exist[name]:
            out.append(f"{LIST}: {show(name.place)}, {name.change}: accepted "
                       f"{n} time(s), and the tree has {exist[name]} such "
                       "mutant(s); correct the entry or take it out")
    return out


# --------------------------------------------------------- the answer --

class Answer(NamedTuple):
    """What a run says beside the list."""
    new: list[tuple[int, Name]]     # the line and name of each new survivor
    survived: int                   # every survivor
    ran: int                        # every mutant that ran
    killed_now: list[Name]          # accepted, and every such mutant killed
    not_run: int                    # mutants of STRICT the run did not reach


def judge(results: list[dict], left: dict[str, int],
          accepted: collections.Counter[Name],
          tree: dict[tuple, Name]) -> Answer:
    """Compare the survivors of a run with the list.

    Args:
        results: The results of every shard.
        left: {path: mutants not run} over every shard.
        accepted: How often each name is accepted.
        tree: What tree_names() gives for the tree of the run.

    Returns:
        The answer; of mutants that share a name the last lines are new.

    Raises:
        Bad: A result is no mutant of this tree.
    """
    seen: dict[Name, list[tuple[int, str]]] = {}
    for r in results:
        key = (r["path"], r["line"], r["column"], r["kind"], r["after"])
        if key not in tree:
            raise Bad(f"{r['path']}:{r['line']} {r['before']} -> "
                      f"{r['after']} is no mutant of this tree: the results "
                      "are another commit's")
        seen.setdefault(tree[key], []).append((r["line"], r["result"]))
    new, killed_now, survived = [], [], 0
    for name, found in seen.items():
        lines = sorted(line for line, result in found if result == "survived")
        survived += len(lines)
        new += [(line, name) for line in lines[accepted[name]:]]
    exist = collections.Counter(tree.values())
    for name in accepted:
        found = seen.get(name, [])
        if found and len(found) == exist[name] and all(
                result == "killed" for _, result in found):
            killed_now.append(name)
    return Answer(sorted(new, key=lambda n: (n[1].place.path, n)), survived,
                  len(results), sorted(killed_now),
                  sum(n for path, n in left.items()
                      if path.startswith(STRICT)))


def is_strict(name: Name) -> bool:
    """Whether a new survivor of this name fails the run."""
    return name.place.path.startswith(STRICT)


def summary(answer: Answer) -> str:
    """The answer as Markdown, for the job summary."""
    strict = [n for n in answer.new if is_strict(n[1])]
    other = [n for n in answer.new if not is_strict(n[1])]
    out = ["## Survivors", "",
           f"{answer.ran} mutants ran, {answer.survived} survived: "
           f"{len(strict)} new in `{STRICT}`, {len(other)} new elsewhere, "
           f"{answer.survived - len(answer.new)} in `{LIST}`.", ""]
    for title, rows in ((f"New in `{STRICT}`: this fails the run. Each takes "
                         "a test that kills it, or an entry with its reason.",
                         strict),
                        ("New elsewhere.", other)):
        if rows:
            out += [title, "", "| Line | Function | Change |",
                    "| --- | --- | --- |"]
            out += [f"| `{name.place.path}:{line}` | "
                    f"{name.place.function or '-'} | `{name.change}` in "
                    f"`{name.place.code.replace('|', chr(92) + '|')}` |"
                    for line, name in rows]
            out.append("")
    if answer.killed_now:
        out += ["The suite kills these now; take them out of the list.", ""]
        out += [f"- {show(name.place)}, `{name.change}`"
                for name in answer.killed_now]
        out.append("")
    if answer.not_run:
        out += [f"{answer.not_run} mutants of `{STRICT}` did not run: their "
                "survivors are not known.", ""]
    return "\n".join(out)


def entries(new: list[tuple[int, Name]]) -> str:
    """The new survivors as entries of the list, without a reason."""
    by: dict[Place, list[str]] = {}
    for _, name in new:
        by.setdefault(name.place, []).append(name.change)
    out = []
    for place in sorted(by):
        changes = ", ".join(json.dumps(c) for c in sorted(by[place]))
        out.append(f"[[accepted]]\npath = {json.dumps(place.path)}\n"
                   f"in = {json.dumps(place.function)}\n"
                   f"line = {json.dumps(place.code)}\n"
                   f"changes = [{changes}]\nreason = \"\"\n")
    return "\n".join(out)


def read_results(folder: pathlib.Path, shards: int | None
                 ) -> tuple[list[dict], dict[str, int]]:
    """Read the results of a run.

    Args:
        folder: Where the shards' JSON files are.
        shards: How many there have to be; None for any number.

    Returns:
        (every result, {path: mutants not run}).

    Raises:
        Bad: No file is there, or not one of every shard.
    """
    got: dict[str, dict] = {}
    for path in sorted(folder.rglob("*.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        got[str(data["shard"])] = data
    want = ({f"{i}/{shards}" for i in range(shards)} if shards else set(got))
    if not got or set(got) != want:
        raise Bad(f"{folder} holds the results of the shards "
                  f"{', '.join(sorted(got)) or 'none'}; want "
                  f"{', '.join(sorted(want)) or 'one or more'}")
    left: collections.Counter[str] = collections.Counter()
    for data in got.values():
        left.update(data["not_run_files"])
    return [r for data in got.values() for r in data["results"]], dict(left)


def main(argv: list[str] | None = None, root: pathlib.Path = REPO) -> int:
    """Check the list or answer a run; 0 when there is nothing new."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true",
                      help="hold the list to the tree")
    mode.add_argument("--judge", type=pathlib.Path, metavar="DIR",
                      help="exit 1 on a new survivor in " + STRICT)
    mode.add_argument("--entries", type=pathlib.Path, metavar="DIR",
                      help="print the new survivors as entries of the list")
    ap.add_argument("--shards", type=int,
                    help="with --judge: the shards of the run")
    ap.add_argument("--summary", type=pathlib.Path,
                    help="with --judge: append the answer as Markdown")
    args = ap.parse_args(argv)
    try:
        accepted, places = read_list((root / LIST).read_text(
            encoding="utf-8"))
        tree = tree_names(root)
        if args.check:
            problems = list_problems(accepted, places, tree)
            for line in problems:
                print(line, file=sys.stderr)
            if not problems:
                print(f"mutation_accepted: {accepted.total()} survivors on "
                      f"{len(places)} lines, each in the tree")
            return 1 if problems else 0
        results, left = read_results(args.judge or args.entries, args.shards)
        answer = judge(results, left, accepted, tree)
    except Bad as err:
        print(f"mutation_accepted: {err}", file=sys.stderr)
        return 1
    if args.entries:
        print(entries(answer.new), end="")
        return 0
    if args.summary:
        with open(args.summary, "a", encoding="utf-8") as fh:
            fh.write(summary(answer) + "\n")
    strict = 0
    for line, name in answer.new:
        fails = is_strict(name)
        strict += fails
        print(f"::{'error' if fails else 'notice'} "
              f"file={name.place.path},line={line}::new survivor: "
              f"{name.change} in `{name.place.code}`")
    if answer.not_run:
        print(f"::warning::{answer.not_run} mutants of {STRICT} did not run")
    print(f"mutation_accepted: {answer.ran} ran, {answer.survived} survived, "
          f"{len(answer.new)} new, {strict} of them in {STRICT}")
    return 1 if strict else 0


if __name__ == "__main__":
    raise SystemExit(main())
