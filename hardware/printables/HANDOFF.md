# Printable parts handoff

Give this folder to the person with the printer. The STLs are ready to slice.
The OpenSCAD files are the source if a fit needs a small edit.

**Bed assumption:** a common maker FDM printer with about **220 × 220 mm**.
Every exported part fits that bed. Nothing in this set needs a split beyond the
already separate plates, cradle, ring, and foot.

Weather design used here: the FireBeetle 2 ESP32-C6 stays in the outdoor shed
on continuous USB power. The SHT41 and BME280 or BMP390 stay outside in the
Stevenson screen on an I2C cable. There is no solar panel, battery box, or
45-degree solar enclosure in this print set.

Firmware I2C, from `firmware/weather-node/include/config.h`:

- SDA = GPIO19
- SCL = GPIO20
- 3V3 and GND on the same cable
- 100 kHz

## Files

| File | Qty | What it is |
| --- | --- | --- |
| `stl/desk-stand-cradle.stl` | 1 | Round cup for the bare display |
| `stl/desk-stand-rear-ring.stl` | 1 | Rear retainer with button window |
| `stl/desk-stand-foot.stl` | 1 | 20° desk foot |
| `stl/stevenson-roof.stl` | 1 | Rain roof |
| `stl/stevenson-louver.stl` | 5 | Vent plates |
| `stl/stevenson-sensor-deck.stl` | 1 | Sensor carrier |
| `stl/stevenson-base.stl` | 1 | Vented base and cable exit |
| `stl/firebeetle-base.stl` | 1 | Shed plate and standoffs |
| `stl/firebeetle-cover.stl` | 1 | Dust cover |

Dimensioned sheets, schematic rather than to scale:
`drawings/desk-stand-dimensions.svg`,
`drawings/stevenson-dimensions.svg`, `drawings/firebeetle-dimensions.svg`.
The OpenSCAD sources carry the exact solid dimensions.

Rebuild STLs with `tools/render.sh` if OpenSCAD is installed. That script also
drops zero-area triangles OpenSCAD can leave at coincident edges. Check meshes
with `python3 tools/check_stl.py`.

## Materials

- **Desk stand:** PLA or PETG. Indoor use.
- **Stevenson screen:** white ASA preferred. White PETG is acceptable if ASA
  is not available. Do not use dark filament; the shield has to reflect sun.
- **FireBeetle mount:** PETG. The shed is the weather protection.

Suggested print settings: 0.20 mm layers, 3 walls, 20–30% infill, no supports
if the orientations below are used. ASA needs an enclosure and ventilation.

## Print orientation

- Cradle: front lip on the bed.
- Rear ring: flat on the bed.
- Foot: desk face on the bed. The backrest is steep enough to print without
  supports on most machines.
- Stevenson plates: flat on the bed, posts up.
- FireBeetle base: flat on the bed.
- FireBeetle cover: open side up, as exported.

## Hardware to buy

- 3 × M2 × 8 mm screws for the display rear ring
- 2 × M3 × 12 mm screws for the cradle ears to the foot
- 3 × M3 × 80 mm or longer rods, 6 × M3 nuts, for the Stevenson stack
- 4 × M2.5 × 6 mm screws if the sensor boards have STEMMA-style holes
- 4 × M2 × 6 mm screws for the FireBeetle, **after confirming the hole size**
- 4 × M3 or wood screws for the FireBeetle base to the shed wall
- 4-conductor cable long enough to reach from the screen to the shed
- USB-A to USB-C cable for the display. This board has no USB-C CC resistors,
  so a C-to-C cable may not power it.

## 1. Desk stand

Board: Sunton / Jingcai **ESP32-2424S012C_I**, bare board, no factory case.

Assumed size, confirm with calipers:

- PCB about 37.0 mm wide, 38.5 mm tall including the USB-C shell
- Active area Ø32.4 mm
- Stack height about 9.5 mm from the glass to the tallest rear part
- USB-C on the 38.5 mm end
- BOOT and RESET on the rear face
- Power slide switch on one rim

The factory `-Y` cased version is about Ø42–45.5 mm and will not fit this cup.

Assembly:

1. Drop the board into the cradle from the rear, glass toward the front lip,
   USB-C toward the bottom notch.
2. Fit the rear ring and three M2 screws. The Ø28 mm window leaves BOOT and
   RESET reachable. README flashing: hold BOOT, tap RESET, release BOOT.
3. Seat the cradle on the foot and fasten the two side ears with M3 screws.
4. Route the USB cable through the bottom notch and the tunnel in the foot.

If the board is thicker than 9.5 mm, open `scad/desk-stand.scad` and raise
`pocket_depth` before reprinting the cradle.

## 2. Stevenson screen

This shield houses **only** the two sensor boards. It is not a box for the
FireBeetle.

Assumed sensor boards: Adafruit-style STEMMA QT, about 25.5 × 17.8 mm, M2.5
holes on 20.3 mm centres. Smaller GY-style boards can use the zip-tie slots.
If the owned boards are larger than 26 × 19 mm, stop and measure before print.

Assembly, bottom to top:

1. Base
2. Two louvers
3. Sensor deck
4. Three louvers
5. Roof

Keep both sensor chips facing the open centre. Do not bury the SHT41 opening
or the pressure-sensor port in plastic or conformal coating. The SHT41 heater
needs free air. Run the I2C cable down through the Ø8 mm base hole and
zip-tie it to the strain-relief slots.

Mount the base ears to a post or wall outside the shed, screen upright, cable
exiting downward. Leave the louver gaps clear.

## 3. FireBeetle shed mount

Board: DFRobot FireBeetle 2 ESP32-C6, **DFR1075**.

- Outline 60.00 × 25.40 mm
- Hole pattern 56.60 × 22.00 mm
- Hole diameter treated as M2. Confirm on the board.
- USB-C at one short end
- RST and BOOT near that USB end

Screw the board to the four standoffs. USB power enters one end. The I2C
cable leaves the other end: 3V3, GND, SDA GPIO19, SCL GPIO20. The cover is a
dust lid with openings for USB, the sensor cable, and the two buttons. The
shed walls and roof are the weather seal.

Do not add a battery, solar panel, or outdoor electronics box to this mount.

## Fit checks before the long prints

1. Measure the bare display and both sensor boards.
2. Print the cradle and rear ring first. The board should drop in without
   scraping the glass, and USB-C should sit in the notch.
3. Print one Stevenson louver and the sensor deck. The boards should sit on
   the rails with the chips uncovered.
4. Print the FireBeetle base and dry-fit the board on the standoffs.
