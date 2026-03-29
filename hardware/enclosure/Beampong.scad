// Beampong
// By Turi Scandurra
// https://turiscandurra.com/
// 2026.01.04
// v1.0.0

include <Logo.scad>

/* [Enclosure Dimensions] */

// Width of the enclosure (mm)
width  = 80; // [50:5:150]
// Depth of the enclosure (mm)
depth  = 180; // [100:10:300]
// Height of the enclosure (mm)
height = 30; // [15:5:60]
// Wall thickness (mm)
wall_d = 2; // [1:0.5:5]
// Tolerance (mm)
tol    = 0.2; // [0.05:0.05:0.5]

/* [LED Configuration] */

// LED spacing for 60 PPM strips (mm)
LED_spacing  = 16.67;
// Number of LEDs in the strip (per half shell)
num_LEDs     = 8; // [2:1:16]
// LED opening radius (mm)
LED_r        = 4.2; // [2:0.1:8]
// LED strip width (mm)
LED_strip_w  = 10;
// LED strip thickness (mm)
LED_strip_h  = 0.4;

/* [Speaker] */

// Speaker diameter (mm)
speaker_d      = 30; // [20:2:50]

/* [Battery] */

// Battery width — 505573 LiPo (mm)
batt_w        = 54; // [40:1:80]
// Battery depth (mm)
batt_d        = 73; // [50:1:120]
// Battery thickness (mm)
batt_h        = 5; // [3:0.5:10]

/* [Render Quality] */

// Circle resolution (number of fragments)
$fn = 64; // [16:8:256]

/* [Hidden] */

$fs = 0.1;  // Don't generate smaller facets than 0.1 mm
$fa = 5;    // Don't generate larger angles than 5 degrees

is_root = true;

// Enclosure geometry
angle  = 45;
height_3_4 = height * 3/4;  // Reused in shell geometry

// Triangle LED cover
tri_hs = 6.5;
tri_cr = 1;

// M1 screws (not for threaded inserts)
screw_hole_r   = 1.0;
screw_offset_x = 14.0;
screw_offset_y = 16.3;
countersunk_h  = 3.2;

// M1.5 screws (for threaded inserts)
screw_hole_th_r  = 1.2;
screw_hole_th_r2 = 3;
threaded_insert_r = 1.9;
threaded_insert_h = 4;
standoff_r = 3;

// Dovetail
tail_width  = 10;
tail_height = 3;
tail_angle  = 45;
tail_size   = 7;

// Switch hardware
switch_s             = 12;
switch_rim_r         = 6.5;
switch_cap_r         = 5.9;
switch_opening_r     = (switch_s / 2) * sqrt(2);
switch_holder_r      = 11.5;
switch_hole_offs     = 24;
switch_holder_offset_z = 4.5 + wall_d;

// Switch positions (relative to enclosure center)
switch_positions = [
    [0, 20],
    [-20, 38],
    [20, 38]
];

// Speaker hardware
speaker_h      = 4;
speaker_hole_r = 1.2;

// Frame hardware
frame_peg_l        = 9;
frame_peg_tip      = 4;
frame_col_l        = 16;
frame_peg_offset_x = 12;

// Battery holder
bcs           = 14;   // Battery clips size
batt_offset_y = 44;

// Component positions
power_switch_offs_y = depth - 80;
power_switch_offs_z = height * .4;

tp4056_offset_y = depth - 55;
tp4056_offset_z = 17.8;

amp_offset_x  = 21;
amp_offset_y  = depth - 33;

pico_offset_x = -21;
pico_offset_y = depth - 80;

logo_w = 80.6;
logo_h = 16;

// =====================================
// PRIMITIVE MODULES
// =====================================

module dovetail_2d() {
    extra = tan(tail_angle / 2) * tail_height;
    w = tail_width + 2 * extra;
    polygon([
        [-w/2,         0],
        [ w/2,         0],
        [ w/2 - extra, tail_height],
        [-w/2 + extra, tail_height]
    ]);
}

