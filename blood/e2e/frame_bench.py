#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Runs the benchmark of one frame of an area, see "Performance and memory" in migration/blood/ws-16-interface-core.md.

A benchmark of Blood cannot read files. So this copies the workspace to build/frame-bench, puts the files of the demo
game into the source there, and runs `blood bench` with the given arguments, for example --json. Run it alone on the machine."""

import base64
import gzip
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
COPY = ROOT / "build" / "frame-bench"
# sounds, windows and fonts are large, and the scene does not use them
UNUSED = {".ogg", ".wav", ".png", ".ttf", ".pvrz", ".mos", ".chu"}


def packed_files():
    out = []
    for folder in ["gemrb/override/shared", "gemrb/unhardcoded/shared", "demo"]:
        for path in sorted((ROOT / folder).rglob("*")):
            if path.is_file() and path.suffix.lower() not in UNUSED and path.name != "ar0100.tis":
                name = path.relative_to(ROOT).as_posix().encode()
                data = path.read_bytes()
                out += [struct.pack("<I", len(name)), name, struct.pack("<I", len(data)), data]
    return struct.pack("<I", len(out) // 4) + b"".join(out)


def main():
    if (COPY / "blood").exists():
        shutil.rmtree(COPY / "blood")
    shutil.copytree(ROOT / "blood", COPY / "blood")
    for name in ["workspace.blood", "package.lock"]:
        shutil.copy2(ROOT / name, COPY / name)
    source = COPY / "blood" / "frame-bench" / "files.blood"
    text = source.read_text()
    empty = 'const FILES: str = ""'
    if text.count(empty) != 1:
        sys.exit(f"{source} has no empty FILES")
    pack = base64.b64encode(gzip.compress(packed_files(), 9, mtime=0)).decode()
    source.write_text(text.replace(empty, f'const FILES: str = "{pack}"'))
    env = os.environ | {"BLOOD_JOBS": os.environ.get("BLOOD_JOBS", str(os.cpu_count()))}
    return subprocess.run(["blood", "bench", "-k", "bench_area_", *sys.argv[1:]], cwd=COPY, env=env).returncode


if __name__ == "__main__":
    sys.exit(main())
