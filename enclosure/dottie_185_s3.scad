// Dottie 1.85" (Waveshare ESP32-S3-LCD-1.85 Without Touch) Gauge Shell
// Supports 52mm stepped automotive pod mode (default) or 60mm straight JDM pod mode.
// All dimensions in millimeters.

part = "assembly"; // "assembly" | "body" | "rear_cap"
pod_mode = "52mm"; // "52mm" | "60mm"
$fn = 96;

// --- Waveshare ESP32-S3-LCD-1.85 Dimensions ---
active_view_dia  = 45.8;   // 45.68mm active area + 0.12mm clearance
pcb_pocket_dia   = 50.6;   // Fits 48.08 x 49.95mm board cleanly
front_wall       = 2.2;
pcb_pocket_depth = 8.8;    // Display + ESP32-S3 board stack

// --- Housing Dimensions ---
bezel_od         = (pod_mode == "60mm") ? 63.0 : 58.6;
barrel_od        = (pod_mode == "60mm") ? 59.7 : 51.7;
barrel_id        = (pod_mode == "60mm") ? 54.0 : 46.8;
collar_len       = 11.0;   // Front collar housing the 50mm Waveshare PCB
rear_len         = 25.5;   // Rear speaker & connector chamber (total 36.5mm)
total_len        = collar_len + rear_len;
bolt_bcd         = (pod_mode == "60mm") ? 48.0 : 42.0;

module rear_cap_bolts(dia) {
    for (a = [45, 135, 225, 315]) {
        rotate([0, 0, a])
            translate([bolt_bcd / 2, 0, -1])
                cylinder(d = dia, h = 14);
    }
}

module dottie_185_body() {
    difference() {
        union() {
            // Chamfered front bezel collar
            cylinder(d1 = bezel_od - 2.4, d2 = bezel_od, h = 2.0);
            translate([0, 0, 2.0])
                cylinder(d = bezel_od, h = collar_len - 2.0);
            // Stepped rear 52mm (or 60mm) barrel
            translate([0, 0, collar_len])
                cylinder(d = barrel_od, h = rear_len);
        }

        // Front viewing aperture + 45 deg chamfer
        translate([0, 0, -0.5])
            cylinder(d1 = active_view_dia + 2.2, d2 = active_view_dia, h = front_wall + 0.5);

        // Front Waveshare PCB pocket
        translate([0, 0, front_wall])
            cylinder(d = pcb_pocket_dia, h = pcb_pocket_depth + 0.2);

        // Rear chamber for 20x30mm 8-ohm 2W speaker + wiring
        translate([0, 0, front_wall + pcb_pocket_depth])
            cylinder(d = barrel_id, h = total_len);

        // 4x M2.5 rear cap pilot holes
        translate([0, 0, total_len - 10])
            rear_cap_bolts(2.1);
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

module dottie_185_rear_cap() {
    cap_t = 4.0;
    spigot_h = 3.0;
    difference() {
        union() {
            cylinder(d = barrel_od, h = cap_t);
            translate([0, 0, cap_t])
                cylinder(d = barrel_id - 0.5, h = spigot_h);
        }
        // Hollow spigot
        translate([0, 0, cap_t - 0.1])
            cylinder(d = barrel_id - 4.5, h = spigot_h + 0.5);

        // 4x M2.5 mounting holes
        rear_cap_bolts(2.8);

        // 2x M4 rear U-bracket mounting holes
        for (sx = [-1, 1]) {
            translate([sx * 17.0, 0, -1])
                cylinder(d = 4.3, h = cap_t + spigot_h + 2);
        }

        // Bottom USB-C right-angle cable slot
        translate([-6.0, -15.5, -1])
            cube([12.0, 8.0, cap_t + spigot_h + 2]);

        // Top GPS UART pass-through
        translate([0, 14.5, -1])
            cylinder(d = 4.5, h = cap_t + spigot_h + 2);

        // 2030 Speaker acoustic grille slots
        for (sy = [-4.5, -1.5, 1.5, 4.5]) {
            translate([-11.0, sy - 0.8, -1])
                cube([22.0, 1.6, cap_t + spigot_h + 2]);
        }
    }
}

if (part == "body") {
    dottie_185_body();
} else if (part == "rear_cap") {
    dottie_185_rear_cap();
} else {
    dottie_185_body();
    translate([0, 0, total_len + 8.0]) color("orange", 0.85) dottie_185_rear_cap();
}
