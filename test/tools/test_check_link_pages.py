"""check_link_pages.py: a source includes the headers of the pages it uses.

Each rule has a small tree that keeps it and a change that breaks it.

SPDX-License-Identifier: MIT
"""

import re

import pytest

import check_link_pages as cl

F = cl.FOLDER


def header(guard, body):
    """A header with an include guard."""
    return f"#ifndef {guard}\n#define {guard}\n\n{body}\n#endif\n"


TREE = {
    F + "link_page_ids.h": header("IDS_H", "typedef enum {\n"
                                  "    LINK_PAGE_A = 1, /**< LINK_A_X */\n"
                                  "    LINK_PAGE_B = 2,\n"
                                  "} link_page_id_t;\n"),
    F + "link_version.h": header("VERSION_H",
                                 "#define LINK_PROTOCOL_MINOR 3u\n"),
    F + "link_pages_a.h": header(
        "A_H", "#define LINK_MINOR_A 1u\nenum {\n    LINK_A_X = 0,\n"
        "    LINK_A_COUNT\n};\nstatic inline unsigned link_a_of(unsigned x)\n"
        "{\n    return x;\n}\n"),
    F + "link_pages_b.h": header(
        "B_H", '#include "link_pages_a.h"\n\n'
        "/** @brief Next to LINK_PAGE_B. */\n"
        "#define LINK_B_Y(n) \\\n    (LINK_A_COUNT + (n))\n"),
    "shared/x/x.c": '#include "x.h"\n\n#include "abc.h"\n'
                    '#include "link_pages_a.h"\n#include "xyz.h"\n\n'
                    "/* LINK_B_Y */\nint f(void) { g(\"LINK_PAGE_A\"); "
                    "return LINK_A_X; }\n",
    "shared/x/x.h": header("X_H", "int f(void);\n"),
}


def problems(change=None):
    """The problems of TREE with some files changed; None takes one out."""
    tree = {**TREE, **(change or {})}
    return cl.check({p: t for p, t in tree.items() if t is not None})


def edit(path, old, new):
    """One file of TREE with one text exchanged."""
    assert TREE[path].count(old) == 1
    return {path: TREE[path].replace(old, new)}


def test_a_tree_that_keeps_the_rules():
    """Comments, strings and macro bodies are read for what they are."""
    assert problems() == []


@pytest.mark.parametrize("used, home", [
    ("LINK_PAGE_B", "link_page_ids.h"),
    ("LINK_PROTOCOL_MINOR", "link_version.h"),
    ("LINK_B_Y(1)", "link_pages_b.h"),
    ("(link_page_id_t)0", "link_page_ids.h"),
])
def test_a_name_without_its_header(used, home):
    """A name that arrives through another header is no include."""
    got = problems(edit("shared/x/x.c", "LINK_A_X;", f"LINK_A_X + {used};"))
    assert len(got) == 1
    assert "shared/x/x.c: uses " in got[0] and home in got[0]


@pytest.mark.parametrize("name", ["LINK_A_COUNT", "LINK_MINOR_A",
                                  "link_a_of(1)"])
def test_each_kind_of_name_is_known(name):
    """An enumerator, a macro and an inline function."""
    got = problems({"shared/x/x.h": header("X_H", f"int v[{name}];\n")})
    assert len(got) == 1 and "link_pages_a.h" in got[0]


def test_the_own_header_brings_its_pages():
    """x.c need not repeat what x.h includes; another header counts not."""
    change = {"shared/x/x.h": header("X_H", '#include "link_pages_a.h"\n'
                                     "int v[LINK_A_COUNT];\n"),
              **edit("shared/x/x.c", '#include "link_pages_a.h"\n', "")}
    assert problems(change) == []
    # A file of the same name in another module is not its header.
    far = {"shared/y/x.h": header("Y_H", "")}
    assert problems({**change, **far}) == []
    got = problems({**far, **edit("shared/x/x.c",
                                  '#include "link_pages_a.h"\n', "")})
    assert len(got) == 1 and "uses LINK_A_X" in got[0]
    got = problems({**change, **edit(
        "shared/x/x.c", '#include "x.h"\n\n#include "abc.h"\n'
        '#include "link_pages_a.h"\n', '#include "abc.h"\n')})
    assert len(got) == 1 and "uses LINK_A_X" in got[0]


