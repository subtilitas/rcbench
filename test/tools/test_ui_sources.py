"""ui_sources.py takes the panel's screens from shared/ui/CMakeLists.txt.

A new file there reaches render_ui.py and frame_cost.py without an entry of
its own.

SPDX-License-Identifier: MIT
"""

import pathlib

import module_sources
import pytest
import ui_sources

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
# The modules the renderers compile whole.
WHOLE = ("shared/ui", "shared/plane", "shared/settings", "shared/esc",
         "shared/servo", "shared/files", "shared/label", "shared/node_link")


def test_a_new_file_in_a_subfolder_is_compiled(monkeypatch):
    """One entry in the CMakeLists.txt is enough."""
    monkeypatch.setattr(
        module_sources, "sources",
        lambda module: [f"{module}/a.c", f"{module}/plane/new.c",
                        "shared/node_link/rio_prog.c"])
    assert ui_sources._module("shared/ui") == ["shared/ui/a.c",
                                               "shared/ui/plane/new.c"]


@pytest.mark.parametrize("module", WHOLE)
def test_every_file_of_a_whole_module_is_listed_or_excluded(module):
    """Every file of a whole module is listed or excluded."""
    built = module_sources.sources(module)
    assert len(built) > 4
    assert [p for p in built if p not in ui_sources.SOURCES
            and p not in ui_sources.EXCLUDED] == []


def test_an_exclusion_names_a_built_file_the_list_leaves_out():
    """An exclusion names a built file the list leaves out."""
    built = [p for module in WHOLE for p in module_sources.sources(module)]
    for path, why in ui_sources.EXCLUDED.items():
        assert path in built, f"{path} is excluded but not built"
        assert path not in ui_sources.SOURCES, f"{path} is in both"
        assert why.strip(), f"{path} has no reason"


def test_every_source_exists_once():
    """Every source exists once."""
    assert len(set(ui_sources.SOURCES)) == len(ui_sources.SOURCES)
    for path in ui_sources.SOURCES:
        assert (REPO / path).is_file(), path
    for path in ui_sources.INCLUDES:
        assert (REPO / path).is_dir(), path
