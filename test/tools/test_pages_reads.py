"""pages.yml runs its tests when a file they read changes.

The web apps' tests, build scripts and pages, and the Python checks of
pages.yml, read files outside their own folder: partition tables, fixtures,
a pin table.  A pull request that changes only such a file has web work when
the file is in a path list of tools/pages_changes.py.  The cases here collect
those reads from the sources and fail on one that is in no list.

A read is found by its name in the source: a relative path that leaves the
app's folder, or the path of a tracked file or folder from the root of the
repository, as a string.  A name put together at run time is found by its
constant start.

SPDX-License-Identifier: MIT
"""

import ast
import pathlib
import posixpath
import re
import subprocess

import pytest

import pages_changes as pc
import web_nav

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
WORKFLOWS = REPO / ".github" / "workflows"
PAGES = (WORKFLOWS / "pages.yml").read_text(encoding="utf-8")
CI = (WORKFLOWS / "ci.yml").read_text(encoding="utf-8")

APPS = ("configurator", "flasher", "viewer", "inlay")
SCRIPTS = (".ts", ".mts", ".js", ".mjs", ".json", ".html", ".css", ".sh")

# The configurator's data names the source of each fact by path and line.
# These files name such paths and read them with git at the release tag, not
# from the tree.  While the tag does not exist they are read at HEAD, and
# pages_changes.py makes every run a full one.
READ_AT_THE_TAG = (
    "configurator/core/catalogue.ts",
    "configurator/core/tools/check.ts",
    "configurator/core/test/catalogue.test.ts",
    "configurator/core/test/help.test.ts",
)

# A test the required job host-checks of ci.yml runs on every pull request,
# with the step that runs it.
RUN_BY_CI = {
    "configurator/core/test/notice.test.ts":
        "node --test configurator/core/test/notice.test.ts",
}


def tracked():
    """The tracked files, and every folder that holds one."""
    out = subprocess.run(["git", "ls-files", "-z"], cwd=REPO, check=True,
                         capture_output=True, text=True).stdout
    files = [name for name in out.split("\0") if name]
    folders = {str(parent) for name in files
               for parent in pathlib.PurePosixPath(name).parents}
    return files, set(files) | (folders - {"."})


FILES, KNOWN = tracked()


def listed(path):
    """Tell whether a change of a file or in a folder starts web work."""
    lists = pc.FULL_PATHS + pc.PART_PATHS + pc.API_PATHS
    return pc.matches(path, lists) or pc.matches(path + "/", lists)


# --- the apps ---------------------------------------------------------------

STRING = re.compile(r"'((?:[^'\\\n]|\\.)*)'|\"((?:[^\"\\\n]|\\.)*)\""
                    r"|`((?:[^`\\]|\\.)*)`")
# join(here, '..', '..', 'x'): the names in a row.
ROW = re.compile(r"'\.\.'(?:\s*,\s*'[^'\n]*')+")
COMMENT = re.compile(r"^\s*(?://|/?\*).*$", re.M)


def app_reads(path, text, known):
    """Collect what a file of an app names outside the app's folder.

    Args:
        path: The file, from the root of the repository.
        text: Its text.
        known: The tracked files and folders.

    Returns:
        The names, from the root; one that is not tracked too, when a
        relative path leaves the app's folder.
    """
    app = path.split("/")[0]
    # The links to the other pages of the site are addresses, not files.
    text = web_nav.put(text, web_nav.HTML_MARKS, "") or text
    text = COMMENT.sub("", text)
    names = [next(g for g in m.groups() if g is not None)
             for m in STRING.finditer(text)]
    names += ["/".join(re.findall(r"'([^']*)'", m.group(0)))
              for m in ROW.finditer(text)]
    # ${ROOT}test/x and ${ref}:shared/x name a path after the variable; a
    # path is constant up to the next one.
    names = [re.split(r"\$\{", re.sub(r"^\$\{\w+\}:?", "", name))[0]
             for name in names]
    folders = [str(p) for p in pathlib.PurePosixPath(path).parents][:-1]

    def outside(name):
        return name != app and not name.startswith(app + "/")

    out = set()
    root = False
    for name in names:
        if name.startswith(".."):
            place = posixpath.normpath(posixpath.join(folders[0], name))
            if place == ".":
                root = True
            elif outside(place):
                out.add(place)
            # Joined to a folder above the file's own, when it is no path
            # from there.
            above = [] if place in known else folders[1:]
            out |= {place for folder in above
                    if outside(place := posixpath.normpath(
                        posixpath.join(folder, name))) and place in known}
    for name in names:
        place = posixpath.normpath(name) if name else "."
        # A bare name such as `test` is a path only beside a root to join.
        if place in known and outside(place) and (root or "/" in place):
            out.add(place)
    return out, root


def app_files():
    """The sources of the apps the collection reads."""
    return [name for name in FILES if name.split("/")[0] in APPS
            and name.endswith(SCRIPTS)
            and not name.endswith("package-lock.json")]


