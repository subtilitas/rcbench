#!/usr/bin/env python3
"""Hold CHANGELOG.md to what a merge can break without a conflict.

.gitattributes merges CHANGELOG.md with `merge=union`: where two branches
add entries at one place, git keeps both and reports no conflict.  Two
results of that are wrong and look like a clean merge:

- a branch that is older than a release adds its entry below the heading
  that `Unreleased` became, so a published section names a change its
  release does not have;
- two branches edit one entry, and both versions stay.

So each released section is the one of its tag, or the one CHANGED (the file
tools/changelog_changed.txt) pins by its digest with the reason it was
changed after the release.  A pinned section that changes again fails until
it is pinned again.  In the unreleased section no two entries have the same
first 60 characters or share 65% of their words.

A section whose tag is not in the clone and which is not pinned is not
compared, and a line says so.  --fetch gets the tags; a shallow clone, as in
CI, gets one commit of each and of its files CHANGELOG.md alone.

    tools/check_changelog.py --check                  exit 1 on a finding
    tools/check_changelog.py --fetch                  get the missing tags
    tools/check_changelog.py --pin VERSION REASON...  after a correction of
                                                      a released section

Not seen: an entry edited twice so that the two differ in their first 60
characters and in more than 35% of their words.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import hashlib
import pathlib
import re
import sys

from lib import git

REPO = pathlib.Path(__file__).resolve().parent.parent
LOG = "CHANGELOG.md"
CHANGED = "tools/changelog_changed.txt"
UNRELEASED = "Unreleased"
HEAD = 60
# Of 47,474 pairs of different entries of one section the closest share 60%.
SHARED_WORDS = 0.65


def sections(text: str) -> dict[str, str]:
    """The sections of a change log by their version, without end space."""
    out = {}
    for part in re.split(r"^(?=## )", text, flags=re.M)[1:]:
        out[part.split()[1]] = part.rstrip()
    return out


def entries(section: str) -> list[str]:
    """The entries of a section, each on one line."""
    # A heading of a group ends the entry above it.
    parts = re.split(r"^(?=- |#)", section, flags=re.M)
    return [" ".join(part.split()) for part in parts if part.startswith("- ")]


def digest(section: str) -> str:
    """The first 16 hexadecimal digits of a section's SHA-256."""
    return hashlib.sha256(section.encode()).hexdigest()[:16]


def tagged(root: pathlib.Path, version: str) -> str | None:
    """CHANGELOG.md at the tag of @p version, None without the tag."""
    return git.output_or_none("show", f"refs/tags/v{version}:{LOG}",
                              root=root)


def read_pins(root: pathlib.Path) -> tuple[dict[str, tuple[str, str]],
                                           list[str]]:
    """Read CHANGED.

    Args:
        root: The repository root.

    Returns:
        The digest and the reason by version, and the lines out of form.
    """
    pins, bad = {}, []
    lines = (root / CHANGED).read_text(encoding="utf-8").splitlines()
    for at, line in enumerate(lines, 1):
        if not line.strip() or line.startswith("#"):
            continue
        m = re.fullmatch(r"(\S+) \| ([0-9a-f]{16}) \| (\S.*)", line)
        if not m:
            bad.append(f"{CHANGED}:{at}: not VERSION | DIGEST | REASON")
        elif m[1] in pins:
            bad.append(f"{CHANGED}:{at}: {m[1]} stands twice")
        else:
            pins[m[1]] = m[2], m[3]
    return pins, bad


def released(root: pathlib.Path, now: dict[str, str]
             ) -> tuple[list[str], list[str]]:
    """Compare the released sections.

    Args:
        root: The repository root.
        now: The sections of the tree.

    Returns:
        The findings, and the versions that were not compared.
    """
    pins, out = read_pins(root)
    skipped = []
    out += [f"{CHANGED}: {version} is no section of {LOG}"
            for version in pins if version not in now]
    for version, text in now.items():
        if version == UNRELEASED:
            continue
        log = tagged(root, version)
        want = sections(log).get(version) if log is not None else None
        if version in pins:
            if digest(text) != pins[version][0]:
                out.append(
                    f"{LOG}: the section {version} is not the one {CHANGED} "
                    "pins; a new entry belongs under Unreleased, a "
                    "correction is pinned with --pin")
            elif text == want:
                out.append(f"{CHANGED}: {version} is as its tag has it and "
                           "needs no line")
        elif log is None:
            skipped.append(version)
        elif text != want:
            extra = [entry for entry in entries(text)
                     if entry not in entries(want or "")]
            more = f", first \"{extra[0][:HEAD]}\"" if extra else ""
            out.append(
                f"{LOG}: the section {version} differs from its tag's in "
                f"{len(extra)} entries{more}; a new entry belongs under "
                "Unreleased, a correction is pinned with --pin")
    return out, skipped