module ledge(size = 3, thickness = 0) {
    linear_extrude(height = thickness)
        polygon([[0, 0], [0, size], [size, 0]]);
}

module rounded_triangle(h = wall_d + 0.01, s = tri_hs, r = tri_cr) {
    hull() {
        translate([-s, -s, 0]) cylinder(h = h, r = r);
        translate([ 0,  s, 0]) cylinder(h = h, r = r);
        translate([ s, -s, 0]) cylinder(h = h, r = r);
    }
}

module countersunk() {
    cylinder(r = screw_hole_th_r, h = countersunk_h, $fn = 64);
    translate([0, 0, countersunk_h])
        cylinder(h = wall_d, r2 = screw_hole_th_r2, r1 = screw_hole_th_r);
}

module standoff(height = 4, r = threaded_insert_r, hole_h = threaded_insert_h) {
    difference() {
        cylinder(r = standoff_r, h = height, $fn = 64);
        cylinder(r = r, h = threaded_insert_h + 0.01, $fn = 64);
    }
}

// Helper: mirror on X axis for symmetric parts
module mirror_x() {
    children();
    mirror([1, 0, 0]) children();
}

// Helper: mirror on Y axis for symmetric parts
module mirror_y() {
    children();
    mirror([0, 1, 0]) children();
}

// =====================================
// SHELL GEOMETRY
// =====================================

module shell(w = width) {
    hull() {
        translate([0, w/2, 0]) {
            translate([0, 0, height_3_4])
                cylinder(h = height/4, r1 = w/2, r2 = w/2 - height/8);
            cylinder(h = height_3_4, r = w/2);
        }
        translate([0, depth, 0]) {
            translate([0, 0, height_3_4])
                linear_extrude(height = height/4, scale = 0.9)
                    translate([-w/2, 0, 0])
                        square([w, 0.01]);
            translate([-w/2, 0, 0])
                cube([w, 0.01, height_3_4]);
        }
    }
}

// =====================================
// LED MODULES
// =====================================

module LED_openings() {
    for (i = [0 : num_LEDs - 2])
        translate([0, depth - LED_spacing/2 - LED_spacing * i, height - wall_d - 0.01])
            cylinder(h = wall_d + 0.01, r = LED_r);

    translate([0, depth - LED_spacing/2 - LED_spacing * 7 + tri_hs * 0.2, height - wall_d - 0.01])
        rounded_triangle();
}

module LED_cover() {
    translate([0, 0, wall_d + LED_strip_h])
    rotate([180, 0, 0])
    difference() {
        union() {
            cylinder(h = wall_d + LED_strip_h, r = LED_r - tol/2);
            cylinder(h = LED_strip_h, r1 = LED_r + 0.4, r2 = LED_r - tol/2);
        }
        cylinder(h = wall_d, r = LED_r - LED_strip_h - tol);
    }
}

module LED_cover_triangle() {
    translate([0, 0, wall_d + LED_strip_h])
    rotate([180, 0, 180])
    difference() {
        union() {
            rounded_triangle(h = wall_d + LED_strip_h, s = tri_hs - tol, r = tri_cr);
            hull() {
                translate([0, 0, LED_strip_h])
                    rounded_triangle(h = 0.01, s = tri_hs - tol, r = tri_cr);
                rounded_triangle(h = 0.01, s = tri_hs + 0.4, r = tri_cr);
            }
        }
        rounded_triangle(h = wall_d, s = tri_hs - tol - LED_strip_h, r = tri_cr);
    }
}

module led_strip_tab() {
    rotate([180, 0, 0])
    difference() {
        rotate([-90, 0, 0])
            linear_extrude(height = depth * 0.75)
                dovetail_2d();
        translate([-tail_width, 0, -2.0])
            cube([tail_width * 2, depth * 0.75, 2.0]);
    }
}

// =====================================
// SWITCH MODULES
// =====================================

