// ==========================================================
//  TEST PRINT 2 - a mini base: floor, 4 M2 standoffs, and the
//  back wall with the USB-C hole.
//  Checks: perfboard holes line up with the standoffs, and a
//  USB-C cable plugs in all the way with the board screwed down.
//
//  Print as exported (floor on the bed). PLA, 0.2 mm, no supports.
//  Perfboard: XIAO's USB-C edge toward the wall. 4x M2 x 10 bolts (x 8
//  just about) go up from UNDER the floor (heads hide in round recesses),
//  through the 4 mm standoffs and the board; hold an M2 nut on top of
//  the board with a finger while you turn the bolt.
//  v2: USB hole ~12% smaller, standoffs 8 -> 4 mm, 12 mm wire room each side.
// ==========================================================

include <params.scad>

side_gap = pb_side_gap;            // wire room left and right of the perfboard
back_gap = usb_overhang + 0.5;     // perfboard back edge -> inside face of the back wall
out_w    = pb_w + 2*side_gap + 2*wall;
depth    = wall + back_gap + pb_d + pb_front_gap;

// Back wall runs along x at y = 0..wall. Standing behind the clock
// looking at the port, +x is to your RIGHT.
pb_cx  = out_w/2;
pb_cy  = wall + back_gap + pb_d/2;
pb_top = floor_t + pb_standoff_h + pb_t;
usb_x  = pb_cx + usb_off_x;
usb_z  = pb_top + usb_centre_above_pb;
wall_h = usb_z + usb_hole_h/2 + 6;

module pb_holes_xy() {
  for (sx = [-1, 1], sy = [-1, 1])
    translate([pb_cx + sx*pb_hole_dx/2, pb_cy + sy*pb_hole_dy/2]) children();
}

difference() {
  union() {
    cube([out_w, depth, floor_t]);   // floor
    cube([out_w, wall, wall_h]);     // back wall

    // triangular braces so the wall doesn't wobble
    for (x = [0, out_w - wall])
      hull() {
        translate([x, 0, 0]) cube([wall, wall, wall_h]);
        translate([x, 0, 0]) cube([wall, 15, floor_t]);
      }

    // M2 standoffs
    pb_holes_xy() translate([0, 0, floor_t - 0.01])
      cylinder(d = pb_standoff_d, h = pb_standoff_h + 0.01);
  }

  // M2 bolt holes straight through, with a round recess underneath for the bolt head
  pb_holes_xy() {
    translate([0, 0, -1]) cylinder(d = m2_clear, h = 50);
    translate([0, 0, -0.01]) cylinder(d = m2_head_d + head_recess_extra, h = floor_t - pb_ceiling);
  }

  // USB-C cable hole through the back wall
  translate([usb_x, -1, usb_z]) rotate([-90, 0, 0])
    linear_extrude(wall + 2) rounded_rect(usb_hole_w, usb_hole_h, usb_hole_r);
}
