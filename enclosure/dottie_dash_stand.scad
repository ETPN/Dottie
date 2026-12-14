// Dottie Shared Detachable 52mm On-Dash Split-Clamp Stand
// Fits both dottie_128_body and dottie_185_body (51.7mm OD barrel).
// All dimensions in millimeters.

barrel_od    = 51.7;
collar_id    = barrel_od + 0.4; // 52.1mm slip-fit before clamping
collar_od    = 59.5;
collar_depth = 26.0;
tilt_deg     = 12.0;            // Driver-facing upward tilt
base_w       = 58.0;
base_d       = 32.0;
base_h       = 4.5;
$fn = 96;

module dottie_dash_stand() {
    ring_cy = collar_od / 2 + 8.0;

    difference() {
        union() {
            // Flat VHB / screw mounting base
            translate([-base_w / 2, -base_d / 2, 0])
                cube([base_w, base_d, base_h]);

            // Flared neck connecting base to tilted collar
            hull() {
                translate([-20.0, -12.0, base_h - 0.5])
                    cube([40.0, 24.0, 1.0]);
                translate([0, 0, ring_cy])
                    rotate([90 - tilt_deg, 0, 0])
                        translate([0, 0, -collar_depth / 2])
                            cylinder(d = collar_od - 4.0, h = collar_depth);
            }

            // Tilted split-clamp 52mm collar
            translate([0, 0, ring_cy])
                rotate([90 - tilt_deg, 0, 0])
                    translate([0, 0, -collar_depth / 2]) {
                        cylinder(d = collar_od, h = collar_depth);
                        // Top M3 pinch-clamp ears
                        translate([-7.0, collar_od / 2 - 2.0, 0])
                            cube([14.0, 11.0, collar_depth]);
                    }
        }

        // Collar 52.1mm inner bore
        translate([0, 0, ring_cy])
            rotate([90 - tilt_deg, 0, 0])
                translate([0, 0, -collar_depth / 2 - 1.0])
                    cylinder(d = collar_id, h = collar_depth + 2.0);

        // Top 2.5mm pinch split slot
        translate([0, 0, ring_cy])
            rotate([90 - tilt_deg, 0, 0])
                translate([-1.25, collar_id / 2 - 2.0, -collar_depth / 2 - 1.0])
                    cube([2.5, 16.0, collar_depth + 2.0]);

        // M3 pinch bolt hole through top ears
        translate([0, 0, ring_cy])
            rotate([90 - tilt_deg, 0, 0])
                translate([-10.0, collar_od / 2 + 4.0, 0])
                    rotate([0, 90, 0])
                        cylinder(d = 3.4, h = 20.0);

        // 2x M4 base mounting holes (optional if not using 3M VHB tape)
        for (sx = [-1, 1]) {
            translate([sx * 21.0, 0, -0.5])
                cylinder(d = 4.4, h = base_h + 1.0);
        }

        // Under-neck cable routing arch
        translate([-7.5, -base_d / 2 - 1.0, base_h - 0.5])
            cube([15.0, base_d + 2.0, 6.0]);
    }
}

dottie_dash_stand();
