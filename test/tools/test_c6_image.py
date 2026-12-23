"""c6_image.py: what it holds the C6 radio's image to.

The pinned version, the slot, the sdkconfig's needs, the panel's settings
of firmware/c6/sdkconfig.rcbench, the rcbench build written into the
slave's version answer, the image's own checks, the lock file's paths and
pins, and prepare and check end to end on a fake component and build.

SPDX-License-Identifier: MIT
"""

import struct

import pytest

import c6_image as c6

PIN_YML = """dependencies:
  espressif/esp_wifi_remote:
    version: "==1.6.5"
  espressif/esp_hosted:
    version: "==2.13.0"
"""

GOOD_SDK = "\n".join(f"{k}={v}" for k, v in c6.NEEDED.items()) + "\n"

LOCK = """dependencies:
  cmd_system:
    dependencies: []
    source:
      path: ${IDF_PATH}/examples/system/console/advanced/components/cmd_system
      type: local
    version: '*'
  espressif/iperf:
    component_hash: aa11
    dependencies:
    - name: idf
      require: private
      version: '>=4.3'
    source:
      registry_url: https://components.espressif.com/
      type: service
    version: 0.1.4
  idf:
    source:
      type: idf
    version: 6.1.0
direct_dependencies:
- cmd_system
- espressif/iperf
manifest_hash: 00
target: esp32c6
version: 3.0.0
"""


def image(chip=c6.CHIP_ESP32C6, version="2.13.0", project="network_adapter",
          hashed=1, size=4096, kind=None):
    """An app image's head: header, one segment header, the descriptor.

    Args:
        chip: Chip ID at offset 12.
        version: Descriptor version text.
        project: Descriptor project name.
        hashed: Hash-appended flag.
        size: Total bytes.
        kind: The role's BLEOTA_KIND_* after the descriptor; None for none.

    Returns:
        The image's bytes.
    """
    b = bytearray(size)
    b[0] = c6.IMAGE_MAGIC
    b[1] = 1
    struct.pack_into("<H", b, 12, chip)
    b[23] = hashed
    struct.pack_into("<I", b, 32, c6.DESC_MAGIC)
    b[48:48 + len(version)] = version.encode()
    b[80:80 + len(project)] = project.encode()
    if kind is not None:
        struct.pack_into("<IBB", b, c6.ROLE_OFFSET, c6.ROLE_MAGIC, kind,
                         c6.ROLE_PROTO)
    return bytes(b)


def test_the_pin_is_the_exact_esp_hosted_version():
    """The pin is the exact esp hosted version."""
    assert c6.pinned_version(PIN_YML) == "2.13.0"
    with pytest.raises(c6.C6Error):
        c6.pinned_version(PIN_YML.replace("==2.13.0", "^2.13.0"))
    yml = "description: x\nversion: 2.13.0\n"
    assert c6.component_version(yml) == "2.13.0"
    with pytest.raises(c6.C6Error):
        c6.component_version("description: x\n")


def test_the_slot_is_ota_0_in_k_m_or_hex():
    """The slot is ota 0 in k m or hex."""
    csv = "nvs, data, nvs, 0x9000, 16K,\nota_0, app, ota_0, 0x10000, 1920K,\n"
    assert c6.slot_bytes(csv) == 1920 * 1024
    assert c6.slot_bytes(csv.replace("1920K", "2M")) == 2 * 1024 * 1024
    assert c6.slot_bytes(csv.replace("1920K", "0x1E0000")) == 0x1E0000
    with pytest.raises(c6.C6Error):
        c6.slot_bytes("nvs, data, nvs, 0x9000, 16K,\n")
    with pytest.raises(c6.C6Error):
        c6.slot_bytes(csv.replace("1920K", "lots"))


def test_the_sdkconfig_names_what_it_lacks():
    """The sdkconfig names what it lacks."""
    assert c6.sdkconfig_missing(GOOD_SDK) == []
    sdk = GOOD_SDK.replace("CONFIG_BT_LE_HCI_INTERFACE_USE_RAM=y",
                           "# CONFIG_BT_LE_HCI_INTERFACE_USE_RAM is not set")
    assert c6.sdkconfig_missing(sdk) == [
        "CONFIG_BT_LE_HCI_INTERFACE_USE_RAM=y"]
    assert len(c6.sdkconfig_missing("")) == len(c6.NEEDED)
    three = GOOD_SDK.replace("CONFIG_BT_LE_MAX_CONNECTIONS=8",
                             "CONFIG_BT_LE_MAX_CONNECTIONS=3")
    assert c6.sdkconfig_missing(three) == ["CONFIG_BT_LE_MAX_CONNECTIONS=8"]


