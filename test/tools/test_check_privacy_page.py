"""Tests of tools/check_privacy_page.py.

SPDX-License-Identifier: MIT
"""

import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))

import check_privacy_page as tool  # noqa: E402

PAGE = tool.PAGE.read_text(encoding="utf-8")


def test_the_page_passes():
    """The published page has no problem."""
    assert tool.check(PAGE) == []


def test_a_placeholder_token_fails():
    """A bracketed token left in the text fails."""
    for token in ("[EMAIL]", "[BUSINESS NAME]", "[POSTCODE CITY]"):
        bad = tool.check(PAGE.replace("Pinneberg", token, 1))
        assert any("placeholder left" in line for line in bad)


def test_an_external_link_fails():
    """A link to another site fails; so does another mailto."""
    for target in ("https://example.com/", "mailto:a@b.de"):
        bad = tool.check(PAGE.replace("</body>",
                                      f'<a href="{target}">x</a></body>'))
        assert any("link target" in line for line in bad)


def test_a_script_font_or_image_fails():
    """Active or fetched content fails."""
    for extra in ("<script>1</script>",
                  '<link rel="stylesheet" href="a.css">',
                  '<img src="a.png">',
                  "<style>@import 'a.css';</style>",
                  '<p onclick="f()">x</p>'):
        assert tool.check(PAGE.replace("</body>", extra + "</body>"))


def test_a_missing_language_fails():
    """A page without the German section fails."""
    bad = tool.check(PAGE.replace('id="de" lang="de"', ""))
    assert any("de" in line for line in bad)


def test_the_anthropic_links_pass():
    """The two Anthropic documents the policy names are allowed links."""
    for target in ("https://www.anthropic.com/legal/privacy",
                   "https://www.anthropic.com/legal/data-processing-addendum"):
        assert target in PAGE
        assert tool.check(PAGE.replace(
            "</body>", f'<a href="{target}">x</a></body>')) == []
