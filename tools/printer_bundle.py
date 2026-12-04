"""Write and check the printer files' bundle of a release.

A release carries every file of protocols/printers/ in one text asset,
rcbench-printers-vX.Y.Z.txt, signed as the images are
(tools/sign_images.sh).  The panel reads it with prnb_read()
(shared/prnfiles/include/prn_bundle.h); this module writes it and holds a
written bundle to the same rules:

    rcbench printers, bundle 1, release v0.24.0
    file supvan-t50m-pro 1 4089 <SHA-256 of the file, 64 hex digits>
    begin supvan-t50m-pro
    <the file's bytes>
    end-file
    end-bundle

tools/printer_files.py --bundle OUT --version vX.Y.Z FILE... writes one;
tools/printer_files.py --check-bundle --version vX.Y.Z BUNDLE checks one.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import hashlib
import pathlib
import re

FORMAT = 1
BYTES_MAX = 65536
FILES_MAX = 16
LINE_MAX = 127
FILE_MAX = 8192
HEAD = "rcbench printers, bundle {fmt}, release {ver}"
ID_RE = re.compile(r"[a-z0-9-]{1,23}")
VER_RE = re.compile(r"v(0|[1-9][0-9]{0,4})\.(0|[1-9][0-9]{0,4})"
                    r"\.(0|[1-9][0-9]{0,4})(?:-rc([1-9][0-9]{0,2}))?")
FILE_RE = re.compile(r"file ([a-z0-9-]{1,23}) ([1-9][0-9]{0,4}) "
                     r"([1-9][0-9]{0,4}) ([0-9a-f]{64})")


class BundleError(Exception):
    """A rule of the bundle broken: the code B01 to B12 and the line."""

    def __init__(self, code: int, line: int, what: str,
                 perr: tuple[int, int] = (0, 0)) -> None:
        """Name the rule.

        Args:
            code: prnb_err_t's value.
            line: the bundle's line, from 1; 0 for the whole.
            what: the rule in words.
            perr: for B10, the file reader's code and line.
        """
        super().__init__(f"B{code:02d} line {line}: {what}")
        self.code = code
        self.line = line
        self.perr = perr


def asset_name(version: str) -> str:
    """The asset name of a release's bundle.

    Args:
        version: the tag, vMAJOR.MINOR.PATCH.

    Returns:
        rcbench-printers-<tag>.txt.
    """
    return f"rcbench-printers-{version}.txt"


def build(files: list[pathlib.Path], version: str, parse) -> bytes:
    """Write a bundle of printer files.

    Args:
        files: the files, written in the order of their ids.
        version: the release tag, vMAJOR.MINOR.PATCH.
        parse: printer_files.parse, the file reader.

    Returns:
        The bundle's bytes.

    Raises:
        ValueError: a tag out of form, a file the reader refuses, one
            that does not end in a line end, an id twice, over 16 files, or
            a bundle over 65,536 bytes.
    """
    m = VER_RE.fullmatch(version)
    if (m is None or any(int(p) > 65535 for p in m.groups()[:3])
            or (m.group(4) is not None and int(m.group(4)) > 255)):
        raise ValueError(f"tag {version!r} is not vMAJOR.MINOR.PATCH[-rcN]")
    if not files or len(files) > FILES_MAX:
        raise ValueError(f"{len(files)} files: 1 to {FILES_MAX} fit")
    items = []
    for path in files:
        data = path.read_bytes()
        spec, code, line = parse(data, path.name)
        if spec is None:
            raise ValueError(f"{path}: E{code:02d} line {line}")
        if not data.endswith(b"\n"):
            raise ValueError(f"{path}: does not end in a line end")
        items.append((spec.id, spec.version, data))
    items.sort(key=lambda t: t[0].encode())
    ids = [t[0] for t in items]
    if len(set(ids)) != len(ids):
        raise ValueError("an id on two files")
    out = [HEAD.format(fmt=FORMAT, ver=version).encode() + b"\n"]
    for fid, ver, data in items:
        sha = hashlib.sha256(data).hexdigest()
        out.append(f"file {fid} {ver} {len(data)} {sha}\n".encode())
    for fid, _ver, data in items:
        out.append(f"begin {fid}\n".encode() + data + b"end-file\n")
    out.append(b"end-bundle\n")
    blob = b"".join(out)
    if len(blob) > BYTES_MAX:
        raise ValueError(f"bundle of {len(blob)} bytes: {BYTES_MAX} fit")
    return blob


class _Lines:
    """The bundle's own lines, in turn (rd_t)."""

    def __init__(self, data: bytes) -> None:
        """Start at the first byte.

        Args:
            data: the bundle.
        """
        self.data = data
        self.pos = 0
        self.line = 0

    def next(self) -> str | None:
        """The next line of the bundle's own.

        Returns:
            The line without its LF, or None at the end or for a line out
            of form (over 127 bytes, no LF, a byte outside 0x20 to 0x7E).
        """
        if self.pos >= len(self.data):
            return None
        eol = self.data.find(b"\n", self.pos)
        if eol < 0:
            return None
        raw = self.data[self.pos:eol]
        if len(raw) > LINE_MAX or any(not 0x20 <= c <= 0x7E for c in raw):
            return None
        self.pos = eol + 1
        self.line += 1
        return raw.decode("ascii")


