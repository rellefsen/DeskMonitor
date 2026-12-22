// DeskMonitor — shed mount for FireBeetle 2 ESP32-C6 (DFR1075)
// The shed is the weather barrier. Dust cover and cable guide only.
// Continuous USB power. No battery bay, no solar mount.
// Units: millimetres. Bed assumption: 220 x 220 mm.
//
// part = "base" | "cover" | "preview"
// Print base flat. Cover is exported open-side up.
//
// Board 60.00 x 25.40 x 1.6 mm
// Hole pattern 56.60 x 22.00 mm, M2 assumed
// USB-C at +X. I2C cable at -X: 3V3, GND, SDA GPIO19, SCL GPIO20
// RST and BOOT near the USB end; cover leaves those corners open.

part = "preview";
$fn = 48;

board_l     = 60.00;
board_w     = 25.40;
hole_dx     = 56.60;
hole_dy     = 22.00;
m2_clear    = 2.4;
standoff_h  = 6.0;
standoff_od = 5.6;

base_l      = 88;
base_w      = 50;
base_t      = 3.2;
wall_hole_d = 4.2;

cover_h     = 18.0;
cover_wall  = 2.2;
usb_w       = 13.5;
usb_h       = 8.5;
i2c_w       = 12.0;
i2c_h       = 7.0;
eps         = 0.05;

module rounded_plate(l, w, h, r) {
    hull() {
        for (x = [-l / 2 + r, l / 2 - r], y = [-w / 2 + r, w / 2 - r])
            translate([x, y, 0]) cylinder(r = r, h = h);
    }
}

module base() {
    difference() {
        rounded_plate(base_l, base_w, base_t, 3);
        for (x = [-base_l / 2 + 7, base_l / 2 - 7],
             y = [-base_w / 2 + 7, base_w / 2 - 7])
            translate([x, y, -eps]) cylinder(d = wall_hole_d, h = base_t + 1);
        for (x = [-30, 30], y = [-19.5, 19.5])
            translate([x, y, -eps]) cylinder(d = 2.6, h = base_t + 1);
    }

    for (x = [-hole_dx / 2, hole_dx / 2], y = [-hole_dy / 2, hole_dy / 2])
        translate([x, y, base_t - eps])
            difference() {
                cylinder(d = standoff_od, h = standoff_h);
                translate([0, 0, -eps])
                    cylinder(d = m2_clear, h = standoff_h + 1);
            }

    // USB saddle, +X
    translate([board_l / 2 + 3.5, -6.5, base_t - eps])
        difference() {
            cube([8.5, 13, 5.2]);
            translate([-1, 2.6, 2.2]) cube([11, 7.8, 4]);
        }

    // I2C saddle, -X
    translate([-board_l / 2 - 12, -6.5, base_t - eps])
        difference() {
            cube([8.5, 13, 5.2]);
            translate([-1, 2.6, 2.2]) cube([11, 7.8, 4]);
        }
}

module cover() {
    difference() {
        rounded_plate(base_l - 2, base_w - 2, cover_h, 3);

        // Open underside
        translate([0, 0, -eps])
            rounded_plate(base_l - 2 - 2 * cover_wall,
                          base_w - 2 - 2 * cover_wall,
                          cover_h - cover_wall, 2);

        // USB-C opening at +X, cut from the rim upward
        translate([(base_l - 2) / 2 - 10, -usb_w / 2, -eps])
            cube([12, usb_w, usb_h + 3.5]);

        // I2C entry at -X
        translate([-(base_l - 2) / 2 - 1, -i2c_w / 2, -eps])
            cube([11, i2c_w, i2c_h + 3]);

        // RST / BOOT access near the USB corners
        translate([16, (base_w - 2) / 2 - 9, 7])
            cube([14, 12, 14]);
        translate([16, -(base_w - 2) / 2 - 3, 7])
            cube([14, 12, 14]);

        for (x = [-30, 30], y = [-19.5, 19.5])
            translate([x, y, -eps]) cylinder(d = 3.2, h = cover_h + 1);
    }
}

module preview() {
    color("DimGray") base();
    color([0.75, 0.78, 0.82, 0.45])
        translate([0, 0, base_t]) cover();
}

if (part == "base") base();
else if (part == "cover")
    // Open side up for printing: roof on the bed would need a long bridge.
    translate([0, 0, cover_h]) rotate([180, 0, 0]) cover();
else preview();