def test_the_committed_settings_are_held_by_needed():
    """Every line of firmware/c6/sdkconfig.rcbench is a NEEDED setting."""
    have = c6.settings_of(c6.RCBENCH.read_text())
    assert have == {"CONFIG_BT_LE_MAX_CONNECTIONS": "8",
                    "CONFIG_BT_LE_LL_CFG_FEAT_LE_ENCRYPTION": "y"}
    for k, v in have.items():
        assert c6.NEEDED[k] == v
    block = c6.rcbench_defaults(c6.RCBENCH.read_text())
    assert block.startswith("\n# tools/c6_image.py: firmware/c6/"
                            "sdkconfig.rcbench\n")
    with pytest.raises(c6.C6Error, match="CONFIG_BT_LE_MAX_CONNECTIONS=4"):
        c6.rcbench_defaults("CONFIG_BT_LE_MAX_CONNECTIONS=4\n")
    with pytest.raises(c6.C6Error, match="CONFIG_X"):
        c6.rcbench_defaults("CONFIG_X=y\n")
    assert c6.settings_of("# a comment\nCONFIG_B=1\nCONFIG_B=2\n"
                          ) == {"CONFIG_B": "2"}


def test_a_setting_that_is_not_set_reads_as_n():
    """Kconfig's "# CONFIG_X is not set" is CONFIG_X=n, also to the guard."""
    assert c6.settings_of("# CONFIG_A is not set\nCONFIG_B=y\n") == {
        "CONFIG_A": "n", "CONFIG_B": "y"}
    assert c6.settings_of("CONFIG_A=y\n# CONFIG_A is not set\n") == {
        "CONFIG_A": "n"}
    with pytest.raises(c6.C6Error, match="CONFIG_BT_ENABLED=n"):
        c6.rcbench_defaults("# CONFIG_BT_ENABLED is not set\n")
    sdk = GOOD_SDK.replace("CONFIG_BT_ENABLED=y",
                           "# CONFIG_BT_ENABLED is not set")
    assert c6.sdkconfig_missing(sdk) == ["CONFIG_BT_ENABLED=y"]


def test_the_image_must_be_the_pinned_c6_build_inside_the_slot():
    """The image must be the pinned c6 build inside the slot."""
    c6.check_image(image(), "2.13.0", 4096)
    for bad in (image(chip=0x0012), image(version="2.12.3"),
                image(project="rcbench-panel"), image(hashed=0)):
        with pytest.raises(c6.C6Error):
            c6.check_image(bad, "2.13.0", 4096)
    with pytest.raises(c6.C6Error):
        c6.check_image(image(size=4097), "2.13.0", 4096)
    with pytest.raises(c6.C6Error):
        c6.check_image(b"\0" * 400, "2.13.0", 4096)
    head = bytearray(image())
    struct.pack_into("<I", head, 32, 0)
    with pytest.raises(c6.C6Error):
        c6.check_image(bytes(head), "2.13.0", 4096)


def test_the_lock_takes_this_machines_idf_path(tmp_path):
    """The lock takes this machines idf path."""
    out = tmp_path / "proj"
    out.mkdir()
    idf = tmp_path / "idf"
    text = c6.lock_for(LOCK, out, str(idf))
    assert "${IDF_PATH}" not in text
    assert "path: ../idf/examples/system/console/advanced/components/" \
           "cmd_system\n" in text
    with pytest.raises(c6.C6Error):
        c6.lock_for(LOCK, out, "")


def test_the_pins_leave_out_local_paths_and_hold_versions_and_hashes():
    """The pins leave out local paths and hold versions and hashes."""
    pins = c6.lock_pins(LOCK)
    assert pins == {"espressif/iperf": ("0.1.4", "aa11"),
                    "idf": ("6.1.0", "")}
    moved = LOCK.replace("version: 0.1.4", "version: 0.1.5")
    assert c6.lock_pins(moved) != pins
    rehashed = LOCK.replace("aa11", "bb22")
    assert c6.lock_pins(rehashed) != pins
    other_path = LOCK.replace("${IDF_PATH}", "../../../opt/esp/idf")
    assert c6.lock_pins(other_path) == pins


