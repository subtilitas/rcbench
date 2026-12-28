"""release.py: the version of the tree, and the release of the web pages.

A tree of a few files stands for the repository; the last cases read the
repository's own table.

SPDX-License-Identifier: MIT
"""

import pathlib
import re
import subprocess

import pytest

import release as rel

HEADER = """#define RCBENCH_VERSION_MAJOR 0
#define RCBENCH_VERSION_MINOR 24
#define RCBENCH_VERSION_PATCH 1
#define RCBENCH_VERSION_RC 6
#define RCBENCH_VERSION_RC_SUFFIX "-rc"
/** @brief "0.24.1-rc6", for anything that prints it. */
"""
TABLE = """# kind, files, text, reason
place\tshared/link/include/rcbench_version.h\t@brief "{V}"\tthe comment
place\tdocs/*.md\t\\brcbench-dial-{V}\\.bin\tthe image
place\tdocs/*.md\t^Firmware: {V}$\tthe report
measured\tdocs/Size.md\tthe panel at {V} is\tthe panel image's size
limit\tdocs/A.md\tup to v0.24.1-rc6 have\tno receiver
fact\tdocs/A.md\t`rcbench-dial-0.24.0-rc1.bin`\tan example
fact\tdocs/A.md\ton 2026-12-18 with v0.24.1-rc6\ta date
"""
DOC = """rcbench-dial-0.24.1-rc6.bin, not rcbench-dial-0.24.1-rc6.bin.old.\r
Firmware: 0.24.1-rc6
An rc is `rcbench-dial-0.24.0-rc1.bin`.
Releases up to v0.24.1-rc6 have none.
Measured on 2026-12-18 with v0.24.1-rc6.
"""
CATALOGUE = """const OUT_BIND = 'shared/bind.c';
  src: repo('docs/A.md', 4, 'have none'),
  src: repo(OUT_BIND, 1, "it's here"),
const PAD_ROWS: Array<[number, string, number | null, number]> = [
  [1, 'GP0', 0, 2], [3, 'GND', null, 3],
];
"""
BIND = "/* it's here */\n    {  0,  1, false },\n    {  3, LINK_PAD_GND },\n"


def git(root, *args):
    """Run git in the tree @p root."""
    subprocess.run(["git", "-C", str(root), "-c", "user.name=t",
                    "-c", "user.email=t@example.org", *args], check=True,
                   capture_output=True)


def put(root, path, text):
    """Write a file of the tree with the line ends of @p text."""
    (root / path).parent.mkdir(parents=True, exist_ok=True)
    (root / path).write_bytes(text.encode("utf-8"))


def edit(root, path, old, new):
    """Replace a text of one file, which holds it."""
    text = (root / path).read_bytes().decode("utf-8")
    assert old in text
    put(root, path, text.replace(old, new))


@pytest.fixture(name="tree")
def fixture_tree(tmp_path):
    """A repository at 0.24.1-rc6 whose texts agree, tagged as released."""
    put(tmp_path, rel.HEADER, HEADER)
    put(tmp_path, rel.TABLE, TABLE)
    put(tmp_path, "docs/A.md", DOC)
    put(tmp_path, "docs/Size.md", "the panel at 0.24.1-rc4 is 5 bytes\n")
    put(tmp_path, "CHANGELOG.md", "## Unreleased\n\n## 0.24.1-rc6 - 2026\n")
    put(tmp_path, "shared/bind.c", BIND)
    put(tmp_path, rel.PACKAGE, '{\n  "version": "0.24.1-rc6"\n}\n')
    put(tmp_path, rel.LOCK,
        '{\n  "version": "0.24.1-rc6",\n  "packages": {\n    "": {\n'
        '      "version": "0.24.1-rc6"\n    }\n  }\n}\n')
    put(tmp_path, rel.DRAWINGS, '{\n "release": "0.24.1-rc6",\n "x": 1\n}\n')
    put(tmp_path, rel.WORDS, "// at the tag v0.24.1-rc6, the release\n")
    put(tmp_path, rel.CATALOGUE, CATALOGUE)
    put(tmp_path, "tools/gen_panel_words.py", "print('words')\n")
    git(tmp_path, "init", "-q")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "rc6")
    git(tmp_path, "tag", "v0.24.1-rc6")
    return tmp_path


def files(root):
    """Give the bytes of every file git tracks."""
    return {f: (root / f).read_bytes() for f in rel.tree_files(root)}


def bump(root, version, *flags):
    """Run bump without the screenshots."""
    return rel.main(["bump", version, "--no-render", *flags], root)


