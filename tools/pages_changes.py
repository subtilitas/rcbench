#!/usr/bin/env python3
"""Decide what a run of pages.yml does: everything, the API only, nothing.

A full run tests the configurator (core, page checks, smoke, the
Playwright matrix) and builds the help and the API reference.  An API-only
run builds the configurator page without its checks, the help and the API
reference.  A run is a full one when a changed path is one of FULL_PATHS:
the configurator, the help, their inputs and the workflow itself.  An
entry ending in / is a folder and matches every path under it; any other
entry matches itself only.

A pull request that changes a path of PART_PATHS or API_PATHS and none of
FULL_PATHS runs every job but the configurator's tests.  One that changes a
path of none of the three touches no web part: its run does nothing, and the
check "Web apps" passes.
The workflow has no path filter on a pull request, because a check of a
workflow that does not start never reports.  On a push the workflow's own
path filter decides, so a push that started a run has web work.

    tools/pages_changes.py --event push --runs RUNS_JSON
    tools/pages_changes.py --event pull_request --base SHA

On a push, the changes are counted from the head commit of the newest
successful push run of pages.yml on main (RUNS_JSON is the answer of
`GET /repos/{repo}/actions/workflows/pages.yml/runs?branch=main&event=push
&status=success`), so a push after a failed or cancelled run is tested
against what was last published.  On a pull request they are counted from
the merge base with the base commit.  A run with no such commit, or one
that is not an ancestor of HEAD, is a full one, as is any other event.

The configurator's data check reads the firmware sources at the release tag
of configurator/package.json, and at HEAD while that tag does not exist: from
the merge of a release pull request to its tag.  Every run is a full one then.

Prints `web=true` or `web=false` and `full=true` or `full=false` for
$GITHUB_OUTPUT, and the reason on standard error.  A case the tool cannot
decide is `true` for both.

SPDX-License-Identifier: MIT
"""

import argparse
import functools
import json
import pathlib
import sys
from collections.abc import Callable, Iterable

from lib import git as lib_git

# What the configurator, its tests and the help are and read.
# test/tools/test_pages_changes.py holds the three lists to the trigger paths
# of a push in pages.yml.
FULL_PATHS = (
    "configurator/",
    "shared/link/include/rcbench_version.h",
    ".github/workflows/pages.yml",
    "help/",
    "docs/img/",
    # The pages the configurator's first card links to (test/ways.test.ts).
    "docs/BuildCarrier.md",
    "docs/BuildCarrier-de.md",
    "docs/Glossary.md",
    "docs/Glossary-de.md",
    "tools/help_site.py",
    "tools/web_nav.py",
    "tools/render_ui.py",
    "shared/ui/include/frame/ui_screen.h",
    "flasher/",
    "tools/flash_manifest.py",
    "test/tools/test_flash_manifest.py",
    "viewer/",
    "inlay/",
    "web/shared/",
    "tools/inlay_catalogue.py",
    "tools/inlay_step_check.py",
    "tools/inlay_assembly_stl.py",
    "test/tools/test_inlay_catalogue.py",
    "test/tools/test_inlay_assembly_stl.py",
    "privacy/",
    "shared/outputs/out_bind.c",
    "firmware/panel/components/board/include/board_pins.h",
    "tools/gen_panel_words.py",
    "tools/panel_words_literal.tsv",
    "tools/textdb.py",
)

# What a check or a test outside the configurator reads or is: a change runs
# every job but the configurator's tests.
# test/tools/test_pages_reads.py collects what the web tests and checks read
# outside their own folder and fails on a file that is in no list.
PART_PATHS = (
    "firmware/iomcu/partitions.json",
    "firmware/iomcu/partitions-rsn9.json",
    "firmware/panel/main/keys/release_signing_pub.pem",
    "test/host/fixtures/",
    "hardware/mechanical/models/",
    "hardware/mechanical/renders/users/",
    "contributions/",
    "tools/contributions_site.py",
    "tools/check_privacy_page.py",
    "tools/gen_log_presets.py",
    "tools/gen_plane_tables.py",
    "tools/release_kind.py",
    # The panel in the browser and what its build reads outside the C sources
    # of the panel; test/tools/test_panel_sim_build.py holds the list to
    # build.sh.
    "web/panel-sim/",
    "tools/ui_sources.py",
    "tools/module_sources.py",
    "test/host/fm_fake.c",
    "test/host/fm_fake.h",
    "test/host/fmt_host_io.h",
    "test/host/files_host_io.c",
    "test/host/files_host_io.h",
    "test/host/sbk_card_rig.h",
    "test/host/plane_card_rig.h",
    "test/host/srvn_push.h",
    "tools/pages_changes.py",
    "test/tools/conftest.py",
)

# What a pull request builds the API reference and the pages for, without
# the configurator's tests.  The C sources are not here: ci.yml runs Doxygen
# on a pull request that changes them, and a push to main publishes them.
API_PATHS = (
    "Doxyfile",
    "tools/install_doxygen.sh",
    "tools/doxygen/",
    # The filter of the *.dox files, with what it imports and reads.
    "tools/check_api_modules.py",
    "tools/check_layers.py",
    "tools/doc_check.py",
    "tools/layers.txt",
)


def matches(path: str, entries: Iterable[str]) -> bool:
    """Tell whether a path is one of a list's.

    Args:
        path: A path relative to the repository root.
        entries: FULL_PATHS, PART_PATHS or API_PATHS.

    Returns:
        True when a folder entry is a prefix of it or a file entry equals
        it.
    """
    return any(path.startswith(entry) if entry.endswith("/")
               else path == entry for entry in entries)


