// Dottie 1.28" (GC9A01 + ESP-WROOM-32 + Breakout PCBs) 52mm Gauge Shell
// All dimensions in millimeters.

part = "assembly"; // "assembly" | "body" | "sled" | "rear_cap"
$fn = 96;

// --- Shared 52mm Pod Interface ---
barrel_od        = 51.7;   // Fits standard 52mm (2-1/16") gauge pod
barrel_id        = 46.8;   // 2.45mm wall thickness
bezel_od         = 64.0;   // Chamfered front automotive bezel (clears 38.8x46.4mm PCB corners)
bezel_len        = 8.5;
total_len        = 74.0;   // Deep barrel for ESP-WROOM-32 + rear connectors
bolt_bcd         = 42.0;   // 4x M2.5 rear cap bolt circle

// --- 1.28" GC9A01 Display Cutout & Pocket ---
view_dia         = 32.8;   // Active area 32.4mm + 0.4mm clearance
front_wall       = 2.4;
pcb_w            = 38.8;   // 38.03mm PCB + clearance
pcb_h            = 46.4;   // 45.80mm PCB + clearance
pcb_pocket_depth = 4.2;

// --- Dual-Deck Axial Sled ---
sled_len         = 58.0;
sled_rail_w      = 45.8;   // 0.5mm radial clearance inside 46.8mm ID
esp_w            = 29.0;   // ESP-WROOM-32 width
esp_h_clear      = 3.5;    // Underside solder pin clearance
deck_gap         = 15.5;   // Clearance above lower deck for ESP32 + headers

module rear_cap_bolts(dia) {
    for (a = [45, 135, 225, 315]) {
        rotate([0, 0, a])
            translate([bolt_bcd / 2, 0, -1])
                cylinder(d = dia, h = 16);
    }
}

module dottie_128_body() {
    difference() {
        union() {
            // Chamfered front bezel
            cylinder(d1 = bezel_od - 2.4, d2 = bezel_od, h = 2.0);
            translate([0, 0, 2.0])
                cylinder(d = bezel_od, h = bezel_len - 2.0);
            // Main 52mm barrel
            translate([0, 0, bezel_len])
                cylinder(d = barrel_od, h = total_len - bezel_len);
        }

        // Front viewing aperture + 45 deg chamfer
        translate([0, 0, -0.5])
            cylinder(d1 = view_dia + 2.2, d2 = view_dia, h = front_wall + 0.5);

        // Recessed front display PCB pocket
        translate([-pcb_w / 2, -pcb_h / 2, front_wall])
            cube([pcb_w, pcb_h, pcb_pocket_depth + 0.5]);

        // Main internal barrel bore
        translate([0, 0, front_wall + pcb_pocket_depth])
            cylinder(d = barrel_id, h = total_len);

        // Rear cap M2.5 pilot holes (2.1mm for M2.5 self-tapping / heat-set)
        translate([0, 0, total_len - 10])
            rear_cap_bolts(2.1);
    }

    // Internal axial sled guide rails (left & right, starting behind display pocket)
    rail_len = total_len - (front_wall + pcb_pocket_depth + 6.0);
    for (sx = [-1, 1]) {
        translate([sx * (barrel_id / 2 - 2.2), 0, front_wall + pcb_pocket_depth + 2.0]) {
            translate([-1.5, -5.5, 0])
                cube([3.0, 2.2, rail_len]);
            translate([-1.5, 3.3, 0])
                cube([3.0, 2.2, rail_len]);
        }
    }

    // 4x internal rear screw bosses
    for (a = [45, 135, 225, 315]) {
        rotate([0, 0, a])
            translate([bolt_bcd / 2, 0, total_len - 10.0])
                difference() {
                    cylinder(d = 5.6, h = 10.0);
                    translate([0, 0, -0.5])
                        cylinder(d = 2.1, h = 11.0);
                }
    }
}