def test_a_bump_writes_the_places_and_leaves_the_rest(tree, capsys):
    """The header and the places move; examples and dates stay."""
    assert bump(tree, "0.24.1-rc7") == 0
    assert rel.tree_version(rel.read(tree, rel.HEADER)) == "0.24.1-rc7"
    assert '"0.24.1-rc7", for' in rel.read(tree, rel.HEADER)
    doc = rel.read(tree, "docs/A.md")
    assert doc.count("rcbench-dial-0.24.1-rc7.bin") == 2
    assert "Firmware: 0.24.1-rc7\n" in doc and "bin.old.\r\n" in doc
    assert "0.24.0-rc1.bin" in doc and "18 with v0.24.1-rc6." in doc
    out = capsys.readouterr().out
    assert 'CHANGELOG.md: the section "## 0.24.1-rc7 - ' in out
    assert ("docs/Size.md:1: the panel image's size: ./rc build iomcu "
            "iomcu-rbmod panel-release, then python3 tools/release.py "
            "size") in out
    assert 'docs/A.md:4: "up to v0.24.1-rc6 have": still true' in out
    assert "docs/A.md:5" not in out and "docs/A.md:3" not in out
    assert "release.py pages 0.24.1-rc7" in out
    assert rel.main(["--check"], tree) == 0


def test_a_bump_back_restores_every_byte(tree):
    """--back gives the bytes from before, from another rc and a final."""
    before = files(tree)
    for version in ("0.24.1-rc7", "0.24.1", "0.25.0"):
        assert bump(tree, version) == 0
        assert files(tree) != before
        assert bump(tree, "0.24.1-rc6", "--back") == 0
        assert files(tree) == before


def test_a_bump_leaves_the_web_pages_alone(tree):
    """The release the pages describe follows the published one."""
    before = {f: b for f, b in files(tree).items() if "configurator" in f}
    assert bump(tree, "0.24.1-rc7") == 0
    assert before == {f: files(tree)[f] for f in before}


@pytest.mark.parametrize("version, flags, why", [
    ("0.24.1-rc6", [], "is at 0.24.1-rc6 already"),
    ("0.24.1-rc5", [], "is older than"),
    ("0.24.0", [], "is older than"),
    ("0.24.1", ["--back"], "is newer than"),
    ("0.24.1-rc0", [], "is not vMAJOR"),
    ("v0.24.2", [], "is not vMAJOR"),
])
def test_a_bump_refuses_a_version(tree, capsys, version, flags, why):
    """A version out of form or out of order writes nothing."""
    before = files(tree)
    assert bump(tree, version, *flags) == 1
    assert why in capsys.readouterr().err
    assert files(tree) == before


def test_a_bump_refuses_a_tree_that_disagrees(tree, capsys):
    """A place at another version would be lost in the bump."""
    edit(tree, "docs/A.md", "Firmware: 0.24.1-rc6", "Firmware: 0.24.1-rc5")
    before = files(tree)
    assert bump(tree, "0.24.1-rc7") == 1
    assert "docs/A.md:2: names 0.24.1-rc5" in capsys.readouterr().err
    assert files(tree) == before


@pytest.mark.parametrize("version, kind", [
    ("0.24.1-rc7", "testing release, a pre-release"),
    ("0.25.0", "testing release, a pre-release"),
    ("0.24.2", "stable release"),
    ("0.26.0-rc1", "testing release, a pre-release"),
])
def test_the_kind_follows_the_rc_and_the_minor_number(version, kind):
    """An rc and an odd minor number are testing releases."""
    assert kind in rel.kind_line(version)


@pytest.mark.parametrize("path, old, new, want", [
    (rel.HEADER, "RC 6", "RC 7", "rcbench_version.h:6: names 0.24.1-rc6"),
    ("docs/A.md", "Releases up", "The tree is 0.24.1-rc6. Releases up",
     "docs/A.md:4: names 0.24.1-rc6 outside"),
    ("docs/A.md", "Releases up", "Since 0.24.1-rc10. Releases up",
     "docs/A.md:4: names 0.24.1-rc10 outside"),
    ("docs/A.md", "0.24.0-rc1.bin", "0.24.0-rc2.bin", "matches no text"),
    (rel.DRAWINGS, "rc6", "rc5", "anchors.json names release 0.24.1-rc5"),
    (rel.WORDS, "rc6", "rc5", "panel_words.ts names release 0.24.1-rc5"),
    (rel.LOCK, '      "version": "0.24.1-rc6"', '      "version": "0.1.0"',
     "package-lock.json packages names release 0.1.0"),
])
def test_the_check_names_a_text_that_disagrees(tree, capsys, path, old, new,
                                               want):
    """One edit, one problem, with its file and line."""
    edit(tree, path, old, new)
    assert rel.main(["--check"], tree) == 1
    assert want in capsys.readouterr().out


