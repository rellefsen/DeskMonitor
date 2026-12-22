#!/usr/bin/env python3
"""Write simple dimensioned SVG sheets for the printable parts."""

from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "drawings"


def svg(title: str, body: str, w: int = 900, h: int = 640) -> str:
    return f"""<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">
  <rect width="100%" height="100%" fill="#f7f4ee"/>
  <text x="24" y="36" font-family="sans-serif" font-size="22" fill="#222">{title}</text>
  <text x="24" y="58" font-family="sans-serif" font-size="13" fill="#555">Dimensions in millimetres. Bed assumption 220 x 220.</text>
  {body}
</svg>
"""


def dim_h(x1, x2, y, label):
    return f"""
  <line x1="{x1}" y1="{y}" x2="{x2}" y2="{y}" stroke="#333" stroke-width="1"/>
  <line x1="{x1}" y1="{y-5}" x2="{x1}" y2="{y+5}" stroke="#333"/>
  <line x1="{x2}" y1="{y-5}" x2="{x2}" y2="{y+5}" stroke="#333"/>
  <text x="{(x1+x2)/2}" y="{y-8}" text-anchor="middle" font-family="sans-serif" font-size="13">{label}</text>
"""


def dim_v(x, y1, y2, label):
    return f"""
  <line x1="{x}" y1="{y1}" x2="{x}" y2="{y2}" stroke="#333" stroke-width="1"/>
  <line x1="{x-5}" y1="{y1}" x2="{x+5}" y2="{y1}" stroke="#333"/>
  <line x1="{x-5}" y1="{y2}" x2="{x+5}" y2="{y2}" stroke="#333"/>
  <text x="{x+8}" y="{(y1+y2)/2}" font-family="sans-serif" font-size="13">{label}</text>
"""


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)

    desk = svg(
        "Desk stand — ESP32-2424S012C_I",
        f"""
  <rect x="80" y="420" width="320" height="28" fill="#cfd6de" stroke="#333"/>
  <polygon points="150,420 170,200 400,200 380,420" fill="#d9e2ea" stroke="#333"/>
  <circle cx="275" cy="310" r="90" fill="none" stroke="#1d4e89" stroke-width="10"/>
  <circle cx="275" cy="310" r="69" fill="none" stroke="#1d4e89" stroke-width="2"/>
  {dim_h(80, 400, 470, "80 foot width")}
  {dim_v(430, 200, 448, "about 62 overall height")}
  {dim_h(185, 365, 180, "44.6 cradle OD")}
  <text x="80" y="520" font-family="sans-serif" font-size="14">Tilt 20 deg from vertical. Pocket Ø37.8 x 10.6 deep. Front opening Ø34.6.</text>
  <text x="80" y="542" font-family="sans-serif" font-size="14">USB-C notch 14.6 wide at the bottom. Rear ring window Ø28 for BOOT / RESET.</text>
  <text x="80" y="564" font-family="sans-serif" font-size="14">Confirm bare-board size 37.0 x 38.5 and stack height about 9.5 before printing.</text>
""",
    )

    stevenson = svg(
        "Stevenson screen — sensors only",
        f"""
  <ellipse cx="280" cy="150" rx="124" ry="28" fill="#fff" stroke="#333"/>
  <rect x="156" y="150" width="248" height="250" fill="#fff" stroke="#333"/>
  <ellipse cx="280" cy="400" rx="124" ry="28" fill="#fff" stroke="#333"/>
  <circle cx="280" cy="250" r="56" fill="none" stroke="#888" stroke-dasharray="4 3"/>
  {dim_h(156, 404, 450, "112 plate OD")}
  {dim_h(144, 416, 120, "124 roof OD")}
  {dim_v(450, 150, 400, "about 78 stacked height")}
  <text x="80" y="500" font-family="sans-serif" font-size="14">Print 1 roof, 5 louvers, 1 sensor deck, 1 base. Three M3 rods on a 95 mm circle.</text>
  <text x="80" y="522" font-family="sans-serif" font-size="14">Inner opening Ø56. Cable exit Ø8 in the base. White ASA preferred, white PETG acceptable.</text>
  <text x="80" y="544" font-family="sans-serif" font-size="14">Holds SHT41 and BME280/BMP390 only. FireBeetle stays in the shed.</text>
""",
    )

    beetle = svg(
        "FireBeetle shed mount",
        f"""
  <rect x="90" y="160" width="352" height="200" rx="12" fill="#d9d3c7" stroke="#333"/>
  <rect x="150" y="210" width="240" height="102" fill="none" stroke="#1d4e89" stroke-width="2"/>
  <circle cx="157" cy="226" r="5" fill="#333"/>
  <circle cx="383" cy="226" r="5" fill="#333"/>
  <circle cx="157" cy="296" r="5" fill="#333"/>
  <circle cx="383" cy="296" r="5" fill="#333"/>
  {dim_h(90, 442, 390, "88 base length")}
  {dim_v(470, 160, 360, "50 base width")}
  {dim_h(157, 383, 200, "56.60 hole spacing")}
  {dim_v(140, 226, 296, "22.00")}
  <text x="90" y="440" font-family="sans-serif" font-size="14">Board 60.00 x 25.40. Standoffs 6 mm. Cover height 18. USB opening at one end, I2C at the other.</text>
  <text x="90" y="462" font-family="sans-serif" font-size="14">M2 board screws assumed. Confirm hole diameter on the FireBeetle before assembly.</text>
  <text x="90" y="484" font-family="sans-serif" font-size="14">Shed is the weather barrier. Continuous USB power. No battery or solar hardware.</text>
""",
    )

    (OUT / "desk-stand-dimensions.svg").write_text(desk)
    (OUT / "stevenson-dimensions.svg").write_text(stevenson)
    (OUT / "firebeetle-dimensions.svg").write_text(beetle)
    print(f"wrote drawings to {OUT}")


if __name__ == "__main__":
    main()
