#!/usr/bin/env python3
"""Hold what the docs say of the weekly mutation run to the tree.

`mutation.yml` runs the mutants of every line of `shared/safety` and
`shared/outputs` in shards.  Its comment, docs/Building.md,
docs/Building-de.md and CONTRIBUTING.md state the shards, the budget and
what a run reaches.  The mutants grow with every change of the two folders,
so the pages give a floor of them and this tool prints the counts, the way
`tools/mutate.py --list` finds them for the weekly run's file list.

`tools/mutation_accepted.py` compares the survivors of a run with the
accepted ones; its `--check` holds that list to the tree.

Held to the tree and to the workflow:

- the floor: the run has more mutants than the pages say;
- the shards and the budget, read from the workflow's tool call;
- the mutants one shard reaches: the budget divided by 84s a mutant,
  rounded down; the run reaches that many times the shards;
- the sentence that every mutant of `shared/safety`, which leads every
  shard, runs every week: the run reaches at least as many;
- the sentence that a part of those of `shared/outputs` runs: the run
  reaches fewer than all;
- the turns after which every file had its run (--turn): what a run
  reaches of `shared/outputs` is at least that part of its mutants.

A figure keeps the thousands separator it is written with: `6,743`,
`6.743` or `6743`.

    python3 tools/check_mutants.py             # print the counts
    python3 tools/check_mutants.py --check     # exit 1 on a stale figure
    python3 tools/check_mutants.py --update    # write the shards, the
                                               # budget and the reach

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

import mutate

REPO = pathlib.Path(__file__).resolve().parent.parent
WORKFLOW = ".github/workflows/mutation.yml"
# The folders the weekly run mutates, in the order of its `find`.
FOLDERS = ("shared/safety", "shared/outputs")
# Seconds one mutant takes on a hosted runner: 109,091s for 1,302 mutants
# in the run of 2026-12-20 is 83.8s.
MUTANT_S = 84

NUMBER = r"\d{1,3}(?:[,.]\d{3})+|\d+"

# Where each figure is stated.  `{name}` is a figure; a space stands for
# any run of white space and `#`, so a sentence may wrap across comment
# lines.  Each phrase occurs exactly once in its file.
EN_TABLE = [
    "(more than {floor} mutants) in {shards} parallel shards",
    "no mutant is started after {budget}s in a shard, about {per_shard} "
    f"mutants at {MUTANT_S}s each, so every mutant of `shared/safety` runs "
    "every week and a part of those of `shared/outputs`, which starts "
    "{turns} runs in turn at another tenth of its list",
]
PLACES: dict[str, list[str]] = {
    "docs/Building.md": EN_TABLE,
    "docs/Building-de.md": [
        "(mehr als {floor} Mutanten) in {shards} parallelen Shards",
        "nach {budget}s startet in einem Shard keine mehr, das sind etwa "
        f"{{per_shard}} Mutanten zu je {MUTANT_S}s, also läuft jede Mutante "
        "von `shared/safety` jede Woche und ein Teil derer von "
        "`shared/outputs`, der in {turns} Läufen nacheinander an einem "
        "anderen Zehntel seiner Liste beginnt",
    ],
    "CONTRIBUTING.md": [
        "`shared/outputs` (more than {floor} mutants)",
        "runs in {shards} shards.",
        "A shard starts no mutant after {budget}s,",
        f"At {MUTANT_S}s a mutant on a hosted runner a shard runs about "
        "{per_shard} mutants: every mutant of `shared/safety` runs every "
        "week, and a part of those of `shared/outputs`.",
        "so {turns} runs in a row reach every file.",
    ],
    WORKFLOW: [
        "A shard starts no mutant after {budget}s:",
        f"at {MUTANT_S}s a mutant on the runner that is about {{per_shard}} "
        "mutants a shard, {run} of the more than {floor} in all.",
        "Every mutant of shared/safety runs every week",
        "so {turns} runs in a row reach every file.",
    ],
}


def weekly_call(text: str) -> tuple[int, int, int]:
    """Read the shards, the budget and the turns from the workflow's call.

    Args:
        text: mutation.yml.

    Returns:
        (shards, budget in seconds, turns).

    Raises:
        ValueError: The workflow does not list the files of FOLDERS or
            names no shard count, budget or turn.
    """
    if f"find {' '.join(FOLDERS)} -name '*.c' -o -name '*.h'" not in text:
        raise ValueError(f"{WORKFLOW} does not list the .c and .h files of "
                         f"{' and '.join(FOLDERS)}")
    shard = re.search(r'--shard "\$SHARD/(\d+)"', text)
    budget = re.search(r"--budget (\d+)\b", text)
    turn = re.search(
        r'--turn "\$\(\(GITHUB_RUN_NUMBER % (\d+)\)\)/(\d+)"', text)
    if not shard or not budget or not turn or turn[1] != turn[2]:
        raise ValueError(f"{WORKFLOW} names no --shard \"$SHARD/N\", "
                         f"--budget S or --turn "
                         f"\"$((GITHUB_RUN_NUMBER % N))/N\"")
    return int(shard.group(1)), int(budget.group(1)), int(turn.group(1))


def weekly_files(root: pathlib.Path = REPO) -> list[str]:
    """The files the weekly run names, sorted, relative to @p root."""
    out = []
    for folder in FOLDERS:
        for path in (root / folder).rglob("*"):
            if path.suffix in (".c", ".h"):
                out.append(path.relative_to(root).as_posix())
    return sorted(out)


def figures(files: int, safety: int, outputs: int, shards: int,
            budget: int, turns: int) -> dict[str, int]:
    """Every figure the docs state or rest on, from the counts.

    Args:
        files: The files the run names.
        safety: The mutants of shared/safety.
        outputs: The mutants of shared/outputs.
        shards: The shards of the run.
        budget: The seconds after which a shard starts no mutant.
        turns: The runs after which the list of shared/outputs starts over.

    Returns:
        {figure name: value}.
    """
    per_shard = budget // MUTANT_S
    return {"files": files, "mutants": safety + outputs, "safety": safety,
            "outputs": outputs, "shards": shards, "budget": budget,
            "turns": turns,
            "per_shard": per_shard, "run": per_shard * shards}


def count(root: pathlib.Path = REPO) -> dict[str, int]:
    """Count the weekly run's mutants in the tree and derive the figures.

    Returns:
        The counts and the figures derived from them, by name.

    Raises:
        ValueError: The workflow cannot be read.
    """
    shards, budget, turns = weekly_call((root / WORKFLOW).read_text(
        encoding="utf-8"))
    names = weekly_files(root)
    every = mutate.candidates("unused", [str(root / n) for n in names])
    by = {f: sum(m.path.startswith(f + "/") for m in every)
          for f in FOLDERS}
    return figures(len(names), by[FOLDERS[0]], by[FOLDERS[1]], shards,
                   budget, turns)


def phrase(template: str) -> re.Pattern[str]:
    """The pattern of one phrase: figures as groups, spaces as any gap."""
    out = []
    for part in re.split(r"(\{\w+\})", template):
        if part.startswith("{") and part.endswith("}"):
            out.append(f"(?P<{part[1:-1]}>{NUMBER})")
        else:
            out.append(r"[\s#]+".join(re.escape(w)
                                      for w in part.split(" ")))
    return re.compile("".join(out))


def written(value: int, like: str) -> str:
    """@p value with the thousands separator @p like is written with."""
    sep = next((c for c in like if c in ",."), "")
    return f"{value:,}".replace(",", sep) if sep else str(value)


def number(text: str) -> int:
    """The value of a figure as written, separators dropped."""
    return int(re.sub(r"[,.]", "", text))


def compare(name: str, text: str, want: dict[str, int]
            ) -> tuple[str, list[str]]:
    """Hold one file's figures to @p want.

    Args:
        name: The file, as PLACES names it.
        text: Its content.
        want: The counted figures.

    Returns:
        (the text with every figure as counted, the problems in words).
    """
    problems = []
    for template in PLACES[name]:
        pattern = phrase(template)
        found = list(pattern.finditer(text))
        if len(found) != 1:
            problems.append(f"{name}: {len(found)} matches of \"{template}\"; "
                            f"want 1")
            continue
        m = found[0]
        # Replace from the end so earlier spans stay where they are.
        for key in sorted(m.groupdict(), key=m.start, reverse=True):
            have = m.group(key)
            if key == "floor":
                if number(have) >= want["mutants"]:
                    problems.append(f"{name}: says more than {have} mutants, "
                                    f"the tree gives {want['mutants']}")
                continue
            if number(have) != want[key]:
                problems.append(f"{name}: {key} reads {have}, the tree "
                                f"gives {want[key]}")
                text = (text[:m.start(key)] + written(want[key], have)
                        + text[m.end(key):])
    return text, problems


def reach(want: dict[str, int]) -> list[str]:
    """What the pages say of a week's reach and the counts do not bear out."""
    out = []
    if want["run"] < want["safety"]:
        out.append(f"a run reaches {want['run']} mutants, not every one of "
                   f"the {want['safety']} of {FOLDERS[0]}")
    if want["run"] >= want["mutants"]:
        out.append(f"a run reaches all {want['mutants']} mutants, not a part "
                   f"of those of {FOLDERS[1]}")
    behind = max(want["run"] - want["safety"], 0)
    if behind * want["turns"] < want["outputs"]:
        out.append(f"{want['turns']} runs of {behind} mutants of "
                   f"{FOLDERS[1]} do not reach its {want['outputs']}")
    return out


