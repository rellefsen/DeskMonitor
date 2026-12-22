// DeskMonitor — Stevenson screen housing only the outdoor sensors.
// FireBeetle stays in the shed on the I2C cable.
// White ASA preferred; white PETG acceptable. Units: millimetres.
// Bed assumption: 220 x 220 mm.
//
// part = "roof" | "louver" | "sensor-deck" | "base" | "preview"
// Print 5 louvers plus one sensor deck in the middle of the stack.
// Assemble on three M3 rods. Keep both sensor chips facing the open centre.

part = "preview";
$fn = 80;

outer_d      = 112;
roof_d       = 124;
inner_open_d = 56;
plate_t      = 2.4;
post_h       = 8.0;
post_od      = 8.6;
rod_d        = 3.4;
rod_r        = 47.5;

stemma_l     = 25.5;
stemma_w     = 17.8;
stemma_pitch = 20.3;
m25_clear    = 2.8;
cable_d      = 8.0;
eps          = 0.05;

module rod_holes(h) {
    for (a = [90, 210, 330])
        rotate([0, 0, a])
            translate([rod_r, 0, -eps])
                cylinder(d = rod_d, h = h + 2 * eps);
}

module posts() {
    for (a = [90, 210, 330])
        rotate([0, 0, a])
            translate([rod_r, 0, plate_t - eps])
                difference() {
                    cylinder(d = post_od, h = post_h);
                    translate([0, 0, -eps])
                        cylinder(d = rod_d, h = post_h + 2 * eps);
                }
}

module spokes(h) {
    for (a = [90, 210, 330])
        rotate([0, 0, a])
            translate([inner_open_d / 2 - 2, -3.4, 0])
                cube([rod_r - inner_open_d / 2 + 7, 6.8, h]);
}

module louver() {
    difference() {
        union() {
            difference() {
                cylinder(d = outer_d, h = plate_t);
                translate([0, 0, -eps])
                    cylinder(d = inner_open_d, h = plate_t + 2 * eps);
            }
            spokes(plate_t);
            posts();
        }
        rod_holes(plate_t + post_h);
    }
}

module roof() {
    difference() {
        union() {
            cylinder(d1 = roof_d, d2 = roof_d - 2, h = plate_t + 1.2);
            cylinder(d = 30, h = plate_t + 2.6);
            // Outer drip lip
            difference() {
                cylinder(d = roof_d, h = 4.6);
                translate([0, 0, -eps])
                    cylinder(d = roof_d - 3.4, h = 4.6 + 2 * eps);
            }
        }
        rod_holes(8);
        for (a = [90, 210, 330])
            rotate([0, 0, a])
                translate([rod_r, 0, -eps])
                    cylinder(d = 6.5, h = 2.8, $fn = 6);
    }
}

module sensor_deck() {
    difference() {
        union() {
            difference() {
                cylinder(d = outer_d, h = plate_t);
                translate([0, 0, -eps])
                    cylinder(d = 18, h = plate_t + 2 * eps);
            }
            posts();
            // Raised rails for two STEMMA-size boards, one above the other in Y
            for (y = [-14.2, 14.2])
                translate([-stemma_l / 2 - 1.6, y - stemma_w / 2 - 1.2, plate_t - eps])
                    difference() {
                        cube([stemma_l + 3.2, stemma_w + 2.4, 2.0]);
                        translate([1.6, 1.2, -eps])
                            cube([stemma_l, stemma_w, 2.0 + 2 * eps]);
                    }
        }
        rod_holes(plate_t + post_h);

        // Keep the sensing faces in free air
        for (y = [-14.2, 14.2])
            translate([-8, y - 5, -eps])
                cube([16, 10, plate_t + 4]);

        for (y = [-14.2, 14.2], x = [-stemma_pitch / 2, stemma_pitch / 2])
            translate([x, y, -eps])
                cylinder(d = m25_clear, h = plate_t + 4);

        // Zip-tie slots for boards without mounting holes
        for (y = [-14.2, 14.2]) {
            translate([-stemma_l / 2 - 5, y - 1.5, -eps]) cube([3.4, 3.0, plate_t + 4]);
            translate([ stemma_l / 2 + 1.6, y - 1.5, -eps]) cube([3.4, 3.0, plate_t + 4]);
        }

        // Extra floor vents around the boards
        for (a = [0, 60, 120, 180, 240, 300])
            rotate([0, 0, a])
                translate([30, -3.2, -eps])
                    cube([14, 6.4, plate_t + 4]);
    }
}

module base() {
    difference() {
        union() {
            cylinder(d = outer_d, h = plate_t + 0.8);
            posts();
            for (a = [30, 150, 270])
                rotate([0, 0, a])
                    translate([outer_d / 2 - 1, 0, 0])
                        hull() {
                            cylinder(d = 14, h = plate_t + 0.8);
                            translate([11, 0, 0]) cylinder(d = 14, h = plate_t + 0.8);
                        }
        }
        rod_holes(plate_t + post_h + 1);
        translate([0, 0, -eps])
            cylinder(d = cable_d, h = 8);
        translate([-10.5, -1.6, -eps]) cube([4.2, 3.2, 8]);
        translate([ 6.3, -1.6, -eps]) cube([4.2, 3.2, 8]);
        for (a = [0:45:315])
            rotate([0, 0, a + 22.5])
                translate([17, -3.4, -eps])
                    cube([16, 6.8, 8]);
        for (a = [30, 150, 270])
            rotate([0, 0, a])
                translate([outer_d / 2 + 10, 0, -eps])
                    cylinder(d = 4.5, h = 8);
    }
}

module preview() {
    color("White") base();
    z = plate_t + 0.8 + post_h;
    layers = ["louver", "louver", "deck", "louver", "louver", "louver"];
    for (i = [0 : len(layers) - 1]) {
        color("White")
            translate([0, 0, z + i * (plate_t + post_h)])
                if (layers[i] == "deck") sensor_deck();
                else louver();
    }
    color("White")
        translate([0, 0, z + len(layers) * (plate_t + post_h)])
            roof();
}

if (part == "roof") roof();
else if (part == "louver") louver();
else if (part == "sensor-deck") sensor_deck();
else if (part == "base") base();
else preview();
