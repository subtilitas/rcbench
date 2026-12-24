"""check_web_texts.py: each text of a web page stands in both languages.

SPDX-License-Identifier: MIT
"""

import subprocess

import pytest

import check_web_texts as cw

INDEX = """<!doctype html><html lang="en"><head><meta charset="utf-8">
<title>Tool</title></head><body><h1 title="Open it">Tool</h1>
<button lang="de">DE</button><br><p id="x"></p>
<noscript><p lang="en">Needs JavaScript.</p></noscript>
<script>const a = 'No text';</script></body></html>
"""
SOURCE = """\
const S = { title: ['Tool', 'Werkzeug'], open: ['Open it', 'Öffne es'] };
const l = lang === 'de' ? 'de-DE' : 'en-GB';
const f = lang === 'de' ? 'de/' : '';
const m = `<b>${t('title')}</b><i class="Big one">2</i>`;
"""


@pytest.fixture
def tree(tmp_path):
    """A page with every text in both languages."""
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    (tmp_path / "viewer" / "src").mkdir(parents=True)
    (tmp_path / "viewer" / "index.html").write_text(INDEX, encoding="utf-8")
    (tmp_path / "viewer" / "src" / "a.ts").write_text(SOURCE,
                                                      encoding="utf-8")
    return tmp_path


def test_pairs_locales_folders_and_script_pass(tree):
    """The page as written has no finding."""
    assert cw.check(tree) == []


@pytest.mark.parametrize("file, old, new, said", [
    ("index.html", ">Tool</h1>", ">Files</h1>", "index.html:2: 'Files'"),
    ("index.html", 'title="Open it"', 'title="Close"', "index.html:2: 'Clos"),
    ("src/a.ts", "'de/' : ''", "'Der Ordner' : 'It'",
     "a.ts:3: 'Der Ordner' is chosen"),
    ("src/a.ts", "'de-DE'", "`Nr. ${n}`", "a.ts:2: 'Nr. ${n}' is chosen"),
    ("src/a.ts", "${t('title')}</b>", "Files</b>", "a.ts:4: 'Files' is in"),
    ("src/a.ts", 'class="Big one"', 'title="Big one"', "a.ts:4: 'Big one'"),
])
def test_a_text_in_one_language_is_found(tree, file, old, new, said):
    """In the markup, in a template, and chosen in the code."""
    path = tree / "viewer" / file
    src = path.read_text(encoding="utf-8")
    assert old in src
    path.write_text(src.replace(old, new, 1), encoding="utf-8")
    found = cw.check(tree)
    assert len(found) == 1 and said in found[0]


def test_the_tree_has_every_text_in_both_languages():
    """The four pages as they are."""
    assert cw.check() == []