module switch_hole() {
    translate([-6.5, -6.5, 0])
        cube([13, 13, wall_d]);
        
    cylinder(h = wall_d, r = switch_cap_r*1.2);
    for (a = [0, 180])
        rotate([0, 0, a])
            translate([switch_holder_r - (switch_holder_r - switch_cap_r)/2, 0, 0])
                cylinder(h = wall_d, r = 1.6 + tol);
}

module switch_holder() {
    translate([0, 0, height - wall_d - 6])
    difference() {
        translate([-5, -8.5, -1.5])
            cube([10, 17, 8]);
        translate([-5, -6.5, 0.5])
            cube([10, 13, 6]);
    }
    // Debug visualization
    *%translate([0, 0, height])
        switch_holder_cap();
}

module switch_holder_cap() {
    difference() {
        rotate_extrude($fn = 128) {
            translate([switch_holder_r - 1, 2])
                circle(1);
            square([switch_holder_r, 2]);
            square([switch_holder_r - 1, 3]);
        }
        cylinder(h = 3, r = switch_cap_r + tol);
        cylinder(h = 2 + tol, r = switch_rim_r + tol);
    }
    // Pegs
    for (a = [0, 180])
        rotate([0, 0, a])
        difference(){
            union(){
            translate([switch_holder_r - (switch_holder_r - switch_cap_r)/2, 0, -wall_d-tol])
                cylinder(h = wall_d + tol, r = 1.5);
                
            translate([switch_holder_r - (switch_holder_r - switch_cap_r)/2, 0, -(wall_d + tol) -0.4])
                cylinder(h = 0.4, r2 = 1.5, r1 = 1.5 + tol);
            translate([switch_holder_r - (switch_holder_r - switch_cap_r)/2, 0, -(wall_d + tol) -0.8])
                cylinder(h = 0.4, r2 = 1.5 + tol, r1 = 1.5);
                }
            translate([switch_holder_r - (switch_holder_r - switch_cap_r)/2 - 1.5 - tol, -0.2, -(wall_d + tol) - 0.8])
            cube([3+tol*2, 0.4, wall_d + tol + 0.8]);
            }
}

// =====================================
// SPEAKER MODULES
// =====================================

module speaker_holder() {
    translate([0, depth, height - wall_d])
    rotate([180, 0, 0]) {
        difference() {
            rotate_extrude(angle = 180)
                square([speaker_d/2 + 2, speaker_h + tail_height]);
            translate([0, 0, tail_height])
                cylinder(d = speaker_d + tol * 2, h = speaker_h + tail_height);
            cylinder(d = speaker_d - 2, h = speaker_h + tail_height);
            translate([-tail_width/2 - 2, 0, 0])
                cube([tail_width + 4, speaker_d * 0.57, speaker_h + tail_height]);
            // Correction helping with the seam
            translate([-width/2, 0, 0])
                cube([width, 0.4, height]);
        }

        mirror_x()
            translate([speaker_d/2, speaker_d/2, speaker_h + tail_height])
                mirror([0, 0, 1])
                    standoff(height = speaker_h + tail_height, r = screw_hole_r);
    }
}

module speaker_holder_top() {
    speaker_holder_h = 4;
    difference() {
        union() {
            cylinder(d = speaker_d + 4, h = speaker_holder_h);
            // Supports
            hull() {
                translate([-speaker_d/2,  speaker_d/2, 0]) cylinder(d = standoff_r * 2, h = speaker_holder_h);
                translate([ speaker_d/2, -speaker_d/2, 0]) cylinder(d = standoff_r * 2, h = speaker_holder_h);
            }
            hull() {
                translate([-speaker_d/2, -speaker_d/2, 0]) cylinder(d = standoff_r * 2, h = speaker_holder_h);
                translate([ speaker_d/2,  speaker_d/2, 0]) cylinder(d = standoff_r * 2, h = speaker_holder_h);
            }
        }
        // Countersunk holes
        translate([-speaker_d/2,  speaker_d/2, speaker_holder_h - 2 - countersunk_h + 0.01]) countersunk();
        translate([ speaker_d/2, -speaker_d/2, speaker_holder_h - 2 - countersunk_h + 0.01]) countersunk();
        translate([-speaker_d/2, -speaker_d/2, speaker_holder_h - 2 - countersunk_h + 0.01]) countersunk();
        translate([ speaker_d/2,  speaker_d/2, speaker_holder_h - 2 - countersunk_h + 0.01]) countersunk();
        // Inner cut
        cylinder(d = speaker_d - 4, h = speaker_holder_h);
        // Wire opening
        translate([-10, speaker_d/2 - 7, 0])
            cube([20, 14, speaker_holder_h]);
    }
}

