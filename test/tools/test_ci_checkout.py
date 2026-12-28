"""The workflows' checkouts: only a job that reads a STEP model downloads it.

hardware/**/*.step is more than half of the clone (129 files).  A checkout
that names the sparse block below leaves the files out of the working tree and
fetches no blob of them.  A job that runs a tool reading the files, or that
reads files of old commits one by one, keeps the full checkout and carries its
reason in FULL.

SPDX-License-Identifier: MIT
"""

import pathlib
import re
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
WORKFLOWS = REPO / ".github" / "workflows"

sys.path.insert(0, str(REPO / "tools"))
import rc_ci  # noqa: E402

#: The patterns of a checkout without the models, one a line.
BLOCK = "/*\n!/hardware/**/*.step"

#: The jobs with a checkout of every file, and why.  (workflow, job).
FULL = {
    ("ci.yml", "host-checks"): (
        "inlay_catalogue.py reads the STEP files named in its table; "
        "check_docs.py holds the links of the pages to them; check_sizes.py "
        "holds the exclusion of *.step"),
    ("ci.yml", "tools"): (
        "pytest test/tools opens the STEP files that test_inlay_catalogue.py "
        "and test_contributions_site.py name"),
    ("ci.yml", "coverage-upload"): (
        "the Codecov uploader reads the clone and cannot run on this "
        "machine, so no run shows it works without the files"),
    ("pages.yml", "core"): (
        "check-annotate.sh and gen_panel_words.py --strict read files of "
        "release tags with git show, one blob at a time"),
    ("pages.yml", "inlay"): "inlay_catalogue.py --check reads the STEP files",
    ("pages.yml", "inlay-step"): (
        "inlay_assembly_stl.py --check reads rcbench_case.step with Open "
        "CASCADE"),
    ("pages.yml", "contributions"): (
        "contributions_site.py copies the STEP file of a user's model into "
        "the page"),
    ("pages.yml", "flash-fw"): (
        "git show reads files of every release tag, one blob at a time"),
    ("release.yml", "configurator-data"): (
        "check-annotate.sh reads files of release tags with git show, one "
        "blob at a time"),
    ("release.yml", "publish"): (
        "packages and signs a release; nothing proves it without the files "
        "before a tag"),
}

#: Tools that open model files, besides the ones found in tools/*.py.
READERS_ALSO = (
    "tools/check_docs.py", "tools/check_sizes.py", "pytest test/tools",
    "check-annotate.sh",
)

#: Commands that read the blobs of old commits, one request each in a clone
#: that left blobs out.
BLOB_BY_BLOB = (
    "git show", "git log", "git blame", "git grep", "git cat-file",
    "check-annotate.sh", "gen_panel_words.py --strict",
)


def jobs(name):
    """Split a workflow into its jobs.

    Args:
        name: The file name in .github/workflows.

    Returns:
        A dict of the job's id to its text, comment lines left out.
    """
    text = (WORKFLOWS / name).read_text(encoding="utf-8")
    body = text.split("\njobs:\n", 1)[1]
    found = {}
    for m in re.finditer(r"^  ([a-z][\w-]*):\n(.*?)(?=^  [a-z][\w-]*:\n|\Z)",
                         body, re.M | re.S):
        found[m.group(1)] = "\n".join(
            line for line in m.group(2).split("\n")
            if not line.lstrip().startswith("#"))
    return found


def checkouts(name):
    """List the checkout steps of a workflow.

    Args:
        name: The file name in .github/workflows.

    Returns:
        (job id, the `with` map of the step) for each step, the map empty
        when the step has none.
    """
    out = []
    for job, data in rc_ci.load(name)["jobs"].items():
        for step in data.get("steps") or []:
            if str(step.get("uses", "")).startswith("actions/checkout@"):
                out.append((job, step.get("with") or {}))
    return out


def workflows():
    """Name the workflow files."""
    return sorted(p.name for p in WORKFLOWS.glob("*.yml"))


def all_checkouts():
    """List every checkout of every workflow.

    Returns:
        (file, job, with map).
    """
    return [(name, job, with_) for name in workflows()
            for job, with_ in checkouts(name)]


def patterns_of(with_):
    """Read the patterns of a checkout."""
    return with_.get("sparse-checkout", "").strip()


def is_model_free(with_):
    """Say whether a checkout takes the sparse block of this file."""
    return (patterns_of(with_) == BLOCK
            and with_.get("sparse-checkout-cone-mode") == "false")


def step_readers():
    """Find the tools that name a STEP file.

    Returns:
        The paths of tools/*.py with a string that ends in .step, and the
        commands of READERS_ALSO.
    """
    found = [f"tools/{p.name}" for p in sorted((REPO / "tools").glob("*.py"))
             if re.search(r"""\.step["'`]""", p.read_text(encoding="utf-8"))]
    return found + list(READERS_ALSO)


def test_the_jobs_are_found():
    """The parse sees the checkouts the rules below apply to."""
    seen = all_checkouts()
    assert len(seen) > 40
    assert sum(1 for _, _, w in seen if is_model_free(w)) > 30
    assert ("ci.yml", "host-build") in {(n, j) for n, j, _ in seen}


def test_a_checkout_leaves_the_models_out_or_its_job_is_listed():
    """A new job takes the sparse block or gets a line in FULL."""
    bad = []
    for name, job, with_ in all_checkouts():
        if "sparse-checkout" in with_ or (name, job) in FULL:
            continue
        bad.append(f"{name}: {job}")
    assert bad == [], (
        "full checkout without a reason; give the job the sparse block of "
        "BLOCK (/* and !/hardware/**/*.step, cone mode off) or list it in "
        "FULL: " + ", ".join(bad))


