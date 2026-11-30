#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""The two printer bundle readers, held to one verdict.

A release's printer files bundle is written and checked by
tools/printer_bundle.py in CI and at the tag, and read by prnb_read()
(shared/prnfiles) on the panel.  A bundle one takes and the other
refuses, or a refusal with another code or line, is a bundle the release
passes and the panel reads another way.

Each case is the bundle of protocols/printers/ and of copies of its files
under other ids (1 to 4 files) changed 1 to 3 times, each change one of:

- a byte flipped, inserted or deleted, from a pool that holds 0x00, 0x09,
  LF, CR, 0x7F, 0xFF, space, digits and the form's letters;
- the bundle cut at a random byte;
- a line of the bundle removed, doubled or swapped with another;
- a word of a `file` or `begin` line replaced from a pool of boundary
  numbers and ids.

Both readers read it: both take it and name the same files at the same
offsets, or both refuse it with the same code and line (and for B10 the
same file reader code and line).

usage: prn_bundle_parity.py <prn_bundle_dump> [--seed N ...] [--count N]
"""
import argparse
import pathlib
import random
import subprocess
import sys
import tempfile

REPO = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(REPO / "tools"))
import printer_bundle as pb  # noqa: E402
import printer_files as pf  # noqa: E402

SEEDS = (1, 20261130)
COUNT = 400
TAG = "v0.23.16"
BYTES = [0x00, 0x09, 0x0A, 0x0D, 0x20, 0x2D, 0x30, 0x31, 0x39, 0x61, 0x66,
         0x7A, 0x7F, 0xFF]
WORDS = ["0", "1", "2", "8192", "8193", "65535", "65536", "01", "a", "-",
         "A", "supvan-t50m-pro", "p1", "a" * 23, "a" * 24, "", " "]


def sources(rnd: random.Random, tmp: pathlib.Path) -> list[pathlib.Path]:
    """The files of one case: the file of record and copies of it.

    Args:
        rnd: the case's random source.
        tmp: a folder for the copies.

    Returns:
        The files, 1 to 4.
    """
    base = (REPO / "protocols/printers/supvan-t50m-pro.prn").read_bytes()
    out = [REPO / "protocols/printers/supvan-t50m-pro.prn"]
    for i in range(rnd.randrange(4)):
        fid = f"p{i}"
        ver = rnd.choice([1, 2, 7, 65535])
        text = base.replace(b"id supvan-t50m-pro\n", f"id {fid}\n".encode())
        text = text.replace(b"version 1\n", f"version {ver}\n".encode())
        path = tmp / f"{fid}.prn"
        path.write_bytes(text)
        out.append(path)
    return out


def change(rnd: random.Random, data: bytes) -> bytes:
    """One change of the bundle.

    Args:
        rnd: the case's random source.
        data: the bundle.

    Returns:
        The changed bundle.
    """
    kind = rnd.randrange(6)
    b = bytearray(data)
    at = rnd.randrange(len(b)) if b else 0
    if kind == 0 and b:
        b[at] = rnd.choice(BYTES)
    elif kind == 1:
        b.insert(at, rnd.choice(BYTES))
    elif kind == 2 and b:
        del b[at]
    elif kind == 3:
        del b[at:]
    elif kind == 4:
        lines = bytes(b).split(b"\n")
        own = [i for i, ln in enumerate(lines)
               if ln.startswith((b"rcbench printers", b"file ", b"begin ",
                                 b"end-"))]
        i, j = rnd.choice(own), rnd.choice(own)
        op = rnd.randrange(3)
        if op == 0:
            del lines[i]
        elif op == 1:
            lines.insert(i, lines[i])
        else:
            lines[i], lines[j] = lines[j], lines[i]
        b = bytearray(b"\n".join(lines))
    else:
        lines = bytes(b).split(b"\n")
        own = [i for i, ln in enumerate(lines)
               if ln.startswith((b"file ", b"begin "))]
        i = rnd.choice(own)
        words = lines[i].split(b" ")
        k = rnd.randrange(1, len(words))
        words[k] = rnd.choice(WORDS).encode()
        lines[i] = b" ".join(words)
        b = bytearray(b"\n".join(lines))
    return bytes(b)


def py_verdict(data: bytes) -> str:
    """The Python reader's verdict, as prn_bundle_dump prints it.

    Args:
        data: the bundle.

    Returns:
        The lines of the verdict.
    """
    try:
        files = pb.read(data, TAG, pf.parse)
    except pb.BundleError as e:
        out = f"B{e.code:02d} {e.line}"
        if e.code == 10:
            out += f" E{e.perr[0]:02d} {e.perr[1]}"
        return out + "\n"
    out = f"OK {len(files)}\n"
    for fid, ver, off, blob in files:
        out += f"{fid} {ver} {off} {len(blob)}\n"
    return out


def main() -> int:
    """Run the cases.

    Returns:
        0, or 1 on the first case the readers read differently.
    """
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("dump")
    ap.add_argument("--seed", type=int, action="append")
    ap.add_argument("--count", type=int, default=COUNT)
    args = ap.parse_args()
    seeds = args.seed or list(SEEDS)
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        case = tmp / "case.txt"
        for seed in seeds:
            rnd = random.Random(seed)
            for n in range(args.count):
                files = sources(rnd, tmp)
                data = pb.build(files, TAG, pf.parse)
                for _ in range(rnd.randrange(4) if n else 0):
                    data = change(rnd, data)
                case.write_bytes(data)
                got = subprocess.run([args.dump, str(case), "0", "23", "16"],
                                     capture_output=True, text=True,
                                     check=True).stdout
                want = py_verdict(data)
                if got != want:
                    print(f"seed {seed} case {n}: C says {got!r}, "
                          f"Python says {want!r}")
                    sys.stdout.buffer.write(data[:2000])
                    return 1
    print(f"{len(seeds)} seed(s) x {args.count} bundles read alike")
    return 0


if __name__ == "__main__":
    sys.exit(main())
