// Dottie 1.85" (Waveshare ESP32-S3-LCD-1.85 Without Touch) Gauge Shell
// Tool-free 4-lug 45-deg bayonet twist-lock rear cap.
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
collar_len       = 12.9;   // Front collar housing 50mm Waveshare PCB + 45-deg internal taper
rear_len         = 25.5;   // Rear speaker & connector chamber (total 38.4mm)
total_len        = collar_len + rear_len;

module dottie_185_body() {
    r_in = barrel_id / 2;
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
            cylinder(d = pcb_pocket_dia, h = pcb_pocket_depth);

        // 45-deg support-free internal taper from PCB pocket to rear barrel ID
        translate([0, 0, front_wall + pcb_pocket_depth - 0.01])
            cylinder(d1 = pcb_pocket_dia, d2 = barrel_id, h = (pcb_pocket_dia - barrel_id) / 2 + 0.02);

        // Rear chamber for 20x30mm 8-ohm 2W speaker + wiring
        translate([0, 0, collar_len])
            cylinder(d = barrel_id, h = total_len);
    }

    // 4x internal bayonet retention ledges (45, 135, 225, 315 deg; 28 deg span)
    for (a = [45, 135, 225, 315]) {
        rotate([0, 0, a - 14])
            rotate_extrude(angle = 28)
                polygon([
                    [r_in, total_len - 4.8],
                    [r_in + 0.2, total_len - 4.8],
                    [r_in + 0.2, total_len],
                    [r_in - 2.4, total_len],
                    [r_in - 2.4, total_len - 2.4]
                ]);
    }
}

module dottie_185_rear_cap() {
    cap_t = 3.6;
    r_in = barrel_id / 2;
    difference() {
        union() {
            cylinder(d = barrel_od, h = cap_t);
            translate([0, 0, cap_t])
                cylinder(r = r_in - 3.1, h = 7.4);
            // 4x 45-deg ramped bayonet locking lugs (45, 135, 225, 315 deg; 26 deg span)
            for (a = [45, 135, 225, 315]) {
                rotate([0, 0, a - 13])
                    rotate_extrude(angle = 26)
                        polygon([
                            [r_in - 5.3, cap_t + 2.5],
                            [r_in - 3.1, cap_t + 2.5],
                            [r_in - 0.6, cap_t + 5.0],
                            [r_in - 0.6, cap_t + 7.4],
                            [r_in - 5.3, cap_t + 7.4]
                        ]);
            }
        }
        translate([0, 0, cap_t])
            cylinder(r = r_in - 5.3, h = 8.4);

        // Bottom USB-C right-angle cable slot
        translate([-6.0, -14.75, -1])
            cube([12.0, 7.5, cap_t + 2]);

        // Top GPS UART pass-through
        translate([0, 14.0, -1])
            cylinder(d = 4.5, h = cap_t + 2);

        // 2030 Speaker acoustic grille slots
        for (sy = [-4.5, -1.5, 1.5, 4.5]) {
            translate([-10.0, sy - 0.8, -1])
                cube([20.0, 1.6, cap_t + 2]);
        }
    }
}

if (part == "body") {
    dottie_185_body();
} else if (part == "rear_cap") {
    dottie_185_rear_cap();
} else {
    dottie_185_body();
    translate([0, 0, total_len + 12.0]) rotate([0, 180, 0]) color("orange", 0.85) dottie_185_rear_cap();
}
