# SPDX-License-Identifier: MIT
"""The control task reads no setting from the model (firmware/panel).

The settings model is the render loop's, and its values are plain floats.  The
control task goes by the set panel_control_settings.c publishes.  This reads
the C sources: from ROOTS on, every function another one names is
taken as reached, a call or a callback alike, and none of them may name a
settings_get*().
"""

import re
from functools import cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MAIN = ROOT / "firmware" / "panel" / "main"
SOURCES = (MAIN, ROOT / "firmware" / "panel" / "components", ROOT / "shared",
           ROOT / "protocols")

# The list of the programmers' families.
PROG_HOLD = ROOT / "shared" / "ui" / "include" / "supply" / "prog_hold.h"

# The model's readers of a value or a string.
READERS = re.compile(r"settings_(?:get\w*|text|value_text\w*|stored\w*)$")

# The task, and the callbacks app_main hands to a link it serves.
ROOTS = ("control_task", "k_servo_ctx")

# A variable declared: a type or its star, the name, then its end.
_LOCAL = re.compile(r"\b(?!(?:return|else|case|goto)\b)[A-Za-z_]\w*[\s*]+"
                    r"([A-Za-z_]\w*)\s*[=;\[]")
_KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "do", "else"}


def _strip(text: str) -> str:
    """The code without comments, strings and preprocessor conditions."""
    text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)
    text = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\\n])+'", "0", text)
    return re.sub(r"^[ \t]*#[ \t]*(?!define)(?:\\\n|[^\n])*", "", text,
                  flags=re.M)


@cache
def _families() -> list[str]:
    """The names PROG_FAMILIES() pastes into the programmers' functions."""
    code = _strip(PROG_HOLD.read_text(encoding="utf-8"))
    m = re.search(r"#define PROG_FAMILIES\(X\)((?:\\\n|[^\n])*)", code)
    return re.findall(r"X\((\w+)", m[1])


def _blocks(code: str) -> list[tuple[str, str, bool]]:
    """The (name, body, static) of each function and initialised table."""
    out, depth, start, head = [], 0, 0, 0
    for m in re.finditer(r"[{};]", code):
        c = m[0]
        if c == "{":
            if depth == 0:
                start = m.start()
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                before = code[head:start]
                fn = re.search(r"(\w+)\s*\((?:[^()]|\([^()]*\))*\)\s*$",
                               before)
                table = re.search(r"(\w+)\s*(?:\[[^\]]*\]\s*)*=\s*$", before)
                found = fn or table
                if found and found[1] not in _KEYWORDS:
                    # A parameter reads as a variable of the body.
                    params = re.findall(r"(\w+)\s*(?:\[[^\]]*\]\s*)*(?=[,)])",
                                        fn[0]) if fn else []
                    out.append((found[1],
                                "".join(f"int {v}; " for v in params)
                                + code[start:m.end()],
                                bool(re.search(r"\bstatic\b", before))))
                if not table:
                    head = m.end()
        elif depth == 0:
            head = m.end()
    return out


@cache
def _graph() -> tuple[dict, dict]:
    """(name -> its definitions, macro -> the names it stands for).

    A definition is (file, its body, static).
    """
    families = _families()
    defs: dict[str, list] = {}
    macros: dict[str, set] = {}
    for top in SOURCES:
        for p in sorted(top.rglob("*.[ch]")):
            if "managed_components" in p.parts:
                continue
            code = _strip(p.read_text(encoding="utf-8", errors="replace"))
            for m in re.finditer(r"#[ \t]*define[ \t]+(\w+)((?:\\\n|[^\n])*)",
                                 code):
                macros.setdefault(m[1], set()).update(
                    _names(m[2], families))
            code = re.sub(r"#[ \t]*define(?:\\\n|[^\n])*", "", code)
            for name, body, own in _blocks(code):
                defs.setdefault(name, []).append(
                    (p.relative_to(ROOT).as_posix(), body, own))
    return defs, macros


def _with_pastes(path: Path, body: str) -> str:
    """The body with the macros it defines for the programmers' functions."""
    if "PROG_FAMILIES" not in body:
        return body
    text = _strip(path.read_text(encoding="utf-8"))
    used = re.findall(r"PROG_FAMILIES\((\w+)\)", body)
    return body + " ".join(
        m[0] for u in used
        for m in re.finditer(rf"#define {u}\((?:\\\n|[^\n])*", text))


def _names(text: str, families: list[str]) -> set[str]:
    """The names in a text, name##_x as one for each programmer.

    A structure's members are none, nor is a variable the text declares.
    """
    own = set(_LOCAL.findall(text)) - set(re.findall(r"\b(\w+)\s*\(", text))
    pasted = {f + m for m in re.findall(r"\bname##(\w+)", text)
              for f in families}
    return (pasted | set(
        re.findall(r"(?<![\w.])(?<!->)[A-Za-z_]\w*", text))) - own