CONTROL = """	resp_payload->patch1     = PROJECT_VERSION_PATCH_1;
	resp_payload->revision   = -1;
	resp_payload->prerelease = -1;
	resp_payload->build      = -1;
"""


def test_the_build_is_fw_c6_builds_and_the_tree_names_one():
    """FW_C6_BUILD is read from fw_c6.h; none or 0 is refused."""
    assert c6.c6_build("#define FW_C6_BUILD        7\n") == 7
    assert c6.c6_build(c6.FW_C6_H.read_text()) >= 1
    for bad in ("", "#define FW_C6_BUILD 0\n", "#define FW_C6_BUILDX 3\n"):
        with pytest.raises(c6.C6Error):
            c6.c6_build(bad)


def test_the_patch_sets_the_one_build_answer_and_nothing_else():
    """The one build line answers the build; revision and prerelease stay."""
    out = c6.patch_build(CONTROL, 3)
    assert "resp_payload->build      = 3;" in out
    assert out.count("= -1;") == 2
    assert c6.build_of(out) == 3
    assert c6.build_of(CONTROL) == -1


def test_the_patch_refuses_no_line_two_lines_or_a_set_build():
    """A slave whose answer is not the one -1 line is not patched."""
    for bad in ("", CONTROL + CONTROL, c6.patch_build(CONTROL, 1)):
        with pytest.raises(c6.C6Error):
            c6.patch_build(bad, 2)
    with pytest.raises(c6.C6Error):
        c6.build_of(CONTROL + CONTROL)


@pytest.fixture
def tree(tmp_path, monkeypatch):
    """A component, the panel's pin and the committed lock in tmp_path.

    Args:
        tmp_path: pytest's folder.
        monkeypatch: pytest's patcher.

    Returns:
        (component folder, project folder, build folder, dest folder).
    """
    comp = tmp_path / "esp_hosted"
    (comp / "slave" / "main").mkdir(parents=True)
    (comp / "idf_component.yml").write_text("version: 2.13.0\n")
    (comp / "slave" / "CMakeLists.txt").write_text(
        "project(network_adapter)\n")
    (comp / "slave" / "partitions.esp32c6.csv").write_text(
        "ota_0, app, ota_0, 0x10000, 1920K,\n")
    (comp / "slave" / c6.TARGET_DEFAULTS).write_text(
        "CONFIG_BT_ENABLED=y\n")
    (comp / "slave" / c6.SLAVE_CONTROL).write_text(CONTROL)
    rcbench = tmp_path / "sdkconfig.rcbench"
    rcbench.write_text("# the panel's\nCONFIG_BT_LE_MAX_CONNECTIONS=8\n")
    monkeypatch.setattr(c6, "RCBENCH", rcbench)
    pin = tmp_path / "idf_component.yml"
    pin.write_text(PIN_YML)
    lock = tmp_path / "dependencies.lock"
    lock.write_text(LOCK)
    monkeypatch.setattr(c6, "PIN", pin)
    monkeypatch.setattr(c6, "LOCK", lock)
    monkeypatch.setenv("IDF_PATH", str(tmp_path / "idf"))
    return comp, tmp_path / "proj", tmp_path / "build", tmp_path / "dist"


def test_prepare_and_check_name_the_images(tree):
    """Prepare and check name the images."""
    comp, proj, build, dist = tree
    assert c6.main(["prepare", str(comp), str(proj)]) == 0
    assert (proj / "CMakeLists.txt").is_file()
    defaults = c6.settings_of((proj / c6.TARGET_DEFAULTS).read_text())
    assert defaults == {"CONFIG_BT_ENABLED": "y",
                        "CONFIG_BT_LE_MAX_CONNECTIONS": "8"}
    assert (comp / "slave" / c6.TARGET_DEFAULTS).read_text() == \
        "CONFIG_BT_ENABLED=y\n"
    (proj / "sdkconfig").write_text(GOOD_SDK)
    build.mkdir()
    (build / c6.IMAGE).write_bytes(image())
    (build / c6.MERGED).write_bytes(b"\xff" * 70000)
    want = c6.c6_build(c6.FW_C6_H.read_text())
    assert c6.build_of((proj / c6.SLAVE_CONTROL).read_text()) == want
    assert c6.build_of((comp / "slave" / c6.SLAVE_CONTROL).read_text()) == -1
    lines = c6.check(proj, build, dist)
    assert lines[0].startswith(f"rcbench-c6-2.13.0.bin: rcbench build {want}, "
                               "4096 bytes of a 1966080-byte slot, 0.2%, "
                               "sha256 ")
    assert (dist / "rcbench-c6-2.13.0.bin").read_bytes() == image()
    assert (dist / "rcbench-c6-merged-2.13.0.bin").stat().st_size == 70000
    assert c6.main(["check", str(proj), str(build), str(dist)]) == 0