@pytest.mark.parametrize("text", [
    "0.24.1-rc2 is older.", "0.24.1 is the final one.", "10.24.1-rc6",
    "0.24.1-rc? is unknown.", "0.24.1-rc5 too."])
def test_the_check_leaves_other_versions_alone(tree, text):
    """An older rc, the final release and longer numbers are no problem."""
    put(tree, "docs/B.md", text + "\n")
    git(tree, "add", "-A")
    assert rel.main(["--check"], tree) == 0


def test_a_final_release_only_lists_the_texts_outside(tree, capsys):
    """An example may name the final release before the tree is at it."""
    put(tree, "docs/B.md", "note 0.24.1, 2 openings\n")
    git(tree, "add", "-A")
    assert bump(tree, "0.24.1") == 0
    capsys.readouterr()
    assert rel.main(["--check"], tree) == 0
    assert "note: docs/B.md:1: names 0.24.1" in capsys.readouterr().out


def test_the_pages_are_never_newer_than_the_tree(tree, capsys):
    """The pages describe a published release."""
    for path in (rel.PACKAGE, rel.LOCK, rel.DRAWINGS, rel.WORDS):
        edit(tree, path, "rc6", "rc7")
    assert rel.main(["--check"], tree) == 1
    assert "newer than the tree's 0.24.1-rc6" in capsys.readouterr().out


@pytest.mark.parametrize("row", [
    "place\tdocs/A.md\tno version\twhy", "fact\tdocs/A.md\t{V}\twhy",
    "other\tdocs/A.md\ttext\twhy", "fact\tdocs/A.md\ttext"])
def test_a_row_out_of_form_is_named(tree, capsys, row):
    """The line of the table is in the message."""
    put(tree, rel.TABLE, TABLE + row + "\n")
    assert rel.main(["--check"], tree) == 1
    assert f"{rel.TABLE}:9: " in capsys.readouterr().err


def test_the_pages_follow_the_tag(tree, capsys):
    """Without the tag nothing is written; with it, all five files."""
    assert bump(tree, "0.24.1-rc7") == 0
    put(tree, "docs/A.md", "\n\n" + rel.read(tree, "docs/A.md"))
    put(tree, "shared/bind.c", "\n" + BIND)
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "rc7")
    before = files(tree)
    assert rel.main(["pages", "0.24.1-rc7"], tree) == 1
    assert "no tag v0.24.1-rc7" in capsys.readouterr().err
    assert files(tree) == before
    git(tree, "tag", "v0.24.1-rc7")
    assert rel.main(["pages", "0.24.1-rc7"], tree) == 0
    said = dict(rel.page_releases(tree))
    del said[rel.WORDS]                 # gen_panel_words.py writes it
    assert set(said.values()) == {"0.24.1-rc7"} and len(said) == 4
    source = rel.read(tree, rel.CATALOGUE)
    assert "'docs/A.md', 6, " in source and "OUT_BIND, 2, " in source
    assert "[1, 'GP0', 0, 3], [3, 'GND', null, 4]" in source
    changed = {f for f, b in files(tree).items() if before[f] != b}
    assert changed == {rel.PACKAGE, rel.LOCK, rel.DRAWINGS, rel.CATALOGUE}


@pytest.mark.parametrize("was, now, line, odd", [
    ("a\nx\n", "x\na\n", 1, 0),             # one line holds it
    ("x\na\nx\n", "x\na\na\nx\n", 4, 0),    # as many: the second stays second
    ("a\nb\nx\n", "x\na\nx\n", 3, 1),       # one more: not certain
    ("a\nb\nx\n", "a\n", 3, 1),             # gone
    ("a\nb\nx\n", None, 3, 1),              # no such file
])
def test_an_anchor_moves_to_a_certain_line_only(was, now, line, odd):
    """The anchor of line 2 or 3 before, and its line after."""
    at = 2 if was.startswith("a\nx") else 3
    out, moved, left = rel.moved_anchors(
        f"repo('f.md', {at}, 'x')", lambda _: now, lambda _: was)
    assert out == f"repo('f.md', {line}, 'x')"
    assert moved == (line != at) and len(left) == odd