@cache
def _body(at: tuple[str, str]) -> frozenset:
    """The names a definition holds."""
    body = next(b for f, b, _ in _graph()[0][at[0]] if f == at[1])
    return frozenset(_names(_with_pastes(ROOT / at[1], body), _families()))


def _reached(roots: tuple[str, ...]) -> dict[tuple[str, str], tuple | None]:
    """Each definition the roots reach, with the one that named it first."""
    defs, macros = _graph()
    assert [len(defs[r]) for r in roots] == [1] * len(roots)
    work = [(r, defs[r][0][0]) for r in roots]
    seen: dict[tuple[str, str], tuple | None] = dict.fromkeys(work)
    while work:
        at = work.pop()
        names = set(_body(at))
        todo = list(names)
        while todo:
            more = macros.get(todo.pop(), set()) - names
            names |= more
            todo += more
        for n in names:
            if n == at[0]:
                continue
            # The file's own function of that name, else the global one.
            found = defs.get(n, ())
            for f in [f for f, _, _ in found if f == at[1]] \
                    or [f for f, _, own in found if not own]:
                if (n, f) not in seen:
                    seen[(n, f)] = at
                    work.append((n, f))
    return seen


def _chain(seen: dict, at: tuple) -> str:
    """How a root reaches a function, for the failure's text."""
    names = []
    while at is not None:
        names.append(at[0])
        at = seen[at]
    return " < ".join(names)


def test_the_control_task_reads_no_setting_from_the_model():
    """No function control_task() reaches names a settings_get*()."""
    defs, _ = _graph()
    seen = _reached(ROOTS)
    names = {n for n, _ in seen}
    # The scan sees the whole task: a call, a pasted name, a table's callback.
    assert {"control_pump", "service_arming", "kst_commands", "yge_pass",
            "servo_ctx_disarm", "sense_link_alerts", "sbus_pass",
            "panel_node_motor_arm", "far_end_refused_here"} <= names
    bad = _reads(seen)
    assert not bad, "\n".join(bad)


def test_no_other_task_reads_the_model():
    """The tasks beside app_main and the control task go by copies too."""
    made = re.compile(r"xTaskCreate\w*\(\s*(\w+)|nimble_port_freertos_init"
                      r"\(\s*(\w+)")
    entries = {a or b for p in MAIN.glob("*.c")
               for a, b in made.findall(_strip(p.read_text("utf-8")))}
    assert {"control_task", "blec_task", "rio_task", "log_task",
            "ble_host_task"} <= entries
    bad = _reads(_reached(tuple(sorted(entries))))
    assert not bad, "\n".join(bad)


def _reads(seen: dict) -> list[str]:
    """Each reader of the model among the reached functions."""
    bad = []
    for name, file in sorted(seen):
        body = _body((name, file))
        read = sorted(n for n in body if READERS.match(n))
        if read and not file.startswith("shared/settings/"):
            bad.append(f"{file}: {', '.join(read)} in "
                       f"{_chain(seen, (name, file))}")
    return bad


def _function(name: str, file: str) -> str:
    """The body of a panel function, without comments."""
    code = _strip((MAIN / file).read_text(encoding="utf-8"))
    return next(b for n, b, _ in _blocks(code) if n == name)


def test_the_settings_are_published_before_the_control_task():
    """app_main publishes the set after the load and before the task."""
    main = _function("app_main", "main.c")
    assert main.index("bring_up();") \
        < main.index("control_settings_publish();") \
        < main.index("xTaskCreatePinnedToCore(control_task")


def test_the_settings_are_published_before_every_order():
    """An order is never younger than the target it is judged by."""
    flush = _function("flush_screen_commands", "panel_render.c")
    first = flush.index("control_settings_publish();")
    for sends in ("send_cmd(", "panel_snode_route(", "panel_srv_run_go("):
        assert first < flush.index(sends), sends
    frame = _strip((MAIN / "panel_frame.c").read_text(encoding="utf-8"))
    code = re.sub(r"\s+", " ", re.sub(r"#.*", "", frame))
    assert re.search(r"control_settings_publish\(\); prog_asked_frame\(\); "
                     r"PROG_FAMILIES\(PROG_UI\)", code)


def test_the_control_task_takes_the_settings_once_a_pass():
    """At the top of a pass, and once before the first."""
    task = _function("control_task", "panel_control.c")
    takes = [m.start() for m in re.finditer(r"control_settings_take\(\);",
                                            task)]
    assert len(takes) == 2
    assert takes[0] < task.index("control_setup(") < task.index("for (;;)") \
        < takes[1] < task.index("control_pump();")
    users = [p.name for p in MAIN.glob("*.c")
             if re.search(r"^\s+control_settings_take\(\);",
                          p.read_text(encoding="utf-8"), re.M)]
    assert users == ["panel_control.c"]
