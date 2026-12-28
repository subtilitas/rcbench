#!/usr/bin/env python3
"""What tools/rc.py reads out of the workflows: checks, images and pins.

The workflows under .github/workflows/ hold the one list of the checks, of
the images with their options, and of the tool releases.  This module reads
them with the standard library, so a check or an image added there is in
``rc`` without an entry here.

``parse()`` reads the part of YAML the workflows use: nested maps, lists of
maps, plain and quoted values, and block text (``|`` and ``>``).  A flow
list such as ``[a, b]`` stays text.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import dataclasses
import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parent.parent
WORKFLOWS = REPO / ".github" / "workflows"

KEY = re.compile(r"""(?P<key>'[^']*'|"[^"]*"|[\w./-]+):"""
                 r"(?:\s+(?P<value>.*))?$")
BLOCK = re.compile(r"[|>][+-]?$")


#: What a backslash and one character stand for in a double-quoted scalar.
ESCAPES = {
    "0": "\0", "a": "\a", "b": "\b", "t": "\t", "\t": "\t", "n": "\n",
    "v": "\v", "f": "\f", "r": "\r", "e": "\x1b", " ": " ", '"': '"',
    "/": "/", "\\": "\\", "N": "\x85", "_": "\xa0", "L": "\u2028",
    "P": "\u2029",
}
#: The escapes that take hexadecimal digits, and how many.
HEX_ESCAPES = {"x": 2, "u": 4, "U": 8}


def unquote(text: str, line: int = 0) -> str:
    """Read a quoted scalar the way YAML does.

    Args:
        text: The scalar from its opening quote on, a comment after the
            closing quote allowed.
        line: The line number of its first line, for the error.

    Returns:
        The text between the quotes.  In single quotes only a doubled quote
        is an escape.  In double quotes the escapes of YAML 1.2 are decoded:
        a backslash with 0 a b t n v f r e space " / backslash N _ L P, and
        x, u and U with 2, 4 and 8 hexadecimal digits.

    Raises:
        ValueError: The scalar has no closing quote, text follows it other
            than a comment, or a backslash starts an escape YAML lacks.
    """
    quote, out, at = text[0], [], 1
    while at < len(text):
        char = text[at]
        if char == quote:
            if quote == "'" and text[at + 1:at + 2] == "'":
                out.append("'")
                at += 2
                continue
            rest = text[at + 1:]
            if rest.strip() and not re.match(r"\s+#", rest):
                raise ValueError(f"line {line}: text after the closing "
                                 f"quote: {rest.strip()!r}")
            return "".join(out)
        if char == "\\" and quote == '"':
            at += 1
            kind = text[at:at + 1]
            if kind in HEX_ESCAPES:
                digits = text[at + 1:at + 1 + HEX_ESCAPES[kind]]
                if len(digits) != HEX_ESCAPES[kind] or not re.fullmatch(
                        "[0-9a-fA-F]+", digits):
                    raise ValueError(f"line {line}: \\{kind} needs "
                                     f"{HEX_ESCAPES[kind]} hexadecimal digits")
                out.append(chr(int(digits, 16)))
                at += 1 + len(digits)
                continue
            if kind not in ESCAPES:
                raise ValueError(f"line {line}: \\{kind} is not an escape "
                                 "of a double-quoted scalar")
            out.append(ESCAPES[kind])
            at += 1
            continue
        out.append(char)
        at += 1
    raise ValueError(f"line {line}: the quoted scalar has no closing quote")