def test_prepare_refuses_another_version_or_no_slave(tree):
    """Prepare refuses another version or no slave."""
    comp, proj, _, _ = tree
    (comp / "idf_component.yml").write_text("version: 2.12.3\n")
    assert c6.main(["prepare", str(comp), str(proj)]) == 1
    (comp / "idf_component.yml").write_text("version: 2.13.0\n")
    (comp / "slave" / c6.SLAVE_CONTROL).write_text("")
    assert c6.main(["prepare", str(comp), str(proj)]) == 1
    assert not proj.exists()
    (comp / "slave" / c6.SLAVE_CONTROL).write_text(CONTROL)
    (comp / "slave" / "CMakeLists.txt").unlink()
    with pytest.raises(c6.C6Error):
        c6.prepare(comp, proj)


def test_prepare_writes_the_settings_without_target_defaults(tree):
    """A slave without target defaults gets them from the settings."""
    comp, proj, _, _ = tree
    (comp / "slave" / c6.TARGET_DEFAULTS).unlink()
    c6.prepare(comp, proj)
    assert c6.settings_of((proj / c6.TARGET_DEFAULTS).read_text()) == {
        "CONFIG_BT_LE_MAX_CONNECTIONS": "8"}


def test_prepare_refuses_a_setting_needed_does_not_hold(tree):
    """Prepare refuses a setting that check would not hold."""
    comp, proj, _, _ = tree
    c6.RCBENCH.write_text("CONFIG_BT_LE_MAX_CONNECTIONS=9\n")
    assert c6.main(["prepare", str(comp), str(proj)]) == 1
    assert not proj.exists()


def test_check_fails_on_a_moved_pin_a_missing_setting_or_no_image(tree):
    """Check fails on a moved pin a missing setting or no image."""
    comp, proj, build, dist = tree
    c6.prepare(comp, proj)
    (proj / "sdkconfig").write_text(GOOD_SDK)
    build.mkdir()
    (build / c6.IMAGE).write_bytes(image())
    lock = proj / "dependencies.lock"
    good = lock.read_text()
    lock.write_text(good.replace("version: 0.1.4", "version: 0.1.5"))
    with pytest.raises(c6.C6Error, match="espressif/iperf"):
        c6.check(proj, build, dist)
    lock.write_text(good)
    (proj / "sdkconfig").write_text(GOOD_SDK.replace("CONFIG_BT_ENABLED=y",
                                                     ""))
    with pytest.raises(c6.C6Error, match="CONFIG_BT_ENABLED"):
        c6.check(proj, build, dist)
    (proj / "sdkconfig").write_text(GOOD_SDK)
    control = proj / c6.SLAVE_CONTROL
    patched = control.read_text()
    control.write_text(CONTROL)
    with pytest.raises(c6.C6Error, match="answers build -1"):
        c6.check(proj, build, dist)
    control.write_text(patched)
    (build / c6.IMAGE).unlink()
    assert c6.main(["check", str(proj), str(build), str(dist)]) == 1


def test_a_device_image_must_be_its_roles_build_inside_its_slot():
    """A device image is held to its role's chip, project and slot."""
    dial = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-dial", kind=1)
    assert "dial 0.23.12: 4096 bytes" in c6.check_device(
        "dial", dial, "0.23.12", 4096)
    for bad in (image(chip=c6.CHIP_ESP32C6, version="0.23.12",
                      project="rcbench-dial"),
                image(chip=c6.CHIP_ESP32S3, version="0.23.11",
                      project="rcbench-dial"),
                image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                      project="rcbench-node"),
                image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                      project="rcbench-dial", hashed=0, kind=1),
                image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                      project="rcbench-dial"),
                image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                      project="rcbench-dial", kind=2),
                image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                      project="rcbench-dial", kind=1)[:290]):
        with pytest.raises(c6.C6Error):
            c6.check_device("dial", bad, "0.23.12", 4096)
    with pytest.raises(c6.C6Error):
        c6.check_device("dial", dial, "0.23.12", 4095)
    with pytest.raises(c6.C6Error):
        c6.check_device("knob", dial, "0.23.12", 4096)


