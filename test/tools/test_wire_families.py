"""The IOmcu's family list: a family without one of its hooks does not build.

shared/outputs/include/wire_set.h names the programmer families once,
WIRE_FAMILIES(), and firmware/iomcu/src/iomcu_ports.c asks every family
through functions made from that list.  This suite adds a fifth family to a
copy of the header and compiles those functions, as they stand in
iomcu_ports.c, against declarations of its hooks: with all of them it
compiles, and with any one left out the compiler names it.

SPDX-License-Identifier: MIT
"""

import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
WIRE_SET = ROOT / "shared" / "outputs" / "include" / "wire_set.h"
PORTS_C = ROOT / "firmware" / "iomcu" / "src" / "iomcu_ports.c"
CC = shutil.which("gcc") or shutil.which("clang")

FAMILIES = ("kst", "hitec", "esc", "yge")
HOOKS = {
    "facts": "void {0}_port_facts(const {0}_port_t *p, uint32_t now, "
             "wire_facts_t *out);",
    "quiet_mask": "uint8_t {0}_port_quiet_mask(const {0}_port_t *p);",
    "bench_armed": "void {0}_port_bench_armed({0}_port_t *p, bool armed);",
    "other": "void {0}_port_other({0}_port_t *p, uint8_t mask);",
    "step": "void {0}_port_step({0}_port_t *p, bool safe, bool stop, "
            "uint32_t now);",
}


def expansions(text: str) -> list[str]:
    """Each use of the list in iomcu_ports.c, from its #define on."""
    return re.findall(
        r"^#define (?:\w+)\(name, NAME, kind\).*?^    WIRE_FAMILIES\(\w+\)\n",
        text, re.MULTILINE | re.DOTALL)


def compile_with(tmp: Path, families: tuple[str, ...],
                 left_out: tuple[str, str] | None = None) -> str:
    """Compile the list's uses; the compiler's messages, "" when it built.

    Args:
        tmp: A folder for the copies.
        families: The families with a state and hooks.
        left_out: A (family, hook) that is not declared.
    """
    header = WIRE_SET.read_text(encoding="utf-8")
    line = "    X(yge,   YGE,   WIRE_ESC_PORT)\n"
    assert line in header
    if "agf" in families:
        header = header.replace(
            line, line.rstrip("\n") + " \\\n    X(agf, AGF, WIRE_SERVO)\n")
    (tmp / "wire_set.h").write_text(header, encoding="utf-8")
    decls = []
    for name in families:
        decls.append(f"typedef struct {{ int x; }} {name}_port_t;\n"
                     f"extern {name}_port_t s_{name};")
        decls += [text.format(name) for hook, text in HOOKS.items()
                  if (name, hook) != left_out]
    body = "\n".join(
        f"void use_{i}(void)\n{{\n{text}}}\n"
        for i, text in enumerate(
            expansions(PORTS_C.read_text(encoding="utf-8"))))
    source = tmp / "use.c"
    source.write_text(
        '#include "wire_set.h"\n' + "\n".join(decls)
        + "\nstatic uint32_t s_now_ms, now;\n"
          "static bool armed, safe, stop, update;\nstatic uint8_t quiet;\n"
          "static wire_facts_t f[WIRE_COUNT];\n"
          "static wire_bench_t bench;\n" + body + "\n", encoding="utf-8")
    run = subprocess.run(
        [CC, "-std=c11", "-fsyntax-only",
         "-Werror=implicit-function-declaration", f"-I{tmp}", str(source)],
        capture_output=True, text=True, check=False)
    return "" if run.returncode == 0 else run.stderr


def test_iomcu_ports_c_asks_every_family_for_each_hook():
    """The list's uses in iomcu_ports.c ask for the four hooks and no other."""
    text = "".join(expansions(PORTS_C.read_text(encoding="utf-8")))
    assert set(re.findall(r"name##_port_(\w+)\(", text)) == set(HOOKS)


def test_no_other_line_of_iomcu_ports_c_names_a_familys_question():
    """The questions run over the list; none names a family by hand."""
    text = PORTS_C.read_text(encoding="utf-8")
    code = re.sub(r"/\*.*?\*/", "", text, flags=re.DOTALL)
    assert re.findall(
        r"\b(?:kst|hitec|esc|yge)_port_(?:quiet_mask|pin_mask|supply_hold"
        r"|writing|frame_out|bench_armed|other|step)\(", code) == []


@pytest.mark.skipif(CC is None, reason="no C compiler")
def test_the_list_as_it_stands_compiles(tmp_path):
    """The four families, each with every hook."""
    assert compile_with(tmp_path, FAMILIES) == ""


@pytest.mark.skipif(CC is None, reason="no C compiler")
def test_a_new_family_with_every_hook_compiles(tmp_path):
    """A fifth family needs no line but its entry and its hooks."""
    assert compile_with(tmp_path, (*FAMILIES, "agf")) == ""


@pytest.mark.skipif(CC is None, reason="no C compiler")
@pytest.mark.parametrize("hook", sorted(HOOKS))
def test_a_new_family_without_a_hook_does_not_compile(tmp_path, hook):
    """The compiler names the hook left out."""
    out = compile_with(tmp_path, (*FAMILIES, "agf"), ("agf", hook))
    assert f"agf_port_{hook}" in out


@pytest.mark.skipif(CC is None, reason="no C compiler")
def test_facts_with_one_left_out_do_not_compile(tmp_path):
    """wire_facts() takes one argument a fact."""
    shutil.copy(WIRE_SET, tmp_path / "wire_set.h")
    source = tmp_path / "short.c"
    source.write_text(
        '#include "wire_set.h"\n'
        "wire_facts_t short_of_one(void)\n"
        "{\n    return wire_facts(0u, 0u, 0u, 0u, false, false);\n}\n",
        encoding="utf-8")
    run = subprocess.run([CC, "-std=c11", "-fsyntax-only", f"-I{tmp_path}",
                          str(source)], capture_output=True, text=True,
                         check=False)
    assert run.returncode != 0 and "wire_facts" in run.stderr


def test_a_port_given_back_needs_no_pio_room():
    """TONE is frozen for WIRE_ESC_ANY alone: the others hold no DShot port.

    The three families on programming ports ask kst_hw_pin() for the pin, and
    that hook hands on prog_port_wire_pin(), which gives none for a DShot
    port (test_prog_port_fn).  What they give back is a PWM slice.
    """
    src = ROOT / "firmware" / "iomcu" / "src"
    hooks = "".join((src / name).read_text(encoding="utf-8")
                    for name in ("main.c", "iomcu_yge.c"))
    assert re.findall(r"\.pin\s+= (\w+),", hooks) == ["kst_hw_pin"] * 3
    body = re.search(r"^uint8_t kst_hw_pin\(.*?^}",
                     (src / "iomcu_kst.c").read_text(encoding="utf-8"),
                     re.MULTILINE | re.DOTALL)[0]
    assert "pin = prog_port_wire_pin(&s_prog, port," in body
    assert re.findall(r"return (\w+);", body) == ["pin"]