class Reader:
    """The lines of a YAML text and the place of the next one."""

    def __init__(self, text: str) -> None:
        """Split @p text into lines."""
        self.lines = text.split("\n")
        self.at = 0

    def peek(self) -> tuple[int, str] | None:
        """The indent and the text of the next line, comments left out."""
        while self.at < len(self.lines):
            line = self.lines[self.at]
            body = line.strip()
            if body and not body.startswith("#"):
                return len(line) - len(line.lstrip()), body
            self.at += 1
        return None

    def value(self, indent: int):
        """The map or list whose first line is at @p indent."""
        _, body = self.peek()
        if body == "-" or body.startswith("- "):
            return self.items(indent)
        return self.fields(indent)

    def items(self, indent: int) -> list:
        """The list whose dashes are at @p indent."""
        out = []
        while (line := self.peek()) and line[0] == indent and (
                line[1].startswith("- ")):
            inner = line[1][2:].lstrip()
            if KEY.match(inner):
                # The first key of a map stands behind the dash.
                column = indent + len(line[1]) - len(inner)
                self.lines[self.at] = " " * column + inner
                out.append(self.fields(column))
            else:
                self.at += 1
                out.append(self.scalar(inner, indent))
        return out

    def fields(self, indent: int) -> dict:
        """The map whose keys are at @p indent."""
        out = {}
        while (line := self.peek()) and line[0] == indent and (
                m := KEY.match(line[1])):
            self.at += 1
            key, value = m["key"].strip("'\""), m["value"] or ""
            if value and not value.startswith("#"):
                out[key] = self.scalar(value, indent)
                continue
            below = self.peek()
            deeper = below and (below[0] > indent or (
                below[0] == indent and below[1].startswith("- ")))
            out[key] = self.value(below[0]) if deeper else None
        return out

    def scalar(self, first: str, indent: int) -> str:
        """The value that starts with @p first, below a key at @p indent."""
        if BLOCK.match(first):
            return self.block(indent, first[0] == ">")
        parts = [first]
        while self.at < len(self.lines):
            line = self.lines[self.at]
            if not line.strip() or len(line) - len(line.lstrip()) <= indent:
                break
            parts.append(line.strip())
            self.at += 1
        text = " ".join(parts)
        if text[:1] in "'\"":
            return unquote(text, self.at - len(parts) + 1)
        return re.sub(r"\s+#.*$", "", text)

    def block(self, indent: int, folded: bool) -> str:
        """The block text below a key at @p indent, without its indent."""
        lines = []
        while self.at < len(self.lines):
            line = self.lines[self.at]
            if line.strip() and len(line) - len(line.lstrip()) <= indent:
                break
            lines.append(line)
            self.at += 1
        while lines and not lines[-1].strip():
            lines.pop()
        margin = min((len(x) - len(x.lstrip()) for x in lines if x.strip()),
                     default=0)
        lines = [x[margin:] for x in lines]
        return " ".join(x.strip() for x in lines) if folded else (
            "\n".join(lines))


def parse(text: str) -> dict:
    """Read a workflow.

    Args:
        text: The YAML text.

    Returns:
        The maps, lists and values as Python objects; every value is text.

    Raises:
        ValueError: A line is not in the part of YAML this reads.
    """
    reader = Reader(text)
    first = reader.peek()
    out = reader.value(first[0]) if first else {}
    if reader.peek():
        raise ValueError(f"line {reader.at + 1} is not read: "
                         f"{reader.lines[reader.at]!r}")
    return out


@dataclasses.dataclass(frozen=True)
class Step:
    """One step of a job that runs a script."""

    job: str
    name: str
    script: str
    env: dict[str, str]
    # The folder it runs in, from the repository root, and its condition.
    folder: str = ""
    when: str = ""


def load(name: str, folder: pathlib.Path = WORKFLOWS) -> dict:
    """Read the workflow file @p name."""
    return parse((folder / name).read_text(encoding="utf-8"))


def test_packages(folder: pathlib.Path = WORKFLOWS) -> list[str]:
    """The Python packages CI installs for the tests of test/tools.

    Returns:
        `name==version` of each package of the step "Install pytest and the
        modules the cases import" in ci.yml.  A local run that installs the
        same set skips no case for a missing module.

    Raises:
        ValueError: The step or its pip command is not there.
    """
    steps = [s for s in script_steps(load("ci.yml", folder))
             if s.name == "Install pytest and the modules the cases import"]
    words = steps[0].script.split() if steps else []
    if "--quiet" not in words:
        raise ValueError("ci.yml: no pip install step for the tool tests")
    return words[words.index("--quiet") + 1:]


def script_steps(workflow: dict) -> list[Step]:
    """Every step with a script, in the order of the file.

    A step without a name goes by its script.

    Returns:
        The steps with a script, each with its name or its script.
    """
    out = []
    for job, body in workflow["jobs"].items():
        folder = ((body.get("defaults") or {}).get("run") or {}).get(
            "working-directory") or ""
        for step in body.get("steps") or []:
            if step.get("run"):
                env = {**(workflow.get("env") or {}),
                       **(body.get("env") or {}), **(step.get("env") or {})}
                out.append(Step(job, step.get("name") or step["run"],
                                step["run"], env,
                                step.get("working-directory") or folder,
                                step.get("if") or ""))
    return out


def commands(script: str) -> list[str]:
    """The lines of @p script, each with its continuation lines."""
    text = re.sub(r"\s*\\\n\s*", " ", script)
    return [line.strip() for line in text.split("\n") if line.strip()]