def test_a_node_image_must_carry_its_own_role():
    """Both C6 images carry the balance role; the kind names the image."""
    def marked(kind):
        img = bytearray(image(version="0.23.12", project="rcbench-node",
                              kind=kind))
        img[1000:1000 + len(c6.BAL_MARK)] = c6.BAL_MARK
        return bytes(img)
    pwr = marked(2)
    bal = marked(3)
    c6.check_device("node-pwr", pwr, "0.23.12", 4096)
    c6.check_device("node-bal", bal, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="role is kind 3"):
        c6.check_device("node-pwr", bal, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="role is kind 2"):
        c6.check_device("node-bal", pwr, "0.23.12", 4096)
    # A C6 image without the balance role: refused by either name.
    bare = image(version="0.23.12", project="rcbench-node", kind=2)
    with pytest.raises(c6.C6Error, match="other node role"):
        c6.check_device("node-pwr", bare, "0.23.12", 4096)


def test_the_display_node_image_and_the_c6_power_image_do_not_cross():
    """The S3 power image passes as node-display only, the C6 one not."""
    s3 = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
               project="rcbench-node", kind=4)
    pwr = image(version="0.23.12", project="rcbench-node", kind=2)
    assert "node-display 0.23.12" in c6.check_device(
        "node-display", s3, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="chip"):
        c6.check_device("node-pwr", s3, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="chip"):
        c6.check_device("node-display", pwr, "0.23.12", 4096)
    # The S3 chip with the C6 power node's kind: refused by the role.
    s3_kind2 = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                     project="rcbench-node", kind=2)
    with pytest.raises(c6.C6Error, match="role is kind 2"):
        c6.check_device("node-display", s3_kind2, "0.23.12", 4096)


def test_an_image_of_the_discontinued_c6147_is_refused():
    """Kind 7, the C6-1.47's in older releases, passes as no role."""
    c6147 = image(version="0.23.12", project="rcbench-node", kind=7)
    assert 7 not in [row[4] for row in c6.DEVICES.values()]
    for role in ("node-pwr", "node-bal"):
        with pytest.raises(c6.C6Error):
            c6.check_device(role, c6147, "0.23.12", 4096)


def test_the_ws185_node_image_passes_as_its_own_role_only():
    """The 1.85's image is kind 6 on the S3 and carries no balance role."""
    ws = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
               project="rcbench-node", kind=6)
    assert "node-ws185 0.23.12" in c6.check_device(
        "node-ws185", ws, "0.23.12", 4096)
    # The display node's kind and the ESP32-C6 are other images.
    disp = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-node", kind=4)
    with pytest.raises(c6.C6Error, match="role is kind 4"):
        c6.check_device("node-ws185", disp, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="role is kind 6"):
        c6.check_device("node-display", ws, "0.23.12", 4096)
    other = image(version="0.23.12", project="rcbench-node", kind=6)
    with pytest.raises(c6.C6Error, match="chip"):
        c6.check_device("node-ws185", other, "0.23.12", 4096)
    dial = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-dial", kind=6)
    with pytest.raises(c6.C6Error, match="project"):
        c6.check_device("node-ws185", dial, "0.23.12", 4096)
    # The balance role's text in it: refused.
    img = bytearray(ws)
    img[1000:1000 + len(c6.BAL_MARK)] = c6.BAL_MARK
    with pytest.raises(c6.C6Error, match="other node role"):
        c6.check_device("node-ws185", bytes(img), "0.23.12", 4096)