def test_the_full_checkouts_are_listed_with_a_reason():
    """An entry names a job whose checkout is full, and says why."""
    seen = {}
    for name, job, with_ in all_checkouts():
        seen.setdefault((name, job), []).append(with_)
    for key, reason in FULL.items():
        assert key in seen, f"{key}: no checkout in this job"
        assert len(reason) > 30, f"{key}: no reason"
        assert any("sparse-checkout" not in w for w in seen[key]), (
            f"{key}: every checkout leaves files out; take the job out of "
            "FULL")


def test_a_sparse_list_of_folders_names_no_model_folder():
    """A list of folders takes everything in them, models included."""
    for name, job, with_ in all_checkouts():
        patterns = patterns_of(with_)
        if patterns and not is_model_free(with_):
            assert "hardware" not in patterns, f"{name}: {job}"


def test_a_job_that_reads_models_has_a_full_checkout():
    """The tools that open a STEP file run only in a job listed in FULL."""
    readers = step_readers()
    assert "tools/inlay_catalogue.py" in readers
    assert "tools/contributions_site.py" in readers
    bad = []
    for name in workflows():
        for job, text in jobs(name).items():
            if (name, job) in FULL:
                continue
            for reader in readers:
                if reader in text:
                    bad.append(f"{name}: {job} runs {reader}")
    assert bad == [], "\n".join(bad)


def test_a_reader_is_run_in_some_full_job():
    """The list of readers is not stale: each one still runs in CI."""
    text = "\n".join(t for name in workflows() for t in jobs(name).values())
    for reader in step_readers():
        assert reader in text, reader


def test_a_job_that_reads_old_blobs_has_a_full_checkout():
    """Git show and git log fetch a missing blob in a request each."""
    bad = []
    for name in workflows():
        text = jobs(name)
        for job, with_ in checkouts(name):
            if not is_model_free(with_):
                continue
            for command in BLOB_BY_BLOB:
                if command in text[job]:
                    bad.append(f"{name}: {job} runs {command}")
    assert bad == [], "\n".join(bad)


def git(cwd, *args):
    """Run git in a folder and give its output."""
    return subprocess.run(["git", *args], cwd=cwd, check=True, text=True,
                          capture_output=True).stdout


def test_the_block_leaves_the_models_out_and_keeps_everything_else(tmp_path):
    """Git with the block's patterns: no .step file, every other file."""
    src = tmp_path / "src"
    for rel in ("hardware/mechanical/models/pcb/a.step",
                "hardware/kicad/rcbench_modules.3dshapes/b.step",
                "hardware/mechanical/models/casing/c.stl",
                "hardware/docs/Pins.md", ".github/workflows/ci.yml",
                "tools/x.py", "README.md", "inlay/src/m.step.ts"):
        (src / rel).parent.mkdir(parents=True, exist_ok=True)
        (src / rel).write_text("x\n", encoding="utf-8")
    git(src, "init", "-q", "-b", "main")
    git(src, "-c", "user.name=t", "-c", "user.email=t@t", "add", "-A")
    git(src, "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm",
        "x")
    dst = tmp_path / "dst"
    git(tmp_path, "clone", "-q", "--no-checkout", str(src), "dst")
    # What actions/checkout does with sparse-checkout-cone-mode: false.
    git(dst, "config", "core.sparseCheckout", "true")
    (dst / ".git" / "info").mkdir(exist_ok=True)
    (dst / ".git" / "info" / "sparse-checkout").write_text(
        BLOCK + "\n", encoding="utf-8")
    git(dst, "checkout", "-q", "main")
    here = sorted(p.relative_to(dst).as_posix() for p in dst.rglob("*")
                  if p.is_file() and ".git" not in p.relative_to(dst).parts)
    assert here == [".github/workflows/ci.yml", "README.md",
                    "hardware/docs/Pins.md",
                    "hardware/mechanical/models/casing/c.stl",
                    "inlay/src/m.step.ts", "tools/x.py"]
    # The index still lists the models; a tool that opens every listed file
    # fails on them, which is why such a job keeps the full checkout.
    listed = git(dst, "ls-files").split()
    assert "hardware/mechanical/models/pcb/a.step" in listed


def test_the_block_of_the_file_is_the_one_the_test_applies():
    """No checkout carries a near copy of the block."""
    for name, job, with_ in all_checkouts():
        patterns = patterns_of(with_)
        if "step" in patterns:
            assert is_model_free(with_), f"{name}: {job}"


def test_a_workflow_with_a_checkout_stops_a_stalled_fetch():
    """A fetch that stands without data fails after 60s and is tried again.

    actions/checkout runs its fetch up to 3 times, 10 to 20s apart, and
    passes the job's environment on to git.  Without the limit a stalled
    fetch stands until the job's timeout.  A workflow's env does not reach
    a workflow it calls, so each file carries its own.
    """
    for name in workflows():
        if not checkouts(name):
            continue
        env = rc_ci.load(name).get("env") or {}
        assert 0 < int(env.get("GIT_HTTP_LOW_SPEED_LIMIT", 0)) <= 1000, name
        assert 0 < int(env.get("GIT_HTTP_LOW_SPEED_TIME", 0)) <= 60, name