def main(argv: list[str] | None = None, root: pathlib.Path = REPO) -> int:
    """Check or write the figures; 0 when they agree or were written."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true",
                      help="exit 1 when a stated figure differs")
    mode.add_argument("--update", action="store_true",
                      help="write the shards, the budget and the reach")
    args = ap.parse_args(argv)
    try:
        want = count(root)
    except ValueError as err:
        print(f"check_mutants: {err}", file=sys.stderr)
        return 1
    print(f"check_mutants: {want['mutants']} mutants in {want['files']} "
          f"files, {want['safety']} in {FOLDERS[0]}, {want['outputs']} in "
          f"{FOLDERS[1]}; {want['shards']} shards reach {want['run']}")
    if not (args.check or args.update):
        return 0
    wrong = reach(want)
    for line in wrong:
        print(f"check_mutants: {line}", file=sys.stderr)
    failed = bool(wrong)
    for name in PLACES:
        path = root / name
        text = path.read_text(encoding="utf-8")
        new, problems = compare(name, text, want)
        for p in problems:
            print(p, file=sys.stderr)
        # A floor over the count and a lost sentence are a person's to fix.
        unplaced = any("matches of" in p or "says more" in p
                       for p in problems)
        if args.update and new != text:
            path.write_text(new, encoding="utf-8")
            print(f"check_mutants: wrote {name}")
        failed |= unplaced or (args.check and bool(problems))
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
