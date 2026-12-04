"""release_kind.py: the kind of a release tag.

An odd minor number is a testing release, published as
a pre-release; an even one is a stable release, marked latest.  A
release candidate, vMAJOR.MINOR.PATCH-rcN, is a testing release whatever
its minor number.

SPDX-License-Identifier: MIT
"""

import subprocess
import sys

import pytest

import release_kind as rk

TOOL = rk.__file__


def run(*args):
    """Run release_kind.py with @p args and capture its output."""
    return subprocess.run([sys.executable, TOOL, *args],
                          capture_output=True, text=True, check=False)


@pytest.mark.parametrize("tag, kind", [
    ("v0.21.0", "testing"),
    ("v0.21.7", "testing"),
    ("v0.22.0", "stable"),
    ("v0.22.3", "stable"),
    ("v1.3.0", "testing"),
    ("v1.0.0", "stable"),
    ("v0.0.0", "stable"),
    ("v0.1.0", "testing"),
    ("v0.65535.0", "testing"),
    ("v65535.65534.65535", "stable"),
])
def test_the_minor_number_names_the_kind(tag, kind):
    """The minor number names the kind."""
    testing = kind == "testing"
    assert rk.is_testing(tag) is testing
    assert rk.outputs(tag) == [
        f"kind={kind}",
        f"prerelease={'true' if testing else 'false'}",
        f"latest={'false' if testing else 'true'}",
    ]


def test_the_patch_number_does_not_change_the_kind():
    """The patch number does not change the kind."""
    for patch in range(0, 12):
        assert rk.is_testing(f"v0.21.{patch}")
        assert not rk.is_testing(f"v0.22.{patch}")


@pytest.mark.parametrize("tag", [
    "",
    "v",
    "0.21.0",            # no v
    "V0.21.0",
    "v0.21",             # two numbers
    "v0.21.0.1",         # four numbers
    "v0.021.0",          # leading zero
    "v00.21.0",
    "v0.21.00",
    "v0.21.0-rc0",       # rc 0 is the final release
    "v0.21.0-rc256",     # above 255
    "v0.21.0-rc01",      # leading zero
    "v0.21.0-RC1",       # upper case
    "v0.21.0rc1",        # no dash
    "v0.21.0-rc",        # no number
    "v0.21.0-rc1a",      # anything after it
    "v0.21.0-rc1 ",
    "v0.21.0-beta1",
    "v0.21.0 ",
    " v0.21.0",
    "v0.21.0\n",
    "v0.-1.0",
    "v0.2a.0",
    "v0.21.0x",
    "v65536.0.0",        # above 65535
    "v0.65536.0",
    "v0.0.65536",
    "v100000.0.0",       # 6 digits
    "v0.٢١.0",           # digits outside ASCII
])
def test_a_tag_out_of_form_is_refused(tag):
    """A tag out of form is refused."""
    with pytest.raises(ValueError):
        rk.parse(tag)
    result = run(tag)
    assert result.returncode == 1
    assert result.stdout == ""
    assert "release_kind:" in result.stderr


def test_the_command_prints_the_lines_for_github_output():
    """The command prints the lines for github output."""
    result = run("v0.21.0")
    assert result.returncode == 0
    assert result.stdout == "kind=testing\nprerelease=true\nlatest=false\n"
    result = run("v0.22.0")
    assert result.returncode == 0
    assert result.stdout == "kind=stable\nprerelease=false\nlatest=true\n"


def test_no_tag_is_exit_2():
    """No tag is exit 2."""
    assert run().returncode == 2


