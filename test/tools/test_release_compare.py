"""release.yml's Compare step: the tag against rcbench_version.h.

The step's own shell script, taken from the workflow, runs on a copy of
the header with each RCBENCH_VERSION_RC value: a final release, a release
candidate, and a header from before release candidates.

SPDX-License-Identifier: MIT
"""

import pathlib
import subprocess

import pytest

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
WORKFLOW = REPO / ".github" / "workflows" / "release.yml"
HEADER = REPO / "shared" / "link" / "include" / "rcbench_version.h"


def compare_script() -> str:
    """The run script of the version job's Compare step.

    The block after the step's `run: |`, its indentation taken off, read
    as text: the runner image's PyYAML is not among the tool tests'
    modules.
    """
    lines = WORKFLOW.read_text().splitlines()
    at = lines.index("      - name: Compare")
    run = next(i for i in range(at, len(lines))
               if lines[i].strip() == "run: |")
    indent = len(lines[run + 1]) - len(lines[run + 1].lstrip())
    out = []
    for line in lines[run + 1:]:
        if line.strip() and len(line) - len(line.lstrip()) < indent:
            break
        out.append(line[indent:])
    return "\n".join(out) + "\n"


def run(tmp_path: pathlib.Path, header: str, tag: str):
    """Run the Compare script on @p header with TAG @p tag."""
    h = tmp_path / "shared" / "link" / "include" / "rcbench_version.h"
    h.parent.mkdir(parents=True, exist_ok=True)
    h.write_text(header)
    return subprocess.run(["bash", "-e", "-c", compare_script()],
                          cwd=tmp_path,
                          env={"TAG": tag, "PATH": "/usr/bin:/bin"},
                          capture_output=True, text=True, check=False)


def with_rc(rc: str) -> str:
    """The tree's header with RCBENCH_VERSION_RC set to @p rc."""
    text = HEADER.read_text()
    old = next(line for line in text.splitlines()
               if line.startswith("#define RCBENCH_VERSION_RC "))
    return text.replace(old, f"#define RCBENCH_VERSION_RC {rc}")


def base() -> str:
    """MAJOR.MINOR.PATCH of the tree's header."""
    parts = []
    for name in ("MAJOR", "MINOR", "PATCH"):
        line = next(x for x in HEADER.read_text().splitlines()
                    if x.startswith(f"#define RCBENCH_VERSION_{name} "))
        parts.append(line.split()[2])
    return ".".join(parts)


def test_a_final_release_matches_its_tag(tmp_path):
    """RC 0: vMAJOR.MINOR.PATCH, and the rc tag does not match."""
    assert run(tmp_path, with_rc("0"), f"v{base()}").returncode == 0
    assert run(tmp_path, with_rc("0"), f"v{base()}-rc1").returncode == 1


@pytest.mark.parametrize("rc", ["1", "12", "255"])
def test_a_release_candidate_matches_its_rc_tag(tmp_path, rc):
    """RC N: vMAJOR.MINOR.PATCH-rcN only."""
    assert run(tmp_path, with_rc(rc), f"v{base()}-rc{rc}").returncode == 0
    assert run(tmp_path, with_rc(rc), f"v{base()}").returncode == 1


def test_a_header_from_before_release_candidates_is_final(tmp_path):
    """No RCBENCH_VERSION_RC lines at all: a final release."""
    old = "\n".join(line for line in HEADER.read_text().splitlines()
                    if "RCBENCH_VERSION_RC" not in line)
    assert run(tmp_path, old, f"v{base()}").returncode == 0