def _blocks(rd: _Lines, line: str | None, index: list, parse) -> list:
    """Each block in turn, as blocks() in prn_bundle.c.

    Args:
        rd: the reader, past the `file` lines.
        line: the line taken after them.
        index: (id, version, length, sha) of each `file` line.
        parse: printer_files.parse.

    Returns:
        (id, version, offset, bytes) of each file.

    Raises:
        BundleError: the first rule broken.
    """
    files = []
    for fid, ver, length, sha in index:
        if line != f"begin {fid}":
            raise BundleError(7, rd.line + (0 if line is not None else 1),
                              f"no 'begin {fid}'")
        at = rd.line + 1
        end = rd.pos + length
        data = rd.data[rd.pos:end]
        if (len(data) != length or not data.endswith(b"\n")
                or rd.data[end:end + 9] != b"end-file\n"):
            raise BundleError(8, at, f"{fid}: the block is out of form")
        if hashlib.sha256(data).hexdigest() != sha:
            raise BundleError(9, at, f"{fid}: SHA-256 differs")
        spec, code, eline = parse(data, f"{fid}.prn")
        if spec is None:
            raise BundleError(10, at, f"{fid}: E{code:02d} line {eline}",
                              (code, eline))
        if spec.version != ver:
            raise BundleError(11, at, f"{fid}: version {spec.version}, "
                              f"line says {ver}")
        files.append((fid, ver, rd.pos, data))
        rd.line += data.count(b"\n") + 1
        rd.pos = end + 9
        line = rd.next()
    if line != "end-bundle" or rd.pos != len(rd.data):
        raise BundleError(12, rd.line + (0 if line is not None else 1),
                          "no 'end-bundle' at the end")
    return files


def read(data: bytes, version: str, parse) -> list:
    """Read a bundle by the rules prnb_read() holds it to.

    Args:
        data: the bundle.
        version: the release it must name.
        parse: printer_files.parse.

    Returns:
        (id, version, offset, bytes) of each file.

    Raises:
        BundleError: the first rule broken, with prnb_err_t's code.
    """
    if not data or len(data) > BYTES_MAX:
        raise BundleError(1, 0, f"{len(data)} bytes: 1 to {BYTES_MAX} fit")
    rd = _Lines(data)
    head = rd.next()
    prefix = f"rcbench printers, bundle {FORMAT}, release v"
    if head is None or not head.startswith(prefix):
        raise BundleError(2, 1, "not a bundle header of form 1")
    if head != HEAD.format(fmt=FORMAT, ver=version):
        raise BundleError(3, 1, f"names another release than {version}")
    index = []
    line = rd.next()
    while line is not None and line.startswith("file "):
        if len(index) == FILES_MAX:
            raise BundleError(5, rd.line, f"over {FILES_MAX} files")
        m = FILE_RE.fullmatch(line)
        if (m is None or int(m.group(2)) > 65535
                or int(m.group(3)) > FILE_MAX):
            raise BundleError(4, rd.line, "a 'file' line out of form")
        if any(t[0] == m.group(1) for t in index):
            raise BundleError(6, rd.line, f"{m.group(1)} twice")
        index.append((m.group(1), int(m.group(2)), int(m.group(3)),
                      m.group(4)))
        line = rd.next()
    if not index:
        raise BundleError(5, rd.line + (0 if line is not None else 1),
                          "no 'file' line")
    return _blocks(rd, line, index, parse)