// =====================================
// BATTERY AND POWER MODULES
// =====================================

module battery_holder() {
    pts = [[0, 0], [bcs, 0], [bcs, bcs]];

    difference() {
        union() {
            // Locked corners (front)
            translate([0, batt_offset_y, wall_d])
            mirror_x()
                translate([batt_w/2 - bcs + 2, -2, 0])
                    linear_extrude(batt_h + 0.4)
                        polygon(pts);

            // Open corners (back)
            translate([0, batt_offset_y + batt_d, wall_d])
            mirror_x()
                translate([batt_w/2 - bcs + 2, 2, 0])
                    linear_extrude(batt_h)
                        mirror([0, 1, 0])
                            polygon(pts);
        }
        // Negative battery volume
        translate([-batt_w/2 - tol, batt_offset_y, wall_d - tol])
            cube([batt_w + tol * 2, batt_d, batt_h + tol]);
    }
}

module tp4056_holder() {
    tp4_h = height - tp4056_offset_z - 4.6;
    tp4_d = 22;
    tp4_w = 20;

    translate([width/2 - wall_d, tp4056_offset_y, height - wall_d - tp4_h])
    mirror([1, 0, 0])
    difference() {
        union() {
            translate([27, -5, -4]) cube([3, 10, tp4_h + 4]);
            translate([0, tp4_w/2, 0])
            rotate([90, 0, 0])
            linear_extrude(tp4_w)
                polygon([[0, 0], [4, tp4_h], [9, tp4_h], [9, 0]]);
            translate([tp4_d + 3, -tp4_w/2, tp4_h/2]) cube([5, tp4_w, tp4_h/2]);
        }
        translate([2, -7.2, 0]) cylinder(h = tp4_h, r = 1);
        translate([2,  7.2, 0]) cylinder(h = tp4_h, r = 1);
    }
}

module tp4056_opening() {
    translate([width/2 - wall_d, tp4056_offset_y, tp4056_offset_z])
    rotate([-90, 0, -90])
    linear_extrude(wall_d + 0.01) {
        hull() {
            translate([-3.6, 0, 0]) circle(1.8, $fn = 64);
            translate([ 3.6, 0, 0]) circle(1.8, $fn = 64);
        }
        translate([7.6, 0, 0]) circle(1.4, $fn = 64);  // LED hole
    }
}

module power_switch_opening() {
    translate([width/2 - wall_d - 0.01, power_switch_offs_y, power_switch_offs_z])
        translate([0, -6.5, -5])
            cube([wall_d + 0.01, 13 + tol, 8.6 + tol]);
}

// =====================================
// PCB MODULES HOLDERS
// =====================================

module amp_holder() {
    translate([amp_offset_x, amp_offset_y, height - wall_d])
    rotate([0, 180, 0]) {
        translate([-6.3, 7]) standoff(4, 1);
        translate([-9.2, -5, 0]) cube([2.2, 9, 4]);
        translate([-10.2, -5, 0]) cube([1, 9, 4 + 1]);
        mirror([180, 0, 0]) {
            translate([-6.3, 7]) standoff(4, 1);
            translate([-9.2, -5, 0]) cube([2.2, 9, 4]);
            translate([-10.2, -5, 0]) cube([1, 9, 4 + 1]);
        }
    }
}

