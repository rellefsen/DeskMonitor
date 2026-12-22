#!/usr/bin/env python3
"""Drop zero-area triangles OpenSCAD sometimes writes at coincident edges."""

from __future__ import annotations

import math
import struct
from pathlib import Path

STL_DIR = Path(__file__).resolve().parents[1] / "stl"
MIN_AREA = 1e-8


def area(n_and_verts) -> float:
    _, a, b, c = n_and_verts
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    nx = uy * vz - uz * vy
    ny = uz * vx - ux * vz
    nz = ux * vy - uy * vx
    return 0.5 * math.sqrt(nx * nx + ny * ny + nz * nz)


def clean(path: Path) -> int:
    data = path.read_bytes()
    count = struct.unpack_from("<I", data, 80)[0]
    kept = []
    offset = 84
    for _ in range(count):
        raw = data[offset : offset + 50]
        vals = struct.unpack_from("<12fH", raw)
        tri = (
            (vals[0], vals[1], vals[2]),
            (vals[3], vals[4], vals[5]),
            (vals[6], vals[7], vals[8]),
            (vals[9], vals[10], vals[11]),
        )
        if area(tri) >= MIN_AREA:
            kept.append(raw)
        offset += 50
    removed = count - len(kept)
    header = data[:80]
    path.write_bytes(header + struct.pack("<I", len(kept)) + b"".join(kept))
    return removed


def main() -> None:
    for path in sorted(STL_DIR.glob("*.stl")):
        removed = clean(path)
        print(f"{path.name}: removed {removed} degenerate triangles")


if __name__ == "__main__":
    main()