def is_full_path(path: str) -> bool:
    """Tell whether a changed path starts a full run.

    Args:
        path: A path relative to the repository root.

    Returns:
        True when it matches FULL_PATHS.
    """
    return matches(path, FULL_PATHS)


def needs_full(paths: Iterable[str]) -> bool:
    """Tell whether a set of changed paths starts a full run.

    Args:
        paths: The changed paths.

    Returns:
        True when any of them is_full_path.
    """
    return any(is_full_path(path) for path in paths)


def pick_base(runs: dict, reachable: Callable[[str], bool]) -> str | None:
    """Pick the commit a push's changes are counted from.

    Args:
        runs: The workflow-runs answer of the GitHub API, newest first.
        reachable: Tells whether a commit is an ancestor of HEAD.

    Returns:
        The head commit of the newest successful run, or None when there
        is none or it is not reachable.
    """
    for run in runs.get("workflow_runs", []):
        if run.get("conclusion") == "success" and run.get("head_sha"):
            sha = run["head_sha"]
            return sha if reachable(sha) else None
    return None


# git in the directory the tool runs in; a non-zero exit is not raised.
git = functools.partial(lib_git.completed, root=None)


def is_ancestor(sha: str) -> bool:
    """Tell whether a commit exists and is an ancestor of HEAD.

    Args:
        sha: The commit.

    Returns:
        True when `git merge-base --is-ancestor` says so.
    """
    return git("merge-base", "--is-ancestor", sha, "HEAD").returncode == 0


def changed_paths(since: str, merge_base: bool) -> list[str]:
    """List the paths changed between a commit and HEAD.

    Args:
        since: The older commit.
        merge_base: Count from the merge base of since and HEAD.

    Returns:
        Both sides of every change; a rename is a deletion and an addition.

    Raises:
        RuntimeError: git fails.
    """
    spec = f"{since}...HEAD" if merge_base else f"{since}..HEAD"
    # -z: without it git quotes a name with a character outside ASCII, and
    # the quote is part of the path that is compared.
    out = git("diff", "--name-only", "-z", "--no-renames", "--no-ext-diff",
              spec)
    if out.returncode != 0:
        raise RuntimeError(out.stderr.strip())
    return [path for path in out.stdout.split("\0") if path]


def release_is_tagged() -> bool:
    """Tell whether the release the configurator names has its tag.

    Returns:
        True when configurator/package.json gives a version and the clone
        holds its tag.
    """
    try:
        version = json.loads(pathlib.Path("configurator/package.json")
                             .read_text(encoding="utf-8"))["version"]
    except (OSError, ValueError, KeyError):
        return False
    return git("rev-parse", "--quiet", "--verify",
               f"refs/tags/v{version}^{{commit}}").returncode == 0


def decide(event: str, base: str, runs: dict,
           reachable: Callable[[str], bool],
           paths_since: Callable[[str, bool], list[str]]
           ) -> tuple[bool, bool, str]:
    """Decide a run.

    Args:
        event: The GitHub event name.
        base: The pull request's base commit; unused on a push.
        runs: The workflow-runs answer for a push; unused otherwise.
        reachable: Tells whether a commit is an ancestor of HEAD.
        paths_since: Lists the changed paths since a commit (changed_paths).

    Returns:
        Whether the run has web work, whether it is a full one, and why.
    """
    if event == "push":
        since = pick_base(runs, reachable)
        if since is None:
            return (True, True,
                    "no reachable successful push run of pages.yml")
        paths = paths_since(since, False)
    elif event == "pull_request":
        if not base or not _exists(base):
            return True, True, "the base commit is not in the clone"
        paths = paths_since(base, True)
    else:
        return True, True, f"event {event or '?'}"
    hits = [path for path in paths if is_full_path(path)]
    if hits:
        return (True, True, f"{len(hits)} path(s) of FULL_PATHS changed, "
                f"first {hits[0]}")
    if event == "push" or any(
            matches(path, PART_PATHS + API_PATHS) for path in paths):
        return (True, False,
                f"{len(paths)} path(s) changed, none of FULL_PATHS")
    return (False, False, f"{len(paths)} path(s) changed, none of a web part")


def _exists(sha: str) -> bool:
    """Tell whether a commit is in the clone.

    Args:
        sha: The commit.

    Returns:
        True when git can read it as a commit.
    """
    return git("cat-file", "-e", f"{sha}^{{commit}}").returncode == 0


def main(argv: list[str] | None = None) -> int:
    """Print the decision for $GITHUB_OUTPUT.

    Args:
        argv: The arguments; sys.argv[1:] when None.

    Returns:
        0.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--event", required=True)
    parser.add_argument("--base", default="")
    parser.add_argument("--runs", type=pathlib.Path)
    args = parser.parse_args(argv)
    runs: dict = {}
    if args.runs is not None:
        try:
            runs = json.loads(args.runs.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            runs = {}
    try:
        web, full, reason = decide(args.event, args.base, runs, is_ancestor,
                                   changed_paths)
    except RuntimeError as error:
        web, full, reason = True, True, f"git diff failed: {error}"
    if not full and not release_is_tagged():
        web, full = True, True
        reason = "the release of configurator/package.json has no tag yet"
    print(f"web={'true' if web else 'false'}")
    print(f"full={'true' if full else 'false'}")
    print(f"pages_changes: {reason}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
