"""check_file_comments.py: the opening comment of each kind of file.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import check_file_comments as cfc

DOC = "/** The pulse width the channel drives, in microseconds. */\n"


def kinds(path, text):
    """Judge one file and list what is found as `kind:name`.

    Args:
        path: The path of the file in the repository.
        text: Its text.

    Returns:
        The findings of the rule of its kind.
    """
    kind = cfc.kind_of(path)
    if kind == "web":
        found = cfc.web_findings(path, text)
    elif kind == "c":
        found = cfc.c_findings(text)
    else:
        found = cfc.hash_findings(path, text)
    return [f"{k}:{n}" for k, n in found]


@pytest.mark.parametrize("path, kind", [
    ("viewer/src/main.ts", "web"),
    ("web/shared/lang.ts", "web"),
    ("configurator/core/index.ts", "web"),
    ("flasher/vite.config.ts", "web"),
    ("test/host/test_text.c", "c"),
    ("test/host/stub/x.h", "c"),
    ("tools/sign_images.sh", "hash"),
    ("firmware/panel/components/board/CMakeLists.txt", "hash"),
    ("firmware/iomcu/pico_sdk_import.cmake", None),
    ("third_party/qr/CMakeLists.txt", None),
    (".github/workflows/ci.yml", "hash"),
    (".github/dependabot.yml", None),
    ("shared/can/can.c", None),
    ("tools/check_docs.py", None),
    ("viewer/node_modules/x/index.js", None),
    ("docs/Building.md", None),
])
def test_each_file_has_the_rule_of_its_kind(path, kind):
    """The web apps, the host tests and the build files are read."""
    assert cfc.kind_of(path) == kind


@pytest.mark.parametrize("text, found", [
    ("// Reads the stored language of the page.\nexport {};\n", []),
    ("/** Reads the stored language of the page. */\nexport {};\n", []),
    ("/*\n * Reads the stored language\n * of the page.\n */\n", []),
    ("#!/usr/bin/env node\n// Writes the size of the build to the log.\n", []),
    ("// SPDX-License-Identifier: MIT\n// Writes the build's size.\n", []),
    ("\n\n// Holds the budgets of the page, in bytes.\n", []),
    ("import { x } from './x.ts';\n", ["opening:"]),
    ("", ["opening:"]),
    ("// SPDX-License-Identifier: MIT\nimport x from 'x';\n", ["opening:"]),
    ("// The page.\nimport x from 'x';\n", ["opening:"]),
    ("// @ts-check\nimport x from 'x';\n", ["opening:"]),
    ("// We read the stored language of the page.\n", ["wording:"]),
])
def test_a_web_file_opens_with_what_it_holds(text, found):
    """A comment of 3 words or more opens the file; a licence is none."""
    assert kinds("viewer/src/a.ts", text) == found


@pytest.mark.parametrize("text, found", [
    (DOC + "export function clamp(us: number): number { return us; }\n", []),
    ("export function clamp(us: number): number { return us; }\n",
     ["export:clamp"]),
    ("export const LIMIT = 4;\n", ["export:LIMIT"]),
    ("export type Lang = 'en' | 'de';\n", ["export:Lang"]),
    ("export interface Run { x: number }\n", ["export:Run"]),
    ("export class Latest {}\n", ["export:Latest"]),
    ("export enum Mode { A }\n", ["export:Mode"]),
    ("export async function load(): Promise<void> {}\n", ["export:load"]),
    ("export declare function load(): void;\n", ["export:load"]),
    (DOC + "\nexport const X = 1;\n", []),
    ("/** The limit. */\nexport const LIMIT = 4;\n", ["filler:LIMIT"]),
    ("/** Clamp. */\nexport function clamp(): void {}\n", ["filler:clamp"]),
    ("/** Of the page lang. */\nexport type PageLang = string;\n",
     ["filler:PageLang"]),
    ("/** We clamp the width to the endpoints. */\nexport const A = 1;\n",
     ["wording:A"]),
    ("/** The width, as it was before the change. */\nexport const A = 1;\n",
     []),
    ("/** The width; previously 40px. */\nexport const A = 1;\n",
     ["wording:A"]),
    ("// not a doc block\nexport const A = 1;\n", ["export:A"]),
    ("/* not a doc block either */\nexport const A = 1;\n", ["export:A"]),
    ("export { a } from './a.ts';\nexport * from './b.ts';\n", []),
    ("const local = 1;\nfunction inner() {}\n", []),
    ("  export const indented = 1;\n", []),
    ("/**\n * The width.\n * @param us Microseconds.\n */\n"
     "export function w(us: number): number { return us; }\n", []),
])
def test_an_export_says_what_it_is(text, found):
    """An export has a block that is no repeat of its name and no history."""
    head = "// The module under test, for the cases.\n"
    assert kinds("viewer/src/a.ts", head + text) == found


def test_the_exports_of_a_test_file_are_not_judged():
    """A test helper needs no block; the file still opens with a comment."""
    text = "// Helpers of the tests of the page.\nexport const A = 1;\n"
    for path in ("viewer/test/a.test.ts", "viewer/e2e/lib/x.ts",
                 "viewer/src/a.spec.ts", "web/shared/test/x.ts"):
        assert kinds(path, text) == []
        assert kinds(path, "export const A = 1;\n") == ["opening:"]


@pytest.mark.parametrize("text, found", [
    ("/**\n * @file\n * @brief A rig for the angle node.\n */\n", []),
    ("/**\n * @file rig.h\n * @brief A rig for the angle node.\n */\n", []),
    ("/** @file\n *  @brief A rig for the angle node. */\n", []),
    ("/*\n * A rig for the angle node.\n */\n", ["opening:"]),
    ("/**\n * @file\n */\n", ["opening:"]),
    ("/**\n * @file\n * @brief\n */\n", ["opening:"]),
    ("/**\n * @brief A rig for the angle node.\n */\n", ["opening:"]),
    ("#include <stdint.h>\n", ["opening:"]),
    ("", ["opening:"]),
])
def test_a_host_test_opens_with_a_file_block_that_has_a_brief(text, found):
    """The block holds @file and a @brief with text."""
    assert kinds("test/host/x.c", text) == found


@pytest.mark.parametrize("path, text, found", [
    ("a.sh", "#!/bin/sh\n# Signs the images of a build.\nset -e\n", []),
    ("a.sh", "#!/bin/sh\n# SPDX-License-Identifier: MIT\n"
             "# Signs the images of a build.\n", []),
    ("a.sh", "#!/bin/sh\n# SPDX-License-Identifier: MIT\nset -e\n",
     ["opening:"]),
    ("a.sh", "#!/bin/sh\n# shellcheck disable=SC2034\nset -e\n",
     ["opening:"]),
    ("a.sh", "#!/bin/sh\nset -e\n# Signs the images.\n", ["opening:"]),
    ("a.sh", "#!/bin/sh\n# Signs.\nset -e\n", ["opening:"]),
    ("a.sh", "#!/bin/sh\n#\n# Signs the images of a build.\n", []),
    ("CMakeLists.txt", "# The decoder of the S.BUS frames.\nproject(x)\n", []),
    ("CMakeLists.txt", "idf_component_register(SRCS a.c)\n", ["opening:"]),
    ("x/role.cmake", "\ncmake_minimum_required(VERSION 3.20)\n",
     ["opening:"]),
    (".github/workflows/a.yml", "name: A\n\n# Builds the image of the board.\n"
                                "on: push\n", []),
    (".github/workflows/a.yml", "name: A\n\non: push\n# Builds the image.\n",
     ["opening:"]),
    (".github/workflows/a.yml", "name: A\n", ["opening:"]),
])
def test_a_build_file_opens_with_a_comment_that_says_what_it_does(
        path, text, found):
    """The first comment after shebang, licence and name has 3 words."""
    assert kinds(path, text) == found


def make_tree(tmp_path, files):
    """Write a scratch repository whose files are tracked.

    Args:
        tmp_path: The directory to make it in.
        files: Paths mapped to their text.

    Returns:
        The repository root.
    """
    root = tmp_path / "repo"
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    subprocess.run(["git", "init", "-q", str(root)], check=True)
    subprocess.run(["git", "add", "-A"], cwd=root, check=True)
    return root


def test_a_finding_fails_the_check(tmp_path, capsys):
    """A finding fails --check, and a fixed file passes."""
    files = {
        "viewer/src/a.ts": "// Holds the page's state.\nexport const A = 1;\n",
        "viewer/src/b.ts": "// Holds the page's other state.\n"}
    root = make_tree(tmp_path, files)
    args = ["--check", "--root", str(root)]
    assert cfc.main(args) == 1
    assert "viewer/src/a.ts: export A" in capsys.readouterr().out
    (root / "viewer/src/a.ts").write_text(
        "// Holds the page's state.\n/** The state of the page. */\n"
        "export const A = 1;\n", encoding="utf-8")
    assert cfc.main(args) == 0
    # A new file without a comment fails.
    (root / "viewer/src/c.ts").write_text("export const C = 1;\n",
                                          encoding="utf-8")
    subprocess.run(["git", "add", "-A"], cwd=root, check=True)
    assert cfc.main(args) == 1
    out = capsys.readouterr().out
    assert "viewer/src/c.ts: opening" in out
    assert "viewer/src/c.ts: export C" in out


def test_the_listing_prints_each_finding(tmp_path, capsys):
    """Without a flag the tool lists the findings, one a line."""
    root = make_tree(tmp_path, {"inlay/src/a.ts": "export const A = 1;\n"})
    assert cfc.main(["--root", str(root)]) == 0
    assert capsys.readouterr().out.split("\n")[:2] == [
        "inlay/src/a.ts\texport\tA", "inlay/src/a.ts\topening\t"]


def test_the_tree_has_no_finding():
    """Every tracked file of the tree passes the rules."""
    assert cfc.main(["--check"]) == 0


def history(kind, text):
    """List the history findings of a source as `line: word`.

    Args:
        kind: "c" or "py".
        text: The source.

    Returns:
        The names of the findings.
    """
    return [n for k, n in cfc.comment_findings(kind, text) if k == "history"]


@pytest.mark.parametrize("text, found", [
    ("/* Fixed in PR #345. */\n", ["1: Fixed in PR #345"]),
    ("// merged pull request #12 again\n", ["1: merged pull request #12"]),
    ("/*\n * The cap (#345) is 5V.\n */\n", ["2: (#345)"]),
    ("// issue #77: the wrap\n", ["1: issue #77"]),
    ("/* Not a number: pull request, colour #777, sub sp, #16. */\n", []),
    ("/* Previously the wrap was 5s. */\nint x;\n", ["1: Previously"]),
    ("int x; /* formerly y */\n", ["1: formerly"]),
    ("// we think\n// so, and our guess\n", ["1: we", "2: our"]),
    ("// It used to read the row.\n", ["1: used to"]),
    ("// The pin is used to wake it; or used to gate it.\n", []),
    ("// A mention of \"we\" and `previously` passes.\n", []),
    ('const char *s = "we /* previously */";\nchar c = \'"\';\n', []),
    ("/* A wedge. ourselves, answer. */\n", []),
])
def test_a_c_comment_holds_no_pull_request_number_and_no_history(text, found):
    """The numbers and words of a history are not in a comment of C."""
    assert history("c", text) == found


def test_a_python_comment_and_a_docstring_are_read():
    """A `#` comment and a docstring; a string that is a value is not."""
    text = ('"""Module: we wrote it."""\n'
            "x = 'we previously'  # fixed by PR 12 #345\n"
            "def f():\n"
            '    """It used to fail."""\n')
    assert history("py", text) == [
        "1: we", "2: fixed by PR 12 #345", "4: used to"]
    assert history("py", "def broken(:\n  # we\n") == []


@pytest.mark.parametrize("path, kind", [
    ("shared/ui/a.c", "c"), ("firmware/panel/main/x.h", "c"),
    ("test/host/test_a.c", "c"), ("testbench/x/y.c", "c"),
    ("tools/a.py", "py"), ("test/tools/test_a.py", "py"),
    ("testbench/ygesim/ygesim.py", "py"),
    ("firmware/x/managed_components/a.c", None), ("third_party/a.c", None),
    ("docs/a.md", None), ("configurator/core/a.ts", None),
])
def test_the_roots_of_the_history_rule(path, kind):
    """C of the code and tests, Python of the tools and tests."""
    assert cfc.comment_kind(path) == kind


def test_a_comment_finding_names_its_line_and_fails_the_check(tmp_path):
    """The check lists `file<TAB>history<TAB>line: word`."""
    (tmp_path / "tools").mkdir()
    (tmp_path / "tools" / "a.py").write_text("# we\nx = 1\n",
                                              encoding="utf-8")
    subprocess.run(["git", "init", "-q", str(tmp_path)], check=True)
    subprocess.run(["git", "-C", str(tmp_path), "add", "-A"], check=True)
    assert cfc.scan(tmp_path) == ["tools/a.py\thistory\t1: we"]
