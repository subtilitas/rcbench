"""ci_gate.py: a publish waits for a CI run that passed.

A publishing workflow goes on only after a CI run passed on
its commit.

SPDX-License-Identifier: MIT
"""

import itertools

import pytest

import ci_gate as gate

PASSED = {"status": "completed", "conclusion": "success"}
FAILED = {"status": "completed", "conclusion": "failure"}
CANCELLED = {"status": "completed", "conclusion": "cancelled"}
RUNNING = {"status": "in_progress", "conclusion": None}
QUEUED = {"status": "queued", "conclusion": None}


def state(runs, waited=0.0):
    """The verdict state for @p runs after @p waited seconds."""
    return gate.verdict(runs, waited)[0]


def test_a_passed_run_lets_the_workflow_go_on():
    """A passed run lets the workflow go on."""
    assert state([PASSED]) == "pass"


def test_a_pass_counts_beside_a_failed_or_a_running_run():
    """A pass counts beside a failed or a running run."""
    assert state([FAILED, PASSED]) == "pass"
    assert state([RUNNING, PASSED]) == "pass"


def test_a_failed_run_stops_the_workflow_at_the_second_look():
    """A red commit holds a runner for one poll, not for minutes."""
    assert gate.APPEAR_S == gate.POLL_S == 30
    assert gate.verdict([FAILED], gate.APPEAR_S) == (
        "fail", "CI ended on this commit without a pass: failure")


def test_an_older_failed_run_does_not_stop_the_workflow_at_once():
    """The run this push started may not be listed yet."""
    assert state([FAILED], 0) == "wait"
    assert state([FAILED], gate.APPEAR_S - 1) == "wait"
    assert state([FAILED, QUEUED], gate.APPEAR_S) == "wait"
    assert state([FAILED, PASSED], 5) == "pass"


def test_a_cancelled_run_stops_the_workflow():
    """A cancelled run stops the workflow."""
    assert state([CANCELLED], gate.APPEAR_S) == "fail"
    assert state([CANCELLED, FAILED], gate.APPEAR_S) == "fail"


@pytest.mark.parametrize("run", [RUNNING, QUEUED])
def test_a_run_that_has_not_ended_is_waited_for(run):
    """A run that has not ended is waited for."""
    assert state([run]) == "wait"
    assert state([FAILED, run]) == "wait"      # a re-run of a failed one
    assert state([run], gate.TIMEOUT_S - 1) == "wait"


def test_a_run_that_never_ends_stops_the_workflow_at_the_limit():
    """A run that never ends stops the workflow at the limit."""
    assert state([RUNNING], gate.TIMEOUT_S) == "fail"


def test_a_commit_without_a_run_is_waited_for_and_then_refused():
    """A commit without a run is waited for and then refused."""
    assert state([]) == "wait"
    assert state([], gate.APPEAR_S - 1) == "wait"
    assert gate.verdict([], gate.APPEAR_S) == (
        "fail", "no CI run exists for this commit after 30 s")


def test_nothing_but_a_passed_run_publishes():
    """No mix of runs, no wait and no conclusion turns into a pass.

    Every set of up to three runs, at every limit of the clock: the verdict
    is "pass" when one of them passed and never otherwise.
    """
    ends = [{"status": "completed", "conclusion": c} for c in
            ("success", "failure", "cancelled", "skipped", "neutral",
             "timed_out", "action_required", "stale", None)]
    open_ = [{"status": s, "conclusion": None} for s in
             ("queued", "in_progress", "waiting", "requested", "pending")]
    clock = [0, gate.APPEAR_S - 1, gate.APPEAR_S, 600, gate.TIMEOUT_S - 1,
             gate.TIMEOUT_S, 10 * gate.TIMEOUT_S]
    seen = 0
    for n in range(4):
        for runs in itertools.combinations_with_replacement(ends + open_, n):
            for waited in clock:
                want = PASSED in runs
                assert (state(list(runs), waited) == "pass") == want
                seen += 1
    assert seen == 680 * len(clock)


def looks(monkeypatch, answers):
    """Run the gate on a clock of its own.

    Args:
        monkeypatch: pytest's fixture.
        answers: What GitHub lists at each look; the last one stays.

    Returns:
        (exit status, seconds it held the runner).
    """
    now = [0.0]
    count = itertools.count()
    monkeypatch.setattr(gate, "ci_runs", lambda *a: answers[
        min(next(count), len(answers) - 1)])
    monkeypatch.setattr(gate.time, "monotonic", lambda: now[0])
    monkeypatch.setattr(gate.time, "sleep",
                        lambda s: now.__setitem__(0, now[0] + s))
    return gate.main(["--repo", "o/r", "--sha", "a" * 40]), now[0]


def test_what_a_release_waits_for(monkeypatch):
    """Green at once, red and missing after 30s, a run under way to its end."""
    assert looks(monkeypatch, [[PASSED]]) == (0, 0)
    assert looks(monkeypatch, [[FAILED]]) == (1, 30)
    assert looks(monkeypatch, [[]]) == (1, 30)
    # The CI run of the same tag push, listed late.
    assert looks(monkeypatch, [[], [QUEUED], [PASSED]]) == (0, 60)
    assert looks(monkeypatch, [[FAILED], [FAILED, RUNNING], [PASSED]]) == (
        0, 60)
    # A run that fails while the gate waits ends the wait with it.
    assert looks(monkeypatch, [[RUNNING]] * 10 + [[FAILED]]) == (1, 300)
    assert looks(monkeypatch, [[RUNNING]]) == (1, gate.TIMEOUT_S)


def test_a_pull_request_run_does_not_count():
    """A pull request run does not count."""
    listed = [
        {"event": "pull_request", "status": "completed",
         "conclusion": "success", "id": 1},
        {"event": "push", "status": "completed", "conclusion": "failure",
         "id": 2},
        {"event": "workflow_dispatch", "status": "queued",
         "conclusion": None, "id": 3},
    ]
    assert gate.on_this_tree(listed) == [FAILED, QUEUED]
    assert state(gate.on_this_tree(listed[:1])) == "wait"


def test_what_is_not_a_commit_id_or_a_repository_is_refused():
    """What is not a commit id or a repository is refused."""
    with pytest.raises(SystemExit):
        gate.main(["--repo", "o/r", "--sha", "v1.0.0"])
    with pytest.raises(SystemExit):
        gate.main(["--repo", "o/r?x=1", "--sha", "a" * 40])


def test_the_gate_polls_until_ci_ends(monkeypatch):
    """The gate polls until CI ends."""
    answers = [[], [QUEUED], [RUNNING], [PASSED]]
    asked = []

    def runs(repo, sha, workflow):
        asked.append((repo, sha, workflow))
        return answers[len(asked) - 1]

    monkeypatch.setattr(gate, "ci_runs", runs)
    monkeypatch.setattr(gate.time, "sleep", lambda s: None)
    assert gate.main(["--repo", "o/r", "--sha", "a" * 40]) == 0
    assert asked == [("o/r", "a" * 40, "ci.yml")] * 4


def test_the_gate_fails_when_ci_fails(monkeypatch, capsys):
    """The gate fails when CI fails."""
    monkeypatch.setattr(gate, "ci_runs", lambda *a: [FAILED])
    monkeypatch.setattr(gate.verdict, "__defaults__", (0, gate.TIMEOUT_S))
    assert gate.main(["--repo", "o/r", "--sha", "b" * 40]) == 1
    assert "::error::CI ended on this commit without a pass" in (
        capsys.readouterr().out)
