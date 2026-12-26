"""The panel's programmer list: a family without a hook does not build.

shared/ui/include/supply/prog_hold.h names the panel's programmer families once,
PROG_FAMILIES(), and the panel runs its questions, its passes and its set-up
over that list.  This suite adds a fifth family to a copy of the header and
compiles every use of the list, as it stands in the sources, against
declarations of the hooks: with all of them it compiles, and with any one
left out the compiler names it.  It also holds the functions that still name
three families or more to the ones listed here, each with its reason, on the
panel and on the IOmcu.

SPDX-License-Identifier: MIT
"""

import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
HEADER = ROOT / "shared" / "ui" / "include" / "supply" / "prog_hold.h"
WIRE_SET = ROOT / "shared" / "outputs" / "include" / "wire_set.h"
MAIN = ROOT / "firmware" / "panel" / "main"
UI = ROOT / "shared" / "ui"
CC = shutil.which("gcc") or shutil.which("clang")

FAMILIES = {"kst": "kst_panel", "hitec": "hitec_panel",
            "esc": "esc_wire_panel", "yge": "yge_panel"}
LAST = "    X(yge,   YGE,   yge_panel,      PROG_KIND_ESC,   " \
       "PROG_LINK_WAIT_ESC)\n"

# {n}: the family, {N}: in capitals, {p}: its page's prefix.
HOOKS = {
    "{n}_link_init": "void {n}_link_init({n}_link_t *l);",
    "{n}_link_came_up": "void {n}_link_came_up({n}_link_t *l, unsigned m);",
    "{n}_link_lost": "void {n}_link_lost({n}_link_t *l);",
    "{n}_prog_gate_init": "void {n}_prog_gate_init({n}_gate_t *g);",
    "{n}_taken": "bool {n}_taken(void);",
    "{n}_taken_port": "int {n}_taken_port(void);",
    "{n}_faults": "unsigned {n}_faults(void);",
    "{n}_commands": "void {n}_commands(void);",
    "{n}_pass": "void {n}_pass(bool up);",
    "{n}_publish": "void {n}_publish({n}_feed_t *f);",
    "{n}_card_serve": "void {n}_card_serve(void);",
    "{n}_card_busy": "bool {n}_card_busy(void);",
    "{n}_ui_service": "void {n}_ui_service(void);",
    "{p}_gate": "void {p}_gate({n}_gate_t *g);",
    "{p}_holds_port": "bool {p}_holds_port(void);",
    "{p}_idle": "bool {p}_idle(void);",
}

# Functions that name three families or more by hand, and why each may.
BY_HAND = {
    "iomcu/src/main.c main": "each port's own hardware hooks at the start",
    "panel_rio_prog.c command": "a message's kind picks its own union member",
    "prog_node.c prog_node_off_pressed": "each session has its own port",
    "link_gate.c link_gate_drive": "the drive pages by their numbers",
    "srv_accept.c srv_accept_need": "screens, each with its own condition",
    "srvn_bus_draw.c wire_tag": "a bus's name",
    "srvn_bus_draw.c draw_foot": "a foot button a page",
    "srvn_bus_tab.c read_why": "the pages the node's port reader opens",
    "srvn_bus_tab.c open_prog": "the page a found device opens",
    "srvn_bus_tab.c sn_bus_in": "the pages the node's port reader opens",
}


def named(text: str, last: str, name: str) -> str:
    """The template filled in for one family."""
    return text.format(n=name, N=name.upper(), p=last)


def uses() -> list[tuple[str, str]]:
    """Each use of the list: (file name, from its #define to its use)."""
    found = []
    for path in sorted(MAIN.rglob("*.c")) + sorted(UI.rglob("*.c")):
        text = path.read_text(encoding="utf-8")
        for m in re.finditer(
                r"^#define (\w+)\(name, NAME, panel, kind, wait\)"
                r"(?:.*\\\n)*.*\n(?:.*\n)*?.*PROG_FAMILIES\(\1\).*\n(?:[^#].*\n)*?"
                r"#undef \1\n", text, re.MULTILINE):
            found.append((path.name, m[0]))
    return found


def as_function(i: int, use: str) -> str:
    """One use inside a function of its own."""
    kind = "unsigned" if "return " in use else "void"
    return f"{kind} use_{i}(void);\n{kind} use_{i}(void)\n{{\n{use}}}\n"