def test_the_ws169_node_image_passes_as_its_own_role_only():
    """The 1.69's image is kind 8 on the S3 and carries no balance role."""
    ws = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
               project="rcbench-node", kind=8)
    assert "node-ws169 0.23.12" in c6.check_device(
        "node-ws169", ws, "0.23.12", 4096)
    # Not the 1.85's image, nor the 1.85 this one.
    with pytest.raises(c6.C6Error, match="role is kind 8"):
        c6.check_device("node-ws185", ws, "0.23.12", 4096)
    # The display node's kind and the ESP32-C6 are other images.
    disp = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-node", kind=4)
    with pytest.raises(c6.C6Error, match="role is kind 4"):
        c6.check_device("node-ws169", disp, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="role is kind 8"):
        c6.check_device("node-display", ws, "0.23.12", 4096)
    other = image(version="0.23.12", project="rcbench-node", kind=8)
    with pytest.raises(c6.C6Error, match="chip"):
        c6.check_device("node-ws169", other, "0.23.12", 4096)
    dial = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-dial", kind=8)
    with pytest.raises(c6.C6Error, match="project"):
        c6.check_device("node-ws169", dial, "0.23.12", 4096)
    # The balance role's text in it: refused.
    img = bytearray(ws)
    img[1000:1000 + len(c6.BAL_MARK)] = c6.BAL_MARK
    with pytest.raises(c6.C6Error, match="other node role"):
        c6.check_device("node-ws169", bytes(img), "0.23.12", 4096)


def test_the_two_dial_boards_images_do_not_cross():
    """The M5Stack Dial's and the K518's images pass as their own role only."""
    m5 = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
               project="rcbench-dial", kind=1)
    k518 = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-dial", kind=5)
    assert "dial-k518 0.23.12" in c6.check_device(
        "dial-k518", k518, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="role is kind 1"):
        c6.check_device("dial-k518", m5, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="role is kind 5"):
        c6.check_device("dial", k518, "0.23.12", 4096)


def test_the_tree_version_and_the_device_call(tmp_path, capsys):
    """The version comes from rcbench_version.h; device checks a file."""
    head = ("#define RCBENCH_VERSION_MAJOR 1\n"
            "#define RCBENCH_VERSION_MINOR 22\n"
            "#define RCBENCH_VERSION_PATCH 3\n")
    assert c6.tree_version(head + "#define RCBENCH_VERSION_RC 0\n") == "1.22.3"
    assert c6.tree_version(head + "#define RCBENCH_VERSION_RC 1\n") \
        == "1.22.3-rc1"
    assert c6.tree_version(head + "#define RCBENCH_VERSION_RC 255\n") \
        == "1.22.3-rc255"
    with pytest.raises(c6.C6Error, match="over 255"):
        c6.tree_version(head + "#define RCBENCH_VERSION_RC 256\n")
    with pytest.raises(c6.C6Error, match="RCBENCH_VERSION_RC"):
        c6.tree_version(head)
    with pytest.raises(c6.C6Error):
        c6.tree_version("#define RCBENCH_VERSION_MAJOR 1\n")
    want = c6.tree_version(c6.VERSION_H.read_text())
    f = tmp_path / "rcbench-dial.bin"
    f.write_bytes(image(chip=c6.CHIP_ESP32S3, version=want,
                        project="rcbench-dial", kind=1))
    assert c6.main(["device", "dial", str(f)]) == 0
    assert "dial " + want in capsys.readouterr().out
    assert c6.main(["device", "dial", str(tmp_path / "none.bin")]) == 1
    assert c6.main(["device", "knob", str(f)]) == 1
    assert c6.main(["version"]) == 0
    assert capsys.readouterr().out == want + "\n"


def test_a_wrong_call_prints_the_usage():
    """A wrong call prints the usage."""
    assert c6.main([]) == 2
    assert c6.main(["build", "x"]) == 2


def test_the_servo_node_image_needs_its_record_of_kind_0():
    """The servo node's record names kind 0; no record is refused."""
    srv = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                project="rcbench-node", kind=0)
    assert "node-srv 0.23.12" in c6.check_device(
        "node-srv", srv, "0.23.12", 4096)
    # The record the servo build lost: nothing after the descriptor.
    bare = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-node")
    with pytest.raises(c6.C6Error, match="no role"):
        c6.check_device("node-srv", bare, "0.23.12", 4096)
    # The display node's image is not the servo node's, nor the reverse.
    disp = image(chip=c6.CHIP_ESP32S3, version="0.23.12",
                 project="rcbench-node", kind=4)
    with pytest.raises(c6.C6Error, match="role is kind 4"):
        c6.check_device("node-srv", disp, "0.23.12", 4096)
    with pytest.raises(c6.C6Error, match="role is kind 0"):
        c6.check_device("node-display", srv, "0.23.12", 4096)