def twice(found: list[str]) -> list[str]:
    """The entries that stand twice or nearly so.

    Args:
        found: The entries of one section.

    Returns:
        One line for each pair.
    """
    words = [set(re.findall(r"\w+", entry)) for entry in found]
    out = []
    for i, entry in enumerate(found):
        for j in range(i):
            both, every = words[i] & words[j], words[i] | words[j]
            if entry[:HEAD] == found[j][:HEAD] or (
                    len(both) >= SHARED_WORDS * len(every)):
                out.append(f"{LOG}: two entries of {UNRELEASED} are nearly "
                           f"one: \"{found[j][:HEAD]}\" and "
                           f"\"{entry[:HEAD]}\"")
    return out


def fetch_logs(root: pathlib.Path, tags: list[str]) -> bool:
    """Get CHANGELOG.md of each tag in one request.

    git would get a file that a fetch with blob:none left out at its first
    use, in a request of its own.

    Args:
        root: The repository root.
        tags: The full names of the tags, in the clone without their files.

    Returns:
        False when the files could not be read.
    """
    logs = {git.output_or_none("rev-parse", "--verify", "--quiet",
                               f"{tag}:{LOG}", root=root) for tag in tags}
    wanted = sorted(log.strip() for log in logs if log)
    return not wanted or git.output_or_none(
        "-c", "fetch.negotiationAlgorithm=noop", "fetch", "--quiet",
        "--no-tags", "--no-write-fetch-head", "--recurse-submodules=no",
        "--filter=blob:none", "origin", *wanted, root=root) is not None


def fetch(root: pathlib.Path) -> int:
    """Get the tags of the released sections that the clone lacks.

    A version without a tag on the remote, as in the pull request of a
    release, stays without one.

    Args:
        root: The repository root.

    Returns:
        0, or 1 when the remote or a tag could not be read.
    """
    now = sections((root / LOG).read_text(encoding="utf-8"))
    lacking = [f"refs/tags/v{version}" for version in now
               if version != UNRELEASED and tagged(root, version) is None]
    if not lacking:
        return 0
    there = git.output_or_none("ls-remote", "--tags", "origin", root=root)
    if there is None:
        print("check_changelog: the tags of origin cannot be read",
              file=sys.stderr)
        return 1
    known = {line.split("\t")[1] for line in there.splitlines()}
    found = [ref for ref in lacking if ref in known]
    wanted = [f"+{ref}:{ref}" for ref in found]
    # In a full clone --depth would cut the history, and --filter would
    # leave files out for good.  All files of 69 tags are 470MB and took
    # 107s; their change logs alone take 4s.
    shallow = (git.output_or_none("rev-parse", "--is-shallow-repository",
                                  root=root) or "").strip() == "true"
    lean = ["--depth", "1", "--filter=blob:none"] if shallow else []
    if wanted and (git.output_or_none("fetch", "--quiet", "--no-tags", *lean,
                                      "origin", *wanted, root=root) is None
                   or (shallow and not fetch_logs(root, found))):
        print("check_changelog: the tags could not be fetched",
              file=sys.stderr)
        return 1
    print(f"check_changelog: {len(wanted)} tags fetched")
    return 0


def pin(root: pathlib.Path, version: str, reason: str) -> int:
    """Write the line of a section that was changed after its release.

    Args:
        root: The repository root.
        version: The section.
        reason: Why it was changed.

    Returns:
        0, or 1 when there is no such released section.
    """
    now = sections((root / LOG).read_text(encoding="utf-8"))
    if version == UNRELEASED or version not in now:
        print(f"check_changelog: {LOG} has no released section {version}",
              file=sys.stderr)
        return 1
    path = root / CHANGED
    line = f"{version} | {digest(now[version])} | {reason}"
    text = path.read_text(encoding="utf-8")
    new, count = re.subn(rf"^{re.escape(version)} \|.*$", lambda _: line,
                         text, flags=re.M)
    path.write_text(new if count else text + line + "\n", encoding="utf-8",
                    newline="\n")
    print(line)
    return 0


def main(argv: list[str] | None = None, root: pathlib.Path = REPO) -> int:
    """Read the command line; the exit status."""
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--check", action="store_true",
                      help="exit 1 on a finding")
    mode.add_argument("--fetch", action="store_true",
                      help="get the tags of the released sections")
    mode.add_argument("--pin", nargs="+", metavar=("VERSION", "REASON"),
                      help="accept a released section as it stands")
    args = ap.parse_args(argv)
    if args.fetch:
        return fetch(root)
    if args.pin:
        if len(args.pin) < 2:
            ap.error("--pin needs a version and a reason")
        return pin(root, args.pin[0], " ".join(args.pin[1:]))
    now = sections((root / LOG).read_text(encoding="utf-8"))
    out, skipped = released(root, now)
    out += twice(entries(now.get(UNRELEASED, "")))
    for line in out:
        print(line)
    if skipped:
        print(f"check_changelog: not compared, no tag in this clone: "
              f"{', '.join(skipped)}; --fetch gets the tags")
    if not out:
        print(f"check_changelog: {len(now) - 1 - len(skipped)} released "
              "sections agree")
    return 1 if out else 0


if __name__ == "__main__":
    raise SystemExit(main())