def compile_with(tmp: Path, families: dict[str, str],
                 left_out: str | None = None) -> str:
    """Compile every use; the compiler's messages, "" when all built."""
    header = HEADER.read_text(encoding="utf-8")
    assert LAST in header
    if "agf" in families:
        header = header.replace(
            LAST, LAST.rstrip("\n") + " \\\n"
            "    X(agf, AGF, agf_panel, PROG_KIND_SERVO, "
            "PROG_LINK_WAIT_AGF)\n")
    (tmp / "prog_hold.h").write_text(header, encoding="utf-8")
    decls, feeds = [], []
    for name, page in families.items():
        decls.append(named(
            "typedef struct {{ int x; }} {n}_link_t, {n}_gate_t, {n}_feed_t,"
            " {n}_prog_cmd_t;\nextern {n}_link_t s_{n}_link;\n"
            "extern {n}_gate_t s_{n}_gate;\nextern void *s_{n}_q;\n"
            "enum {{ {N}_Q_LEN = 4 }};", page, name))
        feeds.append(f"{name}_feed_t {name};")
        decls += [named(text, page, name) for hook, text in HOOKS.items()
                  if named(hook, page, name) != left_out]
    source = tmp / "use.c"
    source.write_text(
        '#include "prog_hold.h"\n#include <stddef.h>\n' + "\n".join(decls)
        + "\nenum { PROG_LINK_WAIT_NONE, PROG_LINK_WAIT_KST,\n"
          "       PROG_LINK_WAIT_HITEC, PROG_LINK_WAIT_ESC,\n"
          "       PROG_LINK_WAIT_AGF, LINK_ID_PROTOCOL_MINOR = 1 };\n"
          "void *xQueueCreate(unsigned n, unsigned size);\n"
          "unsigned panel_rio_prog_errors(void);\n"
          "bool panel_rio_prog_held(void);\n"
          "void prog_link_hold_by(int *l, int who);\n"
          "extern int s_prog_link;\n"
          "static struct { " + " ".join(feeds) + " } s_snap;\n"
          "static struct { unsigned regs[2]; } the_reply;\n"
          "#define reply (&the_reply)\n"
          "static bool out_link;\nstatic bool any;\n"
          "static prog_hold_t held[PROG_HOLD_COUNT];\n"
          "static const prog_hold_t *h = held;\n"
        + "".join(as_function(i, body)
                  for i, (_, body) in enumerate(uses())), encoding="utf-8")
    run = subprocess.run(
        [CC, "-std=c11", "-fsyntax-only",
         "-Werror=implicit-function-declaration", f"-I{tmp}", str(source)],
        capture_output=True, text=True, check=False)
    return "" if run.returncode == 0 else run.stderr


def test_the_list_is_used_wherever_it_is_named():
    """Every PROG_FAMILIES() in the sources is one of the uses compiled."""
    count = sum(
        len(re.findall(r"^(?!#define).*\bPROG_FAMILIES\(",
                       p.read_text(encoding="utf-8"), re.MULTILINE))
        for p in [*MAIN.rglob("*.c"), *UI.rglob("*.c")])
    assert count == len(uses())


def test_every_hook_is_asked_for():
    """The hooks declared here are the ones the sources ask for."""
    text = "".join(body for _, body in uses())
    asked = {f"{{{'n' if a == 'name' else 'p'}}}_{b}"
             for a, b in re.findall(r"\b(name|panel)##_(\w+)\(", text)}
    assert asked == set(HOOKS)


@pytest.mark.skipif(CC is None, reason="no C compiler")
def test_the_list_as_it_stands_compiles(tmp_path):
    """The four families, each with every hook."""
    assert compile_with(tmp_path, FAMILIES) == ""


@pytest.mark.skipif(CC is None, reason="no C compiler")
def test_a_new_family_with_every_hook_compiles(tmp_path):
    """A fifth family needs no line but its entry and its hooks."""
    assert compile_with(tmp_path, {**FAMILIES, "agf": "agf_panel"}) == ""


@pytest.mark.skipif(CC is None, reason="no C compiler")
@pytest.mark.parametrize("hook", sorted(HOOKS))
def test_a_new_family_without_a_hook_does_not_compile(tmp_path, hook):
    """The compiler names the hook left out."""
    name = named(hook, "agf_panel", "agf")
    out = compile_with(tmp_path, {**FAMILIES, "agf": "agf_panel"}, name)
    assert re.search(rf"\b{name}\b", out)


