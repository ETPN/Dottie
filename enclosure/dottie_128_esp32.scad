// Dottie 1.28" (GC9A01 + ESP-WROOM-32 + Breakout PCBs) 52mm Gauge Shell
// Tool-free 4-lug 30-deg bayonet twist-lock rear cap + slide-in PCB sled.
// All dimensions in millimeters.

part = "assembly"; // "assembly" | "body" | "sled" | "rear_cap"
$fn = 96;

// --- Shared 52mm Pod Interface ---
barrel_od        = 51.7;   // Fits standard 52mm (2-1/16") gauge pod & snap stand
barrel_id        = 46.8;   // 2.45mm wall thickness (R = 23.4)
bezel_od         = 64.0;   // Chamfered front bezel (clears 38.8x46.4mm PCB corners)
bezel_len        = 8.5;
total_len        = 74.0;   // Deep barrel for ESP-WROOM-32 + rear connectors

// --- 1.28" GC9A01 Display Cutout & Pocket ---
view_dia         = 32.8;   // Active area 32.4mm + 0.4mm clearance
front_wall       = 2.4;
pcb_w            = 38.8;   // 38.03mm PCB + clearance
pcb_h            = 46.4;   // 45.80mm PCB + clearance
pcb_pocket_depth = 4.2;

// --- Dual-Deck Axial Sled ---
sled_len         = 57.6;   // Snugly trapped when bayonet cap locks in
sled_rail_w      = 45.8;   // 0.5mm radial clearance inside 46.8mm ID
esp_w            = 29.0;   // ESP-WROOM-32 width
deck_gap         = 15.5;   // Clearance above lower deck for ESP32 + headers

module bayonet_ledge_arc(r_in_ledge, r_out_wall, h, center_deg, span_deg) {
    rotate([0, 0, center_deg - span_deg / 2])
        rotate_extrude(angle = span_deg)
            polygon([[r_in_ledge, 0], [r_out_wall, 0], [r_out_wall, h], [r_in_ledge, h]]);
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
    }

    // Internal axial sled guide rails (left & right, starting behind display pocket)
    rail_len = total_len - (front_wall + pcb_pocket_depth + 10.5);
    for (sx = [-1, 1]) {
        translate([sx * (barrel_id / 2 - 2.2), 0, front_wall + pcb_pocket_depth + 0.2]) {
            translate([-1.5, -5.5, 0])
                cube([3.0, 2.2, rail_len]);
            translate([-1.5, 3.3, 0])
                cube([3.0, 2.2, rail_len]);
        }
    }

    // 4x internal bayonet retention ledges (20, 110, 200, 290 deg; 28 deg span)
    // 45-deg support-free ramp from z = total_len - 6.0 to total_len - 3.6, then solid R=21.0 to total_len
    for (a = [20, 110, 200, 290]) {
        rotate([0, 0, a - 14])
            rotate_extrude(angle = 28)
                polygon([
                    [23.4, total_len - 6.0],
                    [23.6, total_len - 6.0],
                    [23.6, total_len],
                    [21.0, total_len],
                    [21.0, total_len - 3.6]
                ]);
    }
}

module dottie_128_pcb_sled() {
    rail_span = sled_rail_w;
    difference() {
        union() {
            for (sx = [-1, 1]) {
                translate([sx * (rail_span / 2 - 2.0) - 2.0, -2.5, 0])
                    cube([4.0, 5.0, sled_len]);
            }
            translate([-(esp_w / 2 + 2.2), -10.5, 0])
                cube([esp_w + 4.4, 2.2, sled_len]);
            for (sx = [-1, 1]) {
                translate([sx * (esp_w / 2 + 1.1) - 1.1, -10.5, 0])
                    cube([2.2, 6.5, sled_len]);
            }
            for (sx = [-1, 1], sz = [4.0, sled_len - 8.0]) {
                translate([sx * (esp_w / 2 + 1.1) - 1.5, -8.5, sz])
                    cube([3.0, deck_gap + 2.0, 4.0]);
            }
            translate([-18.5, deck_gap - 9.0, 0])
                cube([37.0, 2.2, sled_len]);
            translate([11.5, deck_gap - 6.8, 12.0])
                rotate([-90, 0, 0])
                    difference() {
                        cylinder(d = 15.2, h = 6.0);
                        translate([0, 0, -0.5])
                            cylinder(d = 12.4, h = 7.0);
                    }
        }
        translate([-6.0, deck_gap - 10.0, 8.0])
            cube([12.0, 4.0, 12.0]);
        translate([-6.0, deck_gap - 10.0, sled_len - 18.0])
            cube([12.0, 4.0, 10.0]);
    }
}

module dottie_128_rear_cap() {
    cap_t = 3.6;
    difference() {
        union() {
            // Outer fluted finger-grip disk
            cylinder(d = barrel_od, h = cap_t);
            // Spigot neck (clears R=21.0 body ledges)
            translate([0, 0, cap_t])
                cylinder(r = 20.6, h = 6.0);
            // 4x 45-deg ramped bayonet locking lugs (centered at 65, 155, 245, 335 deg; 26 deg span)
            for (a = [65, 155, 245, 335]) {
                rotate([0, 0, a - 13])
                    rotate_extrude(angle = 26)
                        polygon([
                            [18.6, cap_t + 1.2],
                            [20.6, cap_t + 1.2],
                            [23.0, cap_t + 3.6],
                            [23.0, cap_t + 6.0],
                            [18.6, cap_t + 6.0]
                        ]);
            }
        }
        // Hollow spigot bore inside R = 18.6
        translate([0, 0, cap_t])
            cylinder(r = 18.6, h = 7.0);

        // USB cable cutout (bottom)
        translate([-6.0, -14.0, -1])
            cube([12.0, 8.0, cap_t + 2]);

        // MicroSD card slot access (upper-left)
        translate([-12.5, 6.8, -1])
            cube([14.0, 3.4, cap_t + 2]);

        // MODE button hole (upper-right)
        translate([8.5, 8.5, -1])
            cylinder(d = 7.2, h = cap_t + 2);

        // GPS UART cable pass-through (top)
        translate([0, 14.2, -1])
            cylinder(d = 4.5, h = cap_t + 2);

        // Acoustic vent slots for mic & buzzer
        for (sy = [-2.5, 0.5, 3.5]) {
            translate([-7.5, sy - 0.8, -1])
                cube([15.0, 1.6, cap_t + 2]);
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
    translate([0, 0, 6.8]) color("cyan", 0.75) dottie_128_pcb_sled();
    translate([0, 0, total_len + 12.0]) rotate([0, 180, 0]) color("orange", 0.85) dottie_128_rear_cap();
}