@pytest.mark.parametrize("app", APPS)
def test_what_an_app_reads_outside_its_folder_is_in_a_list(app):
    """A file only a web test reads starts that test when it changes."""
    missing = []
    for name in app_files():
        if not name.startswith(app + "/") or name in RUN_BY_CI:
            continue
        reads, root = app_reads(
            name, (REPO / name).read_text(encoding="utf-8"), KNOWN)
        if name in READ_AT_THE_TAG and not root:
            continue
        missing += [f"{name} reads {place}" for place in sorted(reads)
                    if not listed(place)]
    assert missing == [], "add them to a list of tools/pages_changes.py"


KNOWN_HERE = {"NOTICE", "test", "test/host", "test/host/x.csv", "viewer",
              "viewer/test", "shared", "shared/a.c"}


@pytest.mark.parametrize("text, reads", [
    ("new URL('../../test/host/x.csv', import.meta.url)",
     {"test/host/x.csv"}),
    ("new URL('../../gone/x.csv', import.meta.url)", {"gone/x.csv"}),
    ('import x from "../../shared/a.c";', {"shared/a.c"}),
    ("const R = f('../../');\nread(`${R}test/host/${name}`)",
     {"test/host"}),
    ("const R = f('../../');\nread(R + 'NOTICE')", {"NOTICE"}),
    ("const a = 'NOTICE';", set()),
    ("join(here, '..', '..', 'shared', 'a.c')", {"shared/a.c"}),
    ("join(APP, '../shared/a.c')", {"shared/a.c"}),
    ('{"file": "test/host/x.csv"}', {"test/host/x.csv"}),
    ("// '../../shared/a.c'\n * `shared/a.c`", set()),
    ("new URL('./cases/', import.meta.url); f('../src/main.ts')", set()),
])
def test_the_collection_finds_each_way_to_name_a_file(text, reads):
    """The forms the apps use, and their near misses."""
    assert app_reads("viewer/test/a.test.ts", text, KNOWN_HERE)[0] == reads


def test_a_test_left_out_here_is_run_by_the_required_job():
    """ci.yml runs it on every pull request, whatever changed."""
    job = CI.split("\n  host-checks:\n")[1].split("\n  host-frames:\n")[0]
    for name, command in RUN_BY_CI.items():
        assert name in FILES
        assert re.search(rf"^ +run: {re.escape(command)}$", job, re.M)


def test_the_files_read_at_the_tag_exist():
    """A renamed one would leave a line here that covers nothing."""
    assert set(READ_AT_THE_TAG) <= set(FILES)


# --- the Python checks ------------------------------------------------------


def commands(text):
    """(script, its command line) for each Python script a workflow runs."""
    return [(m.group(2), f"{m.group(1)}{m.group(2)}{m.group(3)}".strip())
            for m in re.finditer(
                r"(python3 (?:-m pytest )?)(?:\.\./)?"
                r"((?:test/)?tools/\w+\.py)([^\n|\\]*)", text)]


def module(name):
    """The tracked file of a module the scripts import, or None."""
    return next((path for folder in ("tools", "test/tools")
                 if (path := f"{folder}/{name}.py") in KNOWN), None)


class Reads(ast.NodeVisitor):
    """Collects the tracked paths a Python file names and what it imports."""

    def __init__(self, path, text):
        """Read a file.

        Args:
            path: The file, from the root of the repository.
            text: Its text.
        """
        self.path = path
        self.names = {}         # a constant -> its path
        self.modules = {}       # a local name -> the module's file
        self.found = set()
        self.unknown = []       # lines that join the root to a variable
        tree = ast.parse(text)
        for node in ast.walk(tree):
            if isinstance(node, ast.Import):
                for alias in node.names:
                    if module(alias.name):
                        self.modules[alias.asname or alias.name] = module(
                            alias.name)
            elif isinstance(node, ast.ImportFrom) and node.module \
                    and module(node.module):
                self.modules[node.module] = module(node.module)
        for node in tree.body:
            if isinstance(node, ast.Assign) and isinstance(
                    node.targets[0], ast.Name):
                place, _ = self.place(node.value)
                if place is not None:
                    self.names[node.targets[0].id] = place
        self.visit(tree)

    def place(self, node):
        """(the path an expression gives, or None; whether it is whole)."""
        if isinstance(node, ast.Name):
            return self.names.get(node.id), True
        if isinstance(node, ast.Attribute):
            if node.attr == "parent":
                place, whole = self.place(node.value)
                return (place and (posixpath.dirname(place) or ".")), whole
            if node.attr == "__file__" and isinstance(node.value, ast.Name):
                return self.modules.get(node.value.id), True
            if isinstance(node.value, ast.Name) \
                    and node.value.id in self.modules:
                return reads(self.modules[node.value.id]).names.get(
                    node.attr), True
            return None, True
        if isinstance(node, ast.Call):
            if isinstance(node.func, ast.Attribute):
                if node.func.attr in ("resolve", "absolute"):
                    return self.place(node.func.value)
                if node.func.attr == "Path" and node.args:
                    if isinstance(node.args[0], ast.Name) \
                            and node.args[0].id == "__file__":
                        return self.path, True
                    return self.place(node.args[0])
            return None, True
        if isinstance(node, ast.BinOp) and isinstance(node.op, ast.Div):
            left, whole = self.place(node.left)
            if left is None or not whole:
                return left, whole
            if isinstance(node.right, ast.Constant) \
                    and isinstance(node.right.value, str):
                return posixpath.normpath(
                    posixpath.join(left, node.right.value)), True
            return left, False
        return None, True

    def visit_Expr(self, node):
        """Skip a docstring."""
        if not isinstance(node.value, ast.Constant):
            self.generic_visit(node)

    def visit_BinOp(self, node):
        """Take a joined path whole, not its parts."""
        place, whole = self.place(node)
        if place is None:
            self.generic_visit(node)
        elif place == "." and not whole:
            self.unknown.append(node.lineno)
        elif place in KNOWN and place != posixpath.dirname(self.path):
            # Its own folder is where it imports from.
            self.found.add(place)

    def visit_Constant(self, node):
        """Take a string that is a path with a folder."""
        if isinstance(node.value, str) and "/" in node.value \
                and node.value.rstrip("/") in KNOWN:
            self.found.add(node.value.rstrip("/"))


