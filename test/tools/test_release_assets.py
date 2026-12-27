"""release.yml publishes every device image a panel downloads for an update.

A panel names the application image of a wireless device after the
prefixes of shared/devupd/devimg.c (`rcbench-<device>-<version>.bin`) and
takes it only with its line in SHA256SUMS and, from the stable release
that enforces it, with its `.sig`.  These cases read the prefixes from
devimg.c and the `cp` lines of release.yml's Package step, and fail when
a prefix's application image or its signature is not copied into dist/.

SPDX-License-Identifier: MIT
"""

import fnmatch
import pathlib
import re

import pytest

ROOT = pathlib.Path(__file__).resolve().parents[2]
DEVIMG = ROOT / "shared" / "devupd" / "devimg.c"
RELEASE = ROOT / ".github" / "workflows" / "release.yml"

# The build artifact each image comes in: dial.yml uploads "dial" and
# "dial-k518", node.yml "node", c6.yml "c6".
ARTIFACT = {
    "rcbench-c6-": "c6",
    "rcbench-dial-": "dial",
    "rcbench-dial-k518-": "dial-k518",
}
# The C6 radio's image is named for its esp_hosted version.
C6_VERSION = "2.13.0"
VERSION = "0.24.0-rc2"


def devimg_prefixes(text: str) -> list[str]:
    """The file name prefixes of devimg.c's image table, in table order."""
    table = re.search(r"k_fact\[DEVIMG_COUNT\]\s*=\s*\{(.*?)\n\};", text,
                      re.S)
    assert table, "devimg.c: no k_fact table"
    return re.findall(r'\{\s*"(rcbench-[a-z0-9-]+-)"', table.group(1))


def package_sources(text: str) -> list[str]:
    """The source globs of every `cp` in release.yml's Package step."""
    step = re.search(r"- name: Package\n(.*?)\n      - name: ", text, re.S)
    assert step, "release.yml: no Package step"
    body = re.sub(r"\\\n\s*", " ", step.group(1))
    sources = []
    for line in body.splitlines():
        words = line.split()
        if words[:1] != ["cp"]:
            continue
        sources.extend(w.strip('"') for w in words[1:-1])
    return sources


def shipped(sources: list[str], artifact: str, name: str) -> bool:
    """Whether a `cp` copies artifacts/<artifact>/<name> into dist/."""
    want = f"artifacts/{artifact}/{name}"
    return any(fnmatch.fnmatchcase(want, s) for s in sources)


def app_name(prefix: str) -> str:
    """The application image a panel downloads for a devimg prefix."""
    return prefix + (C6_VERSION if prefix == "rcbench-c6-" else VERSION) \
        + ".bin"


def test_prefixes_read():
    """The table names the eight wireless devices' images."""
    p = devimg_prefixes(DEVIMG.read_text())
    assert p[:2] == ["rcbench-c6-", "rcbench-dial-"]
    assert "rcbench-node-ws185-" in p and "rcbench-dial-k518-" in p
    assert "rcbench-node-ws169-" in p
    assert len(p) == 8


@pytest.mark.parametrize("prefix", devimg_prefixes(DEVIMG.read_text()))
def test_release_ships_each_devimg_image(prefix):
    """Each devimg image and its .sig reach dist/, so SHA256SUMS lists it."""
    sources = package_sources(RELEASE.read_text())
    artifact = ARTIFACT.get(prefix, "node")
    name = app_name(prefix)
    assert shipped(sources, artifact, name), \
        f"release.yml does not publish {name}"
    assert shipped(sources, artifact, name + ".sig"), \
        f"release.yml does not publish {name}.sig"


def test_dial_glob_takes_no_other_board():
    """The Dial's glob does not stand in for the K518's image."""
    sources = package_sources(RELEASE.read_text())
    dial = [s for s in sources if s.startswith("artifacts/dial/")]
    assert not any(fnmatch.fnmatchcase(
        "artifacts/dial/rcbench-dial-k518-0.24.0-rc2.bin", s) for s in dial)


@pytest.mark.parametrize("artifact, image", [
    ("dial", "rcbench-dial"), ("dial-k518", "rcbench-dial-k518")])
def test_release_ships_no_hooks_build(artifact, image):
    """The merged image is published, the build with the hooks is not."""
    sources = package_sources(RELEASE.read_text())
    for tail in (f"{VERSION}.bin", f"{VERSION}.bin.sig"):
        assert shipped(sources, artifact, f"{image}-merged-{tail}")
        assert not shipped(sources, artifact, f"{image}-hooks-merged-{tail}")


def test_a_missing_image_fails():
    """A Package step without the 1.85 node's image is caught."""
    text = ("      - name: Package\n        run: |\n"
            "          cp artifacts/node/rcbench-node-pwr-*.bin dist/\n"
            "      - name: Next\n")
    sources = package_sources(text)
    assert shipped(sources, "node", app_name("rcbench-node-pwr-"))
    assert not shipped(sources, "node", app_name("rcbench-node-ws185-"))


def device_role(prefix: str) -> str:
    """The `tools/c6_image.py device` role of a devimg prefix."""
    return prefix.removeprefix("rcbench-").removesuffix("-")


@pytest.mark.parametrize(
    "prefix", [p for p in devimg_prefixes(DEVIMG.read_text())
               if p != "rcbench-c6-"])
def test_release_checks_each_device_image_against_its_role(prefix):
    """release.yml runs `c6_image.py device <role>` on each devimg image."""
    text = re.sub(r"\\\n\s*", " ", RELEASE.read_text())
    role = device_role(prefix)
    pattern = (rf"tools/c6_image\.py device {re.escape(role)} "
               rf".{{0,40}}{re.escape(prefix)}")
    assert re.search(pattern, text), \
        f"release.yml does not check {prefix} with c6_image.py"