module dottie_128_pcb_sled() {
    // Lower deck floor & rails (holds ESP-WROOM-32 upside down or upright with pin clearance)
    rail_span = sled_rail_w;
    difference() {
        union() {
            // Side guide rails
            for (sx = [-1, 1]) {
                translate([sx * (rail_span / 2 - 2.0) - 2.0, -2.5, 0])
                    cube([4.0, 5.0, sled_len]);
            }
            // Lower bridge floor (under ESP-WROOM-32)
            translate([-(esp_w / 2 + 2.2), -10.5, 0])
                cube([esp_w + 4.4, 2.2, sled_len]);
            // Side retention cheeks for ESP-WROOM-32
            for (sx = [-1, 1]) {
                translate([sx * (esp_w / 2 + 1.1) - 1.1, -10.5, 0])
                    cube([2.2, 6.5, sled_len]);
            }
            // Mezzanine support pillars (4 corners)
            for (sx = [-1, 1], sz = [4.0, sled_len - 8.0]) {
                translate([sx * (esp_w / 2 + 1.1) - 1.5, -8.5, sz])
                    cube([3.0, deck_gap + 2.0, 4.0]);
            }
            // Upper mezzanine deck (GY-521 MPU6050 + WWZMDiB MicroSD + MAX4466 Mic + 12mm Buzzer)
            translate([-18.5, deck_gap - 9.0, 0])
                cube([37.0, 2.2, sled_len]);
            // 12mm Buzzer retention ring on upper deck
            translate([11.5, deck_gap - 6.8, 12.0])
                rotate([-90, 0, 0])
                    difference() {
                        cylinder(d = 15.2, h = 6.0);
                        translate([0, 0, -0.5])
                            cylinder(d = 12.4, h = 7.0);
                    }
        }
        // Wire routing slots through mezzanine
        translate([-6.0, deck_gap - 10.0, 8.0])
            cube([12.0, 4.0, 12.0]);
        translate([-6.0, deck_gap - 10.0, sled_len - 18.0])
            cube([12.0, 4.0, 10.0]);
    }
}

module dottie_128_rear_cap() {
    cap_t = 4.0;
    spigot_h = 3.0;
    difference() {
        union() {
            cylinder(d = barrel_od, h = cap_t);
            translate([0, 0, cap_t])
                cylinder(d = barrel_id - 0.5, h = spigot_h);
        }
        // Hollow spigot center
        translate([0, 0, cap_t - 0.1])
            cylinder(d = barrel_id - 4.5, h = spigot_h + 0.5);

        // 4x M2.5 mounting holes
        rear_cap_bolts(2.8);

        // 2x M4 rear U-bracket mounting holes (34mm spacing)
        for (sx = [-1, 1]) {
            translate([sx * 17.0, 0, -1])
                cylinder(d = 4.3, h = cap_t + spigot_h + 2);
        }

        // USB cable cutout (bottom)
        translate([-6.5, -14.5, -1])
            cube([13.0, 9.0, cap_t + spigot_h + 2]);

        // MicroSD card slot access (upper-left)
        translate([-15.0, 7.5, -1])
            cube([15.0, 3.6, cap_t + spigot_h + 2]);

        // MODE button hole (7.2mm panel mount)
        translate([12.0, 9.5, -1])
            cylinder(d = 7.2, h = cap_t + spigot_h + 2);

        // GPS UART cable pass-through
        translate([0, 14.5, -1])
            cylinder(d = 4.5, h = cap_t + spigot_h + 2);

        // Acoustic vent slots for mic & buzzer
        for (sy = [-3.0, 0.0, 3.0]) {
            translate([-8.0, sy - 0.8, -1])
                cube([16.0, 1.6, cap_t + spigot_h + 2]);
        }
    }
}

if (part == "body") {
    dottie_128_body();
} else if (part == "sled") {
    dottie_128_pcb_sled();
} else if (part == "rear_cap") {
    dottie_128_rear_cap();
} else {
    dottie_128_body();
    translate([0, 0, 10.0]) color("cyan", 0.75) dottie_128_pcb_sled();
    translate([0, 0, total_len + 8.0]) color("orange", 0.85) dottie_128_rear_cap();
}