def test_the_steps_of_pages_name_no_other_file():
    """A path in a step, the scripts' own names among them."""
    steps = re.sub(r"(?m)^\s*#.*$", "", PAGES.split("\njobs:\n")[1])
    named = {word.removeprefix("../").rstrip("/")
             for word in re.split(r"[\s\"'`,:$()]+", steps)}
    assert [name for name in sorted(named & KNOWN)
            if "/" in name and not listed(name)] == []


def reads(path):
    """Collect the reads of one tracked Python file."""
    return Reads(path, (REPO / path).read_text(encoding="utf-8"))


def required_commands():
    """The command lines of the required job host-checks of ci.yml."""
    job = CI.split("\n  host-checks:\n")[1].split("\n  host-frames:\n")[0]
    return {line for _, line in commands(job)}


def test_the_python_checks_of_pages_and_what_they_read_are_in_a_list():
    """A script, the modules it imports and the files it names.

    A command the required job host-checks runs too holds what it reads on
    every pull request; the script itself is still listed.
    """
    lines = commands(PAGES)
    assert ("tools/check_privacy_page.py",
            "python3 tools/check_privacy_page.py") in lines
    held = required_commands()
    missing = []
    queue = [name for name, line in lines if line not in held]
    missing += [f"pages.yml runs {name}" for name, _ in lines
                if not listed(name)]
    if any(name.startswith("test/tools/") for name in queue) \
            and not listed("test/tools/conftest.py"):
        missing.append("pytest reads test/tools/conftest.py")
    seen = set()
    while queue:
        name = queue.pop()
        if name in seen:
            continue
        seen.add(name)
        found = reads(name)
        missing += [f"{name}:{line} joins the root to a variable"
                    for line in found.unknown]
        missing += [f"{name} reads {place}"
                    for place in sorted(found.found) if not listed(place)]
        for other in found.modules.values():
            if not listed(other):
                missing.append(f"{name} imports {other}")
            # What a module held by ci.yml reads is held there.
            if not any(line.split()[1] == other for line in held):
                queue.append(other)
    assert sorted(set(missing)) == []


@pytest.mark.parametrize("text, found", [
    ('import pathlib\nR = pathlib.Path(__file__).resolve().parent.parent\n'
     'M = R / "hardware" / "mechanical"\nx = M / "models" / name\n',
     {"hardware/mechanical", "hardware/mechanical/models"}),
    ('import pathlib\nimport flash_manifest as fm\n'
     'x = pathlib.Path(fm.__file__).parent.parent / "firmware/iomcu"\n',
     {"firmware/iomcu"}),
    ('import inlay_catalogue as ic\nx = ic.MODELS / "pcb"\n',
     {"hardware/mechanical/models/pcb"}),
    ('x = open("test/host/fixtures/")\n', {"test/host/fixtures"}),
    ('"""tools/coverage.py"""\nx = "README.md"\n', set()),
])
def test_the_python_collection_follows_a_joined_path(text, found):
    """Constants, a module's own path and another module's constants."""
    assert Reads("tools/x.py", text).found == found


def test_the_python_collection_names_a_read_it_cannot_tell():
    """The root joined to a variable could be any file."""
    text = ('import pathlib\nR = pathlib.Path(__file__).parent.parent\n'
            'x = R / name\n')
    assert Reads("tools/x.py", text).unknown == [3]
