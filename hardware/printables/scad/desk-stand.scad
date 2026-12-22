// DeskMonitor — angled desk stand for Sunton ESP32-2424S012C_I
// Bare capacitive-touch board, no factory case.
// Units: millimetres. Designed for a 220 x 220 mm FDM bed.
//
// part = "cradle" | "rear-ring" | "foot" | "preview"
//
// Print orientation:
//   cradle    — front lip on the bed
//   rear-ring — flat on the bed
//   foot      — desk face on the bed
//
// Board assumptions, confirm on the physical unit:
//   PCB about 37.0 mm wide, 38.5 mm tall including the USB-C shell
//   Active area Ø32.4 mm
//   Stack height 9.5 mm glass-to-tallest-rear-part
//   USB-C on the 38.5 mm end
//   BOOT and RESET on the rear face
//   Power slide switch on one rim

part = "preview";
$fn = 80;

pocket_d      = 37.8;
pocket_depth  = 10.6;
lip_open_d    = 34.6;
lip_t         = 1.8;
wall          = 3.4;
outer_d       = pocket_d + 2 * wall;
usb_w         = 14.6;
switch_w      = 8.0;
switch_h      = 4.2;
ring_window_d = 28.0;
ring_t        = 2.4;
m2_clear      = 2.4;
m2_pilot      = 1.8;
m3_clear      = 3.4;
tilt_deg      = 20;
foot_w        = 80;
foot_d        = 66;
foot_t        = 6.5;
eps           = 0.08;

cradle_h = lip_t + pocket_depth;

module cradle() {
    difference() {
        union() {
            cylinder(d = outer_d, h = cradle_h);
            for (s = [-1, 1])
                translate([s * (outer_d / 2 + 1.5), 0, 0])
                    cylinder(d = 10, h = cradle_h);
        }

        translate([0, 0, lip_t])
            cylinder(d = pocket_d, h = pocket_depth + 1);

        translate([0, 0, -eps])
            cylinder(d = lip_open_d, h = lip_t + 2 * eps);

        // USB-C notch at -Y
        translate([-usb_w / 2, -outer_d / 2 - 1, lip_t + 1.0])
            cube([usb_w, wall + 3, cradle_h]);

        // Power-switch slot on +X, kept clear of the right mounting ear
        translate([pocket_d / 2 - 0.2, 6, lip_t + 2.4])
            cube([wall + 1.5, switch_w, switch_h]);

        for (a = [40, 140, 250])
            rotate([0, 0, a])
                translate([pocket_d / 2 + wall / 2, 0, cradle_h - 8])
                    cylinder(d = m2_pilot, h = 8 + eps);

        // M3 holes through the side ears, into the foot rest
        for (s = [-1, 1])
            translate([s * 24, 0, -eps])
                cylinder(d = m3_clear, h = cradle_h + 2 * eps);
    }
}

module rear_ring() {
    difference() {
        cylinder(d = outer_d, h = ring_t);

        translate([0, 0, -eps])
            cylinder(d = ring_window_d, h = ring_t + 2 * eps);

        // USB notch joins the window so the plug can pass, but leaves a C-ring
        translate([-usb_w / 2, -outer_d / 2 - 1, -eps])
            cube([usb_w, (outer_d - ring_window_d) / 2 + 1.6, ring_t + 2 * eps]);

        for (a = [40, 140, 250])
            rotate([0, 0, a])
                translate([pocket_d / 2 + wall / 2, 0, -eps])
                    cylinder(d = m2_clear, h = ring_t + 2 * eps);
    }
}

module rest_pose() {
    // Place a part that was modelled in XY onto the 20 deg backrest.
    translate([0, 10, foot_t - 0.4])
        rotate([90 - tilt_deg, 0, 0])
            children();
}

module foot() {
    rest_w = 62;
    rest_h = 58;
    rest_t = 11;
    difference() {
        union() {
            hull() {
                for (x = [-foot_w / 2 + 6, foot_w / 2 - 6],
                     y = [-foot_d / 2 + 6, foot_d / 2 - 6])
                    translate([x, y, 0]) cylinder(r = 6, h = foot_t);
            }
            rest_pose()
                translate([-rest_w / 2, 0, 0])
                    cube([rest_w, rest_h, rest_t]);
        }

        // USB cable tunnel, front of the foot to the rear exit
        translate([-8, -foot_d / 2 - 1, 1.8])
            cube([16, foot_d + 2, 4.6]);

        // Seat the rear of the cradle in the sloped rest
        rest_pose()
            translate([0, 32, -0.2])
                cylinder(d = outer_d + 0.7, h = 4.4);

        // Finger window through the rest for BOOT / RESET
        rest_pose()
            translate([0, 32, -1])
                cylinder(d = 26, h = rest_t + 3);

        // USB notch continuing down the rest so the plug can exit rearward
        rest_pose()
            translate([-usb_w / 2, 4, -1])
                cube([usb_w, 16, rest_t + 3]);

        // Two M3 screws from the back of the rest
        for (s = [-1, 1])
            rest_pose()
                translate([s * 24, 32, -1])
                    cylinder(d = m3_clear, h = rest_t + 3);
    }
}

module preview() {
    color("LightSlateGray") foot();
    color("SteelBlue")
        rest_pose()
            translate([0, 32, 11 - 4.0 + cradle_h])
                rotate([180, 0, 0]) {
                    cradle();
                    translate([0, 0, cradle_h]) rear_ring();
                }
}

if (part == "cradle") cradle();
else if (part == "rear-ring") rear_ring();
else if (part == "foot") foot();
else preview();