def lines_of(path: Path, macro: str) -> dict[str, str]:
    """The families of a list and whether each programs a servo or an ESC."""
    text = path.read_text(encoding="utf-8")
    body = re.search(rf"^#define {macro}\(X\)(?:.*\\\n)+.*\n", text,
                     re.MULTILINE)[0]
    rows = re.findall(r"X\((\w+),\s*(\w+),(.*)\)", body)
    assert all(name.upper() == upper for name, upper, _ in rows)
    return {name: "ESC" if "_ESC" in rest.split("_LINK_")[0] else "SERVO"
            for name, _, rest in rows}


def test_both_lists_name_the_same_families_in_one_order():
    """A family of the panel is one of the IOmcu, and of the same kind."""
    panel = lines_of(HEADER, "PROG_FAMILIES")
    iomcu = lines_of(WIRE_SET, "WIRE_FAMILIES")
    assert list(panel.items()) == list(iomcu.items())
    assert panel == {"kst": "SERVO", "hitec": "SERVO", "esc": "ESC",
                     "yge": "ESC"}


# Hooks that do nothing, each with a comment in its body that says why.
EMPTY = {"kst_pass"}


def test_a_hook_that_does_nothing_says_why():
    """A hook left empty to make the list compile is not silent."""
    text = "\n".join(p.read_text(encoding="utf-8")
                     for p in [*MAIN.rglob("*.c"), *UI.rglob("*.c")])
    empty = set()
    for name, page in FAMILIES.items():
        for hook in HOOKS:
            full = named(hook, page, name)
            found = re.search(
                rf"^[a-z_][^\n]*\b{full}\([^;{{}}]*\)\n{{\n(.*?)^}}", text,
                re.MULTILINE | re.DOTALL)
            if found is None:
                continue        # a link module's or a model's (shared/bench)
            code = re.sub(r"/\*.*?\*/", "", found[1], flags=re.DOTALL)
            code = re.sub(r"\(void\)\w+;", "", code).strip()
            if re.fullmatch(r"(?:return (?:0u?|false|true|-1);)?", code):
                empty.add(full)
                assert re.search(r"/\*.{40,}?\*/", found[1], re.DOTALL), full
    assert empty == EMPTY


FAMILY_WORDS = {
    "kst": re.compile(r"kst", re.IGNORECASE),
    "hitec": re.compile(r"hitec|_ht_", re.IGNORECASE),
    "esc": re.compile(r"\besc_(?!stick|stop)|_esc\b|\besc\b|ESC_WIRE"),
    "yge": re.compile(r"yge|_YP_", re.IGNORECASE),
}


def functions_by_hand() -> set[str]:
    """The functions whose text names three families or more."""
    found = set()
    paths = [p for top in ("firmware/iomcu/src", "firmware/panel/main",
                           "shared")
             for p in sorted((ROOT / top).rglob("*.[ch]"))]
    for path in paths:
        text = re.sub(r"/\*.*?\*/",
                      lambda m: "\n" * m[0].count("\n"),
                      path.read_text(encoding="utf-8"), flags=re.DOTALL)
        lines = text.split("\n")
        at = 0
        while at < len(lines):
            if lines[at].rstrip() != "{":
                at += 1
                continue
            top = at - 1
            while top >= 0 and lines[top].strip() \
                    and not lines[top].rstrip().endswith(("}", ";")) \
                    and not lines[top].startswith("#"):
                top -= 1
            end = at + 1
            while end < len(lines) and not lines[end].startswith("}"):
                end += 1
            head = re.sub(r"__attribute__\(\([^)]*\)\)", "",
                          " ".join(lines[top + 1:at]))
            body = head + "\n".join(lines[at:end])
            name = re.search(r"(\w+)\s*\(", head)
            if name and sum(1 for w in FAMILY_WORDS.values()
                            if w.search(body)) >= 3:
                where = "iomcu/src/main.c" if name[1] == "main" else path.name
                found.add(f"{where} {name[1]}")
            at = end
    return found


def test_no_other_function_names_the_families_by_hand():
    """A new function that names three families is a question for the list."""
    assert functions_by_hand() == set(BY_HAND)