def pins(folder: pathlib.Path = WORKFLOWS) -> dict[str, str]:
    """The releases CI uses, by the name of the package or tool.

    Python packages are pinned where a step installs them (``ruff==0.16.5``),
    the others in the environment of ci.yml (``DOXYGEN_VERSION``).

    Returns:
        The pinned version of each package or tool.
    """
    ci = (folder / "ci.yml").read_text(encoding="utf-8")
    deps = (folder.parent / "actions" / "host-deps" / "action.yml"
            ).read_text(encoding="utf-8")
    out = {name.lower(): version for name, version in re.findall(
        r"\b([a-z][\w-]*)==(\d[\d.]*\d)", ci + deps)}
    for name, version in re.findall(
            r"^\s+([A-Z_]+)_(?:VERSION|TAG): '?(\d[\d.]*)'?$", ci, re.M):
        out[name.lower().replace("_", "-")] = version
    m = re.search(r"esp_idf_version: (v[\d.]+)",
                  (folder / "panel.yml").read_text(encoding="utf-8"))
    out["esp-idf"] = m[1]
    for name, value in (load("ci.yml", folder).get("env") or {}).items():
        if name.endswith("_SHA256"):
            out[name.lower().replace("_", "-")] = value
    pages = (folder / "pages.yml").read_text(encoding="utf-8")
    out["cadquery-ocp"] = re.search(r"cadquery-ocp==([\d.]*\d)", pages)[1]
    out["node"] = re.search(r"node-version: (\d+)", ci)[1]
    return out


@dataclasses.dataclass(frozen=True)
class Image:
    """One firmware image and how CI builds it."""

    name: str
    # "pico" for a CMake build with the pico-sdk, "idf" for idf.py.
    kind: str
    # The folder the commands run in and the build folder, from the
    # repository root.
    project: str
    build: str
    # The build's commands; {build} is the build folder.
    commands: tuple[str, ...]
    target: str = ""
    # The checks of the finished image: their command lines in CI.
    checks: tuple[str, ...] = ()
    # The job that builds it, and the workflow file without its suffix.
    job: str = ""
    workflow: str = ""


VARIANT = re.compile(r"matrix\.variant (==|!=) '(\w+)'")


def for_variant(when: str, variant: str) -> bool:
    """Whether a step with the condition @p when runs for @p variant.

    Args:
        when: The condition; comparisons of matrix.variant, joined by one
            kind of operator, are read.
        variant: The variant, or an empty text for a job without any.

    Returns:
        False when the comparisons leave the variant out.
    """
    terms = [(variant == name) == (sign == "==")
             for sign, name in VARIANT.findall(when)]
    return not (terms and variant) or (
        all(terms) if "&&" in when else any(terms))


def image_checks(workflow: dict, build: str, also: str = "",
                 variant: str = "") -> list[str]:
    """The tool calls of @p workflow that read the build folder @p build.

    A call that names a second build folder, or that needs a value of the
    run, is left out.

    Args:
        workflow: The parsed workflow.
        build: The build folder, from the repository root.
        also: The sdkconfig of that build in CI, when it is outside the
            build folder.  The lines name it inside, where rc puts it.
        variant: The variant of the build, for the conditions of the steps.

    Returns:
        The command lines as they stand in the workflow.
    """
    out = []
    for step in script_steps(workflow):
        if not for_variant(step.when, variant):
            continue
        for line in commands(step.script):
            if not line.startswith("python3 tools/") or "$" in line:
                continue
            if "ci_changes.py" in line:
                continue  # the path table of CI, not the image
            named = set(re.findall(r"[\w./-]+/build(?:-[\w-]+)?(?![\w-])",
                                   line))
            if not named and also and also in line:
                named = {build}
                line = line.replace(also, f"{build}/sdkconfig")
            if named == {build} and line not in out:
                out.append(line)
    return out


def pico_images(workflow: dict) -> list[Image]:
    """The images a workflow configures with ``cmake -S``."""
    out = []
    for job_id, job in workflow["jobs"].items():
        for step in job.get("steps") or []:
            where = step.get("working-directory") or ""
            for line in commands(step.get("run") or ""):
                m = re.match(r"cmake -S (\S+) -B (\S+) (.*)$", line)
                if not m or not (m[1].startswith("firmware/") or where):
                    continue
                project = where if m[1] == "." else m[1]
                build = f"{where}/{m[2]}" if where else m[2]
                if project.startswith("test/"):
                    continue
                suffix = pathlib.PurePosixPath(build).name.removeprefix(
                    "build")
                out.append(Image(
                    pathlib.PurePosixPath(project).name + suffix, "pico",
                    project, build,
                    (f"cmake -S {project} -B {{build}} {m[3]}",
                     'cmake --build {build} -j"$(nproc)"'),
                    checks=tuple(image_checks(workflow, build)),
                    job=job_id))
    return out


