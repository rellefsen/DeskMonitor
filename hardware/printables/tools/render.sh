#!/usr/bin/env bash
# Rebuild every printable STL from the OpenSCAD sources.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
scad="$root/scad"
stl="$root/stl"
mkdir -p "$stl"

render() {
  local src="$1" part="$2" out="$3"
  openscad --export-format=binstl -D "part=\"${part}\"" -o "$stl/$out" "$scad/$src"
}

render desk-stand.scad cradle desk-stand-cradle.stl
render desk-stand.scad rear-ring desk-stand-rear-ring.stl
render desk-stand.scad foot desk-stand-foot.stl
render stevenson-screen.scad roof stevenson-roof.stl
render stevenson-screen.scad louver stevenson-louver.stl
render stevenson-screen.scad sensor-deck stevenson-sensor-deck.stl
render stevenson-screen.scad base stevenson-base.stl
render firebeetle-shed-mount.scad base firebeetle-base.stl
render firebeetle-shed-mount.scad cover firebeetle-cover.stl

python3 "$root/tools/strip_degenerates.py"
echo "Wrote STLs to $stl"