def test_an_include_without_use():
    """A header no name comes from rebuilds the file for nothing."""
    got = problems(edit("shared/x/x.c", '#include "xyz.h"',
                        '#include "link_version.h"\n#include "xyz.h"'))
    assert got == ["shared/x/x.c:5: includes link_version.h and uses no name "
                   "of it"]


def test_a_page_header_that_includes_another_without_need():
    """The page headers keep the same rule among themselves."""
    path = F + "link_pages_b.h"
    got = problems(edit(path, "LINK_A_COUNT", "4"))
    assert got == [f"{path}:4: includes link_pages_a.h and uses no name of "
                   "it"]


def test_the_header_of_every_page_stays_away():
    """Neither the header nor an include of it comes back."""
    every = "".join(f'#include "{h}"\n' for h in
                    ("link_pages_a.h", "link_pages_b.h"))
    got = problems({F + cl.ALL_PAGES: header("ALL_H", every)})
    assert any(p.startswith(F + cl.ALL_PAGES + ": ") for p in got)
    got = problems({"shared/x/x.h":
                    header("X_H", f'#include "{cl.ALL_PAGES}"\n')})
    assert got == [f"shared/x/x.h:4: includes {cl.ALL_PAGES} and uses no "
                   "name of it"]


def test_a_name_has_one_home():
    """Two headers with one name leave open which one a file needs."""
    got = problems(edit(F + "link_version.h", "LINK_PROTOCOL_MINOR 3u",
                        "LINK_A_X 0u"))
    assert any("LINK_A_X is defined in link_pages_a.h as well" in p
               for p in got)


def test_a_header_has_a_limit():
    """A header of too many code lines carries more than its page."""
    more = "".join(f"#define LINK_V_{n} {n}u\n" for n in range(cl.LIMIT))
    path = F + "link_version.h"
    got = problems({path: header("VERSION_H", more)})
    assert len(got) == 1 and f"{path}: " in got[0] and "at most" in got[0]


def fixed(path, text):
    """The file with its include lines corrected, and what is left wrong."""
    owner, _ = cl.owners({p[len(F):]: t for p, t in TREE.items()
                          if p.startswith(F)})
    new = cl.corrected(path, text, owner)
    assert problems({path: new}) == []
    assert cl.corrected(path, new, owner) == new
    return re.findall(r'^#include.*|^$', new, re.M)


def test_write_replaces_the_header_of_every_page():
    """A branch made with one header comes along, in the order of the block."""
    assert fixed("shared/x/x.c", '#include "x.h"\n\n#include "abc.h"\n'
                 '#include "link_can.h"\n#include "link_pages.h"\n'
                 '#include "link_pages_b.h"\n#include "xyz.h"\n'
                 "int v = LINK_PAGE_A + LINK_A_X;\n") == [
        '#include "x.h"', "", '#include "abc.h"', '#include "link_can.h"',
        '#include "link_page_ids.h"', '#include "link_pages_a.h"',
        '#include "xyz.h"', ""]


@pytest.mark.parametrize("head, want", [
    ('#include "x.h"\n', ['#include "x.h"', "", '#include "link_pages_a.h"']),
    ("#include <stdio.h>\n", ["#include <stdio.h>", "",
                              '#include "link_pages_a.h"']),
    ('#include "b.h"\n#include "m.h"\n#if FOO\n#include "c.h"\n#endif\n',
     ['#include "b.h"', '#include "link_pages_a.h"', '#include "m.h"',
      '#include "c.h"']),
    ('#include "z.h"\n#include "b.h"\n',
     ['#include "z.h"', '#include "b.h"', '#include "link_pages_a.h"']),
])
def test_write_finds_the_place(head, want):
    """The file's own header stays first, and no condition holds the line."""
    assert fixed("shared/x/x.c", head + "int v = LINK_A_X;\n") == [*want, ""]


def test_write_in_a_header_without_an_include():
    """The line goes behind the include guard."""
    new = fixed("shared/x/x.h", header("X_H", "extern int v[LINK_A_COUNT];\n"))
    assert new[:2] == ["", '#include "link_pages_a.h"']


def test_the_tree():
    """This repository keeps the rules."""
    assert cl.main(["--check"]) == 0