def test_the_screenshots_are_drawn_in_both_languages(tree, monkeypatch):
    """A bump draws every picture of the panel, the Dials and the nodes."""
    calls = []

    def run(args, **_kw):
        calls.append(args[1:])
        return subprocess.CompletedProcess(args, 0)

    listed = rel.tree_files(tree)
    monkeypatch.setattr(rel, "tree_files", lambda _root: listed)
    monkeypatch.setattr(rel.subprocess, "run", run)
    assert rel.main(["bump", "0.24.1-rc7"], tree) == 0
    assert calls == [["tools/render_ui.py", "--lang", "all"],
                     ["tools/render_dial.py"], ["tools/render_node.py"],
                     ["tools/render_rnode.py"]]


def test_the_repository_agrees_with_its_header(capsys):
    """Every place of the table is in the tree, at the tree's version."""
    assert rel.main(["--check"]) == 0, capsys.readouterr().out
    assert rel.main(["version"]) == 0


def rc_since_fault(changelog, since):
    """Say why DEVUPD_RC_SINCE is not the first release with a node's rc.

    The entry stands under Unreleased until a release has it: every release
    out is older than the constant then.  After that its section names it.
    """
    before, _, rest = changelog.partition(
        "- UPDATES names the release candidate a sensor node runs")
    if not rest:
        return "CHANGELOG.md has no entry of the change"
    section = re.findall(r"^## (\S+)", before, re.M)[-1]
    if section != "Unreleased":
        return "" if section == since else f"the change came with {section}"
    newest = re.search(r"^## (\d\S*)", rest, re.M).group(1)
    return "" if rel.key(newest) < rel.key(since) else \
        f"{newest} is out without the change"


def test_the_nodes_rc_names_its_first_release():
    """DEVUPD_RC_SINCE, the texts and CHANGELOG.md name one release."""
    text = rel.read(rel.ROOT, "shared/devupd/include/devupd.h")
    got = re.search(r"DEVUPD_RC_SINCE \(\(fw_version_t\)\{ (\d+)u, (\d+)u, "
                    r"(\d+)u, (\d+)u \}\)", text)
    since = "%s.%s.%s" % got.groups()[:3] \
        + (f"-rc{got[4]}" if got[4] != "0" else "")
    assert not rc_since_fault(rel.read(rel.ROOT, "CHANGELOG.md"), since)
    rows = [r for r in rel.table(rel.ROOT) if "DEVUPD_RC_SINCE" in r.reason]
    assert rows
    for row in rows:
        assert re.findall(rel.VERSION, row.text) == [since], row


@pytest.mark.parametrize("released, moved, fault", [
    ("0.24.1-rc7", False, ""),
    ("0.24.1-rc8", True, ""),
    ("0.24.1-rc8", False, "0.24.1-rc8 is out without the change"),
    ("0.24.1-rc9", True, "the change came with 0.24.1-rc9"),
])
def test_a_release_without_the_nodes_rc_is_named(released, moved, fault):
    """A release tagged without the change, or another first one, fails."""
    entry = "- UPDATES names the release candidate a sensor node runs, x.\n"
    head = f"## {released} - 2026-12-26\n"
    text = "## Unreleased\n" + (head + entry if moved else entry + head)
    assert rc_since_fault(text, "0.24.1-rc8") == fault


IMAGE_BYTES = 5_644_304
SLOT_BYTES = 8_126_464


@pytest.fixture(name="build")
def fixture_build(tree, tmp_path, monkeypatch):
    """A release build of the panel at 0.24.1-rc6, with the texts to write."""
    put(tree, rel.TABLE, TABLE.replace(
        "measured\tdocs/Size.md\tthe panel at {V} is\t"
        "the panel image's size\n",
        "measured\tdocs/Size.md\tthe panel at {V} is\tthe panel image's size\n"
        "measured\tdocs/Size-de.md\tbei {V} hat\tthe panel image's size\n"))
    put(tree, "docs/Size.md", "the panel at 0.24.1-rc4 is 5,272,800 bytes,\n"
        "2,853,664 (35.1%) under the slot of 8,126,464. Next 1,000.\n")
    put(tree, "docs/Size-de.md", "bei 0.24.1-rc4 hat 5 272 800 Bytes, "
        "2 853 664\n(35,1%) unter dem Slot von 8 126 464.\n")
    git(tree, "add", "-A")
    folder = tmp_path / rel.RELEASE_BUILD
    data = bytearray(IMAGE_BYTES)
    data[0] = rel.c6_image.IMAGE_MAGIC
    data[32:36] = rel.c6_image.DESC_MAGIC.to_bytes(4, "little")
    data[48:58] = b"0.24.1-rc6"
    (folder / "partition_table").mkdir(parents=True)
    (folder / rel.image_slot.IMAGE).write_bytes(data)
    (folder / rel.image_slot.TABLE).write_bytes(b"")
    (folder / "CMakeCache.txt").write_text(
        "RCBENCH_IOMCU_BIN:UNINITIALIZED=/a.bin\n"
        "RCBENCH_IOMCU_RBMOD_BIN:UNINITIALIZED=/b.bin\n")
    monkeypatch.setattr(rel.image_slot, "ota_slots", lambda _table: {
        "ota_0": SLOT_BYTES, "ota_1": SLOT_BYTES})
    return folder


