#!/usr/bin/env python3
"""Check DeskMonitor printable STLs: triangle count, bbox, bed fit, degenerates."""

from __future__ import annotations

import math
import struct
import sys
from pathlib import Path

BED = 220.0
STL_DIR = Path(__file__).resolve().parents[1] / "stl"


def read_stl(path: Path):
    data = path.read_bytes()
    if data[:5] == b"solid" and b"facet" in data[:400]:
        tris = []
        cur = []
        for line in data.decode("ascii", "ignore").splitlines():
            parts = line.split()
            if parts and parts[0] == "vertex":
                cur.append(tuple(float(v) for v in parts[1:4]))
                if len(cur) == 3:
                    tris.append(tuple(cur))
                    cur = []
        return tris
    count = struct.unpack_from("<I", data, 80)[0]
    tris = []
    offset = 84
    for _ in range(count):
        vals = struct.unpack_from("<12fH", data, offset)
        tris.append(
            (
                (vals[3], vals[4], vals[5]),
                (vals[6], vals[7], vals[8]),
                (vals[9], vals[10], vals[11]),
            )
        )
        offset += 50
    return tris


def area(tri) -> float:
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = tri
    ux, uy, uz = bx - ax, by - ay, bz - az
    vx, vy, vz = cx - ax, cy - ay, cz - az
    nx = uy * vz - uz * vy
    ny = uz * vx - ux * vz
    nz = ux * vy - uy * vx
    return 0.5 * math.sqrt(nx * nx + ny * ny + nz * nz)


def main() -> int:
    paths = sorted(STL_DIR.glob("*.stl"))
    if not paths:
        print(f"no STL files in {STL_DIR}", file=sys.stderr)
        return 1

    failed = 0
    print(f"{'file':28} {'tris':>7} {'dx':>7} {'dy':>7} {'dz':>7} {'degen':>6} fit")
    for path in paths:
        tris = read_stl(path)
        xs, ys, zs = [], [], []
        for tri in tris:
            for x, y, z in tri:
                xs.append(x)
                ys.append(y)
                zs.append(z)
        dx, dy, dz = max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)
        degen = sum(1 for tri in tris if area(tri) < 1e-8)
        fits = dx <= BED and dy <= BED and dz <= BED
        ok = len(tris) > 0 and degen == 0 and fits and min(zs) >= -0.05
        if not ok:
            failed += 1
        print(
            f"{path.name:28} {len(tris):7d} {dx:7.2f} {dy:7.2f} {dz:7.2f} "
            f"{degen:6d} {fits}"
        )
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