def matrix_rows(job: dict) -> list[dict]:
    """The rows of a job's ``matrix.include``, or one empty row."""
    matrix = (job.get("strategy") or {}).get("matrix") or {}
    rows = matrix.get("include")
    return rows if isinstance(rows, list) else [{}]


def fill_in(text: str, row: dict) -> str:
    """@p text with the matrix values of @p row in place of their names."""
    for key, value in row.items():
        text = text.replace("${{ matrix.%s }}" % key, value or "")
    return text


def idf_images(workflow: dict) -> list[Image]:
    """The images a workflow builds with ``idf.py``.

    The first command that builds a folder makes the image, and a merge-bin
    that follows for the same folder belongs to it.  A build without -B is
    named after the matrix variant the step is for; ``default`` and a build
    without a variant are the project's plain name.

    Returns:
        The images, each with the folder it builds.
    """
    out = []
    for job_id, job in workflow["jobs"].items():
        for step in job.get("steps") or []:
            given = step.get("with") or {}
            if "esp-idf-ci-action" not in (step.get("uses") or ""):
                continue
            if "idf.py" not in given["command"]:
                continue        # a host suite in ESP-IDF's container
            m = re.search(r"matrix\.variant == '(\w+)'",
                          step.get("if") or "")
            variant = m[1] if m else ""
            for row in matrix_rows(job):
                out += [dataclasses.replace(image, job=job_id)
                        for image in idf_step(
                            workflow, given["path"],
                            fill_in(given["target"], row),
                            fill_in(given["command"], row), variant)]
    return out


def idf_step(workflow: dict, project: str, target: str, command: str,
             variant: str) -> list[Image]:
    """The images of one ``command`` of the ESP-IDF action."""
    parts = [part.strip() for part in command.split("&&")]
    name = pathlib.PurePosixPath(project).name
    if any(not part.startswith("idf.py ") for part in parts):
        # The command makes the project first: it runs as it stands, with
        # the target the action sets, and its checks write into the build.
        inner = "".join(f"/{part[3:]}" for part in parts
                        if part.startswith("cd "))
        made = f"{project}{inner}/build"
        return [Image(
            name, "idf", project, made,
            tuple(re.sub(r"^idf\.py(?= (?:.* )?build$)",
                         f"idf.py -D IDF_TARGET={target}", part)
                  for part in parts), target,
            tuple(re.sub(r" (?=[\w-]+-dist\b)", f" {made}/", line)
                  for line in image_checks(workflow, made, "", variant)))]
    suffix = "" if variant in ("", "default") else f"-{variant}"
    out: dict[str, list[str]] = {}
    for part in parts:
        m = re.search(r" -B (\S+)", part)
        folder = m[1] if m else f"build{suffix}"
        bare = part.replace(m[0], "", 1) if m else part
        # The build folder holds its own sdkconfig, so no build reads
        # another's.
        bare = re.sub(r" -D SDKCONFIG=\S+", "", bare)
        call = bare.replace("idf.py", "idf.py -B {build}", 1)
        if part.endswith(" build"):
            extra = " -D SDKCONFIG={build}/sdkconfig"
            if "IDF_TARGET=" not in part:
                extra += f" -D IDF_TARGET={target}"
            call = call.replace(" -B {build}", " -B {build}" + extra, 1)
            out[folder] = [call]
        elif " merge-bin" in part and folder in out:
            out[folder].append(call)
    images = []
    for folder, calls in out.items():
        # Each variant of the panel is in `build` in CI, in a job of its own.
        in_ci = f"{project}/build" if variant else f"{project}/{folder}"
        sdkconfig = (f"{project}/sdkconfig" if in_ci == f"{project}/build"
                     else "")
        images.append(Image(
            name + folder.removeprefix("build"), "idf", project,
            f"{project}/{folder}", tuple(calls), target,
            tuple(line.replace(in_ci, f"{project}/{folder}")
                  for line in image_checks(workflow, in_ci, sdkconfig,
                                           variant))))
    return images


def images(folder: pathlib.Path = WORKFLOWS) -> dict[str, Image]:
    """Every firmware image CI builds, by its name.

    The panel comes last: it carries the IOmcu images.

    Returns:
        The images by name; the panel is the last.
    """
    found = []
    for path in sorted(folder.glob("*.yml"),
                       key=lambda p: (p.name == "panel.yml", p.name)):
        text = path.read_text(encoding="utf-8")
        if "cmake -S" in text or "esp-idf-ci-action" in text:
            workflow = parse(text)
            found += [dataclasses.replace(image, workflow=path.stem)
                      for image in (*pico_images(workflow),
                                    *idf_images(workflow))]
    return {image.name: image for image in found}
