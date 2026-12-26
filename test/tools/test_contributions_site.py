"""contributions_site.py: the checks of the list, the page, its files.

SPDX-License-Identifier: MIT
"""

import copy
import json
import re

import pytest

import contributions_site as cs

MODELS = json.loads((cs.SOURCE / "models.json").read_text(
    encoding="utf-8"))["models"]


@pytest.fixture
def model():
    """A copy of the first model of the list."""
    return copy.deepcopy(MODELS[0])


def test_the_list_passes():
    """models.json has no problem."""
    assert cs.check(MODELS) == []


def test_a_missing_language_fails(model):
    """A text in one language only is named with its place."""
    del model["changes"][0]["de"]
    model["pictures"][1]["text"]["en"] = ""
    assert [line.split(": ", 1)[1] for line in cs.check([model])] == [
        "pictures[1].text has no text in en", "changes[0] has no text in de"]


@pytest.mark.parametrize("change, message", [
    (lambda m: m.pop("by"), "by is missing"),
    (lambda m: m["license"].pop("name"), "license.name is missing"),
    (lambda m: m.pop("original"), "original is missing"),
    (lambda m: m["original"].pop("author"), "original.author is missing"),
    (lambda m: m.pop("changes"), "lists its changes"),
    (lambda m: m["files"].append("hardware/none.step"), "no file"),
    (lambda m: m["files"].append("README.md"), "not a model file"),
    (lambda m: m["files"].append(m["files"][0]), "file name taken"),
    (lambda m: m.pop("pictures"), "a file and a picture"),
    (lambda m: m["pictures"][0].update(path="README.md"), "not a PNG"),
    (lambda m: m["summary"].update(en="[x](http://a.b)"), "not allowed"),
])
def test_a_gap_in_an_entry_fails(model, change, message):
    """What the credit, the licence and the downloads need is there."""
    change(model)
    assert any(message in line for line in cs.check([model]))


def test_two_models_with_one_id_fail(model):
    """An id is an anchor of the page and stands once."""
    assert any("id missing, taken" in line for line in cs.check([model] * 2))


def test_an_adaptation_names_the_original_and_its_author():
    """The credit line links the original and the licence."""
    en = cs.render_model(MODELS[0], "en")
    assert re.search(r"Adapted by dschmibee from <a [^>]*>rcbench_case</a> "
                     r"by Julian Wingert, <a [^>]*>CC BY-NC-SA 4.0</a>", en)
    de = cs.render_model(MODELS[0], "de")
    assert re.search(r"Bearbeitung von dschmibee nach <a [^>]*>rcbench_case"
                     r"</a> von Julian Wingert, <a [^>]*>CC BY-NC-SA", de)


def test_an_own_work_has_no_original(model):
    """A model without an original names its author alone."""
    model["original"] = None
    del model["changes"]
    assert cs.check([model]) == []
    page = cs.render_model(model, "en")
    assert "<p>By dschmibee, <a" in page
    assert "Adapted" not in page and "original</h3>" not in page


def test_a_text_is_escaped():
    """Markup in a text does not reach the page."""
    assert cs.rich("<b> & [a<](https://x.y/?a=1&b=2)") == (
        '&lt;b&gt; &amp; <a href="https://x.y/?a=1&amp;b=2" '
        'rel="noopener noreferrer">a&lt;</a>')


def test_the_page_is_whole_and_loads_nothing_from_elsewhere(tmp_path):
    """Every local target exists; no script and no foreign source."""
    out = tmp_path / "site"
    cs.write(out, MODELS)
    cs.write(out, MODELS)
    for page in (out / "index.html", out / "de" / "index.html"):
        text = page.read_text(encoding="utf-8")
        assert "<script" not in text
        for target in re.findall(r'src="([^"]+)"', text) + re.findall(
                r'<link rel="stylesheet" href="([^"]+)"', text):
            assert (page.parent / target).is_file(), target
        # The links to the other pages of the site are not in this build.
        own = re.sub(r'<details class="sites">.*?</details>', "", text,
                     flags=re.S)
        assert own != text
        for target in re.findall(r'<a [^>]*href="([^"]+)"', own):
            if target.startswith("https://"):
                continue
            path = (page.parent / target).resolve()
            assert path.is_file() or path in (
                tmp_path, tmp_path / "index.html"), target
    assert "url(" not in (out / "style.css").read_text(encoding="utf-8")


def test_a_folder_of_something_else_is_not_emptied(tmp_path):
    """The build refuses a folder it did not write."""
    (tmp_path / "x").write_text("x", encoding="utf-8")
    with pytest.raises(SystemExit):
        cs.write(tmp_path, MODELS)
    assert (tmp_path / "x").exists()