def test_an_older_stable_tag_is_not_marked_latest():
    """A late build of an older stable tag leaves releases/latest alone."""
    assert rk.is_latest("v0.22.0", ["v0.20.0", "v0.18.0"])
    assert rk.is_latest("v0.22.0", ["v0.22.0"])          # a retry
    assert not rk.is_latest("v0.22.0", ["v0.24.0"])
    assert not rk.is_latest("v0.22.0", ["v0.22.1"])      # a newer patch
    assert not rk.is_latest("v0.22.3", ["v1.0.0"])       # a newer major
    assert rk.is_latest("v0.22.3", ["v0.22.2", "v0.20.9"])
    assert rk.is_latest("v1.0.0", ["v0.98.0"])
    assert rk.outputs("v0.22.0", ["v0.24.0"]) == [
        "kind=stable", "prerelease=false", "latest=false"]


def test_every_full_release_counts_and_malformed_tags_do_not():
    """Every full release counts and malformed tags do not."""
    # Full releases from before the rule carry odd minor numbers (0.19.0);
    # a newer one of them keeps the latest mark as well.
    assert not rk.is_latest("v0.18.2", ["v0.19.0"])
    assert rk.is_latest("v0.20.0", ["v0.19.0", "v0.17.0"])
    assert rk.is_latest("v0.22.0", ["v9.9", "nightly", "v0.024.0", ""])
    # A testing tag is never the latest, whatever is published.
    assert not rk.is_latest("v0.21.0", [])
    assert not rk.is_latest("v0.23.0", ["v0.20.0"])


def test_the_command_compares_with_the_published_tags():
    """The command compares with the published tags."""
    result = run("v0.22.0", "v0.20.0", "v0.24.0")
    assert result.returncode == 0
    assert result.stdout == "kind=stable\nprerelease=false\nlatest=false\n"
    result = run("v0.24.0", "v0.20.0", "v0.22.0", "bogus")
    assert result.stdout == "kind=stable\nprerelease=false\nlatest=true\n"
    # The tag itself out of form fails, published tags or not.
    assert run("v0.22", "v0.20.0").returncode == 1


@pytest.mark.parametrize("tag", [
    "v0.24.0-rc1", "v0.23.19-rc2", "v1.0.0-rc255", "v0.22.4-rc10",
])
def test_an_rc_tag_is_always_a_testing_pre_release(tag):
    """An rc tag is a pre-release and never latest, even or odd minor."""
    assert rk.is_testing(tag)
    assert not rk.is_latest(tag, [])
    assert rk.outputs(tag) == [
        "kind=testing", "prerelease=true", "latest=false"]
    result = run(tag, "v0.22.0")
    assert result.returncode == 0
    assert result.stdout == "kind=testing\nprerelease=true\nlatest=false\n"


def test_an_rc_parses_with_its_number():
    """parse() gives the rc as a fourth number, 0 for a final release."""
    assert rk.parse("v0.24.0-rc1") == (0, 24, 0, 1)
    assert rk.parse("v0.24.0-rc255") == (0, 24, 0, 255)
    assert rk.parse("v0.23.18") == (0, 23, 18, 0)


def test_an_rc_orders_below_its_release_and_above_the_one_before():
    """rc1 < rc2 < rc10 < final; the patch before is below every rc."""
    order = ["v0.23.18", "v0.23.19-rc1", "v0.23.19", "v0.24.0-rc1",
             "v0.24.0-rc2", "v0.24.0-rc10", "v0.24.0", "v0.24.1-rc1",
             "v0.24.1", "v1.0.0-rc1", "v1.0.0"]
    keys = [rk.order_key(t) for t in order]
    assert keys == sorted(keys)
    assert len(set(keys)) == len(keys)
    assert sorted(reversed(order), key=rk.order_key) == order


def test_a_published_rc_does_not_hold_back_the_latest_mark():
    """The final release is latest over its own rc and over older finals."""
    assert rk.is_latest("v0.24.0", ["v0.24.0-rc1", "v0.22.4"])
    assert not rk.is_latest("v0.22.4", ["v0.24.0-rc1", "v0.24.0"])
    # An rc of a higher version, were it ever a full release, outranks.
    assert not rk.is_latest("v0.24.0", ["v0.24.1-rc1"])