module pico_holder() {
    translate([pico_offset_x, pico_offset_y, height - wall_d])
    rotate([0, 0, 90])
    rotate([0, 180, 0]) {
        translate([-22.8, 0, 0]) {  // Front
            translate([0, -5.7, 0]) standoff(4, screw_hole_r);
            translate([0,  5.7, 0]) standoff(4, screw_hole_r);
        }
        translate([24.2, 0, 0]) {  // Bottom
            translate([0, -5.7, 0]) standoff(4, screw_hole_r);
            translate([0,  5.7, 0]) standoff(4, screw_hole_r);
            translate([-2, -4, 0]) cube([6, 8, 4]);
            translate([ 2, -4, 0]) cube([2, 8, 4 + 1]);
        }
    }
}

// =====================================
// LID MODULES
// =====================================

module lid_loop() {
    rotate([90, 0, 0])
    difference() {
        rotate_extrude(angle = 180)
            square([5.4, 5]);
        rotate_extrude(angle = 180)
            square([2.8 + tol, 5]);
    }
}

module lid(has_battery = true) {
    difference() {
        hull() {
            translate([0, width/2, 0])
                cylinder(h = wall_d, r = (width - wall_d * 2)/2 - tol);
            translate([-width/2 + wall_d + tol, depth - 1, 0])
                cube([width - wall_d * 2 - tol * 2, 1, wall_d]);
        }
        // Screw holes
        translate([ width/2 - screw_offset_x, screw_offset_y, countersunk_h + wall_d])
            rotate([0, 180, 0])
                countersunk();
        translate([-width/2 + screw_offset_x, screw_offset_y, countersunk_h + wall_d])
            rotate([0, 180, 0])
                countersunk();
    }
    // Loops
    mirror_x()
        translate([frame_peg_offset_x + tail_width + 4, depth - frame_col_l/2 - tol, wall_d])
            lid_loop();

    if (has_battery) {
        battery_holder();
    }
}

// =====================================
// INNER FRAME MODULE
// =====================================

module inner_frame() {
    mirror_x()
    translate([-width/2 + wall_d, 0, 0]) {
        // Column
        translate([frame_peg_offset_x - tail_width/2, -frame_col_l/2, 0])
            cube([tail_width, frame_col_l, height - wall_d * 2 - 3]);

        // Pegs
        mirror_y()
        translate([frame_peg_offset_x, frame_col_l/2, 0])
        difference() {
            union() {
                rotate([-90, 0, 0])
                    cylinder(h = frame_peg_l - frame_peg_tip, r = 2.3);
                translate([0, frame_peg_l - frame_peg_tip, 0])
                rotate([-90, 0, 0])
                    cylinder(h = frame_peg_tip, r1 = 2.3, r2 = 0.4);
            }
            translate([-2.3, 0, -2.3 * 2])
                cube([2.3 * 2, frame_peg_l, 2.3 * 2]);
        }

        // Bar
        translate([tol, -frame_col_l/2, 0])
            cube([width/2 - tol * 2, frame_col_l, 4]);

        // Dovetail
        translate([frame_peg_offset_x, -frame_col_l/2, height - wall_d * 2])
        rotate([-90, 0, 0])
        linear_extrude(height = frame_col_l)
            dovetail_2d();
    }
}

// =====================================
// LOGO MODULE
// =====================================

module logo_pocket_cut() {
    translate([-width/2, depth - logo_w/2, height * 0.38 - logo_h/2])
    rotate([90, 0, 90])
    minkowski() {
        logo_pocket();
        cylinder(h = 0.8, r = tol * 2);
    }
}

// =====================================
// ENCLOSURE ASSEMBLY
// =====================================

module enclosure_ledges() {
    r = 5;
    // Ledges, sides
    mirror_x()
    translate([-width/2 + wall_d, depth - r * 2, wall_d + tol])
    rotate([90, 0, 0])
        ledge(size = 2, thickness = depth - width/2);