def test_the_size_goes_into_both_languages(tree, build, capsys):
    """Each page keeps its own marks and line ends."""
    assert build.is_dir()
    assert rel.main(["size"], tree) == 0
    assert (tree / "docs/Size.md").read_text() == (
        "the panel at 0.24.1-rc6 is 5,644,304 bytes,\n"
        "2,482,160 (30.5%) under the slot of 8,126,464. Next 1,000.\n")
    assert (tree / "docs/Size-de.md").read_text() == (
        "bei 0.24.1-rc6 hat 5 644 304 Bytes, 2 482 160\n"
        "(30,5%) unter dem Slot von 8 126 464.\n")
    assert rel.main(["size"], tree) == 0
    assert "holds docs/Size.md" in capsys.readouterr().out


@pytest.mark.parametrize("path, old, new, why", [
    ("CMakeCache.txt", "=/b.bin", "=", "carries no RCBENCH_IOMCU_RBMOD_BIN"),
    ("CMakeCache.txt", "RCBENCH_IOMCU_BIN:UNINITIALIZED=/a.bin\n", "",
     "carries no RCBENCH_IOMCU_BIN"),
    ("rcbench-panel.bin", "0.24.1-rc6", "0.24.1-rc5", "holds 0.24.1-rc5"),
])
def test_the_size_of_another_image_is_refused(tree, build, capsys, path, old,
                                              new, why):
    """Neither an old build nor one without the IOmcu images is measured."""
    data = (build / path).read_bytes()
    assert old.encode() in data
    (build / path).write_bytes(data.replace(old.encode(), new.encode()))
    before = files(tree)
    assert rel.main(["size"], tree) == 1
    assert why in capsys.readouterr().err
    assert files(tree) == before


def test_size_leaves_the_figure_of_another_image(tree, build, capsys):
    """A node's size names the release it was measured at."""
    assert build.is_dir()
    texts = tree / "tools/release_texts.tsv"
    texts.write_text(texts.read_text(encoding="utf-8")
                     + "measured\tdocs/Node.md\tbytes at {V},\t"
                       "the node image's size\n", encoding="utf-8")
    node = tree / "docs/Node.md"
    node.write_text("778,368 bytes at 0.24.1-rc5, 49.5% of a slot.\n",
                    encoding="utf-8")
    assert rel.main(["size"], tree) == 0
    assert "0.24.1-rc5, 49.5%" in node.read_text(encoding="utf-8")
    assert "docs/Node.md" not in capsys.readouterr().out


def test_the_repository_holds_the_figures_size_writes():
    """The measured texts of the docs are of the form it reads."""
    texts, _ = rel.scan(rel.ROOT, rel.table(rel.ROOT))
    found = [t.path for t in texts for _, end, row in t.kept
             if row.kind == "measured" and rel.FIGURES.match(t.text, end)]
    assert sorted(found) == ["docs/Performance-de.md", "docs/Performance.md"]


def test_a_bump_draws_with_every_tool_ci_checks():
    """A picture CI compares is not left with the version before."""
    ci = (rel.ROOT / ".github/workflows/ci.yml").read_text(encoding="utf-8")
    checked = set(re.findall(r"python3 (tools/render_\w+\.py) --check", ci))
    assert checked == {tool[0] for tool in rel.RENDERERS}
    for name in checked:
        assert (rel.ROOT / name).is_file()


def test_a_limit_text_matches_across_a_line_break():
    """A page a tool wraps puts the break where a space of the row is."""
    row = rel.Row("limit", ("docs/A.md",), "up to v0.24.1-rc6 have", "r", 1)
    assert row.pattern().search("Releases up to\nv0.24.1-rc6   have none.")
    assert row.pattern().search("up to v0.24.1-rc6 have")
    assert not row.pattern().search("up to v0.24.1-rc6 has")
