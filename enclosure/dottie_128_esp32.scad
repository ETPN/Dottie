// Dottie 1.28" (GC9A01 + ESP-WROOM-32 + Breakout PCBs) 52mm Gauge Shell
// Tool-free 4-lug 45-deg bayonet twist-lock rear cap + slide-in PCB sled.
// All dimensions in millimeters.

part = "assembly"; // "assembly" | "body" | "sled" | "rear_cap"
$fn = 96;

// --- Shared 52mm Pod Interface ---
barrel_od        = 51.7;   // Fits standard 52mm (2-1/16") gauge pod & snap stand
barrel_id        = 46.8;   // 2.45mm wall thickness (R = 23.4)
bezel_od         = 67.0;   // Chamfered front bezel (clears 39.4mm round + 29.0x27.8mm pin tab)
bezel_len        = 22.0;   // Deep front collar for keyhole PCB pocket + 45-deg Dupont wire bay
total_len        = 74.0;   // Deep barrel for ESP-WROOM-32 + rear connectors

// --- 1.28" GC9A01 Display Cutout & Asymmetric Keyhole Pocket ---
view_dia         = 32.8;   // Active area 32.4mm + 0.4mm clearance
front_wall       = 2.4;
pcb_dia          = 39.4;   // 38.0mm round PCB + 0.7mm radial clearance
pcb_tab_w        = 29.0;   // 27mm 7-pin tab width + clearance
pcb_tab_reach    = 27.8;   // 26.5mm 7-pin tab reach from LCD center + 1.3mm clearance
pcb_pocket_depth = 4.4;

// --- Dual-Deck Axial Sled ---
sled_len         = 57.6;   // Snugly trapped when bayonet cap locks in
sled_rail_w      = 45.0;   // 0.9mm radial clearance inside 46.8mm ID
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

        // Recessed asymmetric keyhole display PCB pocket (round LCD + 7-pin tab)
        translate([0, 0, front_wall]) {
            cylinder(d = pcb_dia, h = pcb_pocket_depth + 0.05);
            translate([-pcb_tab_w / 2, -pcb_tab_reach, 0])
                cube([pcb_tab_w, pcb_tab_reach, pcb_pocket_depth + 0.05]);
        }

        // Rear 7-pin header / Dupont wire relief bay + 45-deg support-free taper to barrel bore
        translate([0, 0, front_wall + pcb_pocket_depth]) {
            cylinder(d = barrel_id, h = 7.2);
            translate([-pcb_tab_w / 2, -pcb_tab_reach, 0])
                cube([pcb_tab_w, pcb_tab_reach, 7.2]);
        }
        hull() {
            translate([0, 0, 13.95]) {
                cylinder(d = barrel_id, h = 0.1);
                translate([-pcb_tab_w / 2, -pcb_tab_reach, 0])
                    cube([pcb_tab_w, pcb_tab_reach, 0.1]);
            }
            translate([0, 0, 21.95])
                cylinder(d = barrel_id, h = 0.1);
        }

        // Main internal barrel bore
        translate([0, 0, 22.0])
            cylinder(d = barrel_id, h = total_len);
    }

    // Internal axial sled guide rails (left & right, starting behind Dupont taper)
    rail_len = 40.5;
    for (sx = [-1, 1]) {
        translate([sx * (barrel_id / 2 - 2.2), 0, 22.5]) {
            translate([-1.5, -5.4, 0])
                cube([3.0, 2.2, rail_len]);
            translate([-1.5, 3.2, 0])
                cube([3.0, 2.2, rail_len]);
        }
    }

    // 4x internal bayonet retention ledges (45, 135, 225, 315 deg; 28 deg span)
    // 45-deg support-free ramp from z = total_len - 4.8 to total_len - 2.4, then solid R=21.0 to total_len
    for (a = [45, 135, 225, 315]) {
        rotate([0, 0, a - 14])
            rotate_extrude(angle = 28)
                polygon([
                    [23.4, total_len - 4.8],
                    [23.6, total_len - 4.8],
                    [23.6, total_len],
                    [21.0, total_len],
                    [21.0, total_len - 2.4]
                ]);
    }
}

module dottie_128_pcb_sled() {
    rail_span = sled_rail_w;
    difference() {
        union() {
            for (sx = [-1, 1]) {
                translate([sx * (rail_span / 2 - 2.0) - 2.0, -2.2, 0])
                    cube([4.0, 4.4, sled_len]);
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
            translate([-17.5, deck_gap - 9.0, 0])
                cube([35.0, 2.2, sled_len]);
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
                cylinder(r = 20.3, h = 7.4);
            // 4x 45-deg ramped bayonet locking lugs (centered at 45, 135, 225, 315 deg; 26 deg span)
            for (a = [45, 135, 225, 315]) {
                rotate([0, 0, a - 13])
                    rotate_extrude(angle = 26)
                        polygon([
                            [18.1, cap_t + 2.5],
                            [20.3, cap_t + 2.5],
                            [22.8, cap_t + 5.0],
                            [22.8, cap_t + 7.4],
                            [18.1, cap_t + 7.4]
                        ]);
            }
        }
        // Hollow spigot bore inside R = 18.1
        translate([0, 0, cap_t])
            cylinder(r = 18.1, h = 8.4);

        // USB cable cutout (bottom)
        translate([-6.0, -14.0, -1])
            cube([12.0, 8.0, cap_t + 2]);

        // MicroSD card slot access (upper-left)
        translate([-12.5, 6.8, -1])
            cube([14.0, 3.4, cap_t + 2]);

        // MODE button socket (3x6x5mm 2-pin DIP tact switch, 6.3x3.8mm press-fit)
        translate([8.5 - 3.15, 8.5 - 1.9, -1])
            cube([6.3, 3.8, cap_t + 2]);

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