    // Ledge, front
    translate([-r * 2, wall_d, wall_d + tol])
    rotate([90, 0, 90])
        ledge(size = 1.6, thickness = r * 4);
}

module enclosure_standoffs() {
    w = width - wall_d * 2;
    intersection() {
        mirror_x()
            translate([width/2 - screw_offset_x, screw_offset_y, wall_d])
                standoff(height - wall_d * 2);

        translate([0, w/2 + wall_d - 0.01, 0]) {
            translate([0, 0, height_3_4])
                cylinder(h = height/4, r1 = w/2, r2 = w/2 - height/8);
            cylinder(h = height_3_4, r = w/2);
        }
    }
}

module enclosure(has_circuit = true) {
    $fn = 128;
    difference() {
        shell();
        translate([0, wall_d, -wall_d])
            shell(w = width - wall_d * 2);

        // Speaker openings
        mirror_x()
        translate([0, depth, height/2])
        for (r = [-30 : 2 : 5])
            rotate([0, 0, r])
                translate([10, 0, 0])
                    cylinder(r = 1.5, h = 30);

        // Switch holes
        for (pos = switch_positions)
            translate([pos[0], pos[1], height - wall_d])
                switch_hole();

        LED_openings();

        if (has_circuit) {
            power_switch_opening();
            tp4056_opening();
            logo_pocket_cut();
        } else {
            mirror([1, 0, 0])
                logo_pocket_cut();
        }
    }

    enclosure_ledges();
    enclosure_standoffs();

    // LED strip dovetail, female
    difference() {
        translate([7, depth - tol - tail_size/2 - 1, height - wall_d - tail_height])
        rotate([0, 0, 180])
            cube([14, LED_spacing * 7.17, tail_height]);
        translate([0, depth * 0.25, height - wall_d])
        rotate([-90, 0, 0])
        linear_extrude(height = depth * 0.75)
            dovetail_2d();
    }

    // Frame dovetail, female
    mirror_x()
    translate([frame_peg_offset_x + 5, depth - tol - frame_col_l/2, height - wall_d - tail_height])
    difference() {
        cube([tail_width + 8, frame_col_l/2, tail_height]);
        for (i = [1, -1])
            translate([(tail_width + 8)/2 - tol * i, 0, tail_height])
            rotate([-90, 0, 0])
            linear_extrude(height = frame_col_l/2)
                dovetail_2d();
    }

    speaker_holder();

    // Switch holders
    for (pos = switch_positions)
        translate([pos[0], pos[1], 0])
            switch_holder();

    if (has_circuit) {
        tp4056_holder();
        pico_holder();
        amp_holder();
    }
}

// =====================================
// MAIN ASSEMBLY
// =====================================

// Enclosure A (with circuit)
mirror([0, 0, 1])
    enclosure();

// Enclosure B (without circuit)
translate([0, depth * 2 + 1, 0])
rotate([0, 0, 180])
mirror([0, 0, 1])
    enclosure(has_circuit = false);

// LED cover
translate([width * 0.6, 0, 0])
    LED_cover();

// LED cover triangle
translate([-width * 0.6, 0, 0])
    LED_cover_triangle();

// Inner frame
color("cyan")
translate([0, depth, -wall_d])
rotate([0, 180, 0])
    inner_frame();

// Speaker holder top
color("green")
translate([-width * 1.2, depth * 0.2, 0])
    speaker_holder_top();

// Lid A
*color("gold")
lid();

// Lid B
*color("gold")
translate([0, depth * 2 + 1, 0])
rotate([0, 0, 180])
lid(has_battery = false);

// LED strip tab
color("white")
translate([-width * 0.8, depth/2, 0])
    led_strip_tab();

// Switch holder cap
mirror([0,0,1])
switch_holder_cap();

// Logo display
translate([60, 0, 0]) {
    color("white")
        logo();
    logo_pocket();
}
