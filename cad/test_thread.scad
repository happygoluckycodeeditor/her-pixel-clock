// ==========================================================
//  TEST PRINT 3 - printed thumb screw + a threaded post
//  The post is the same as the 2 on the main body, printed the same
//  way round (hole sideways), so if this one fits, the case will too.
//
//  part = "block" -> the threaded post (print as exported, flat side down)
//  part = "screw" -> the thumb screw (knob down, thread up). Same file
//                    as the 2 real thumb screws, so keep it if it fits.
//  PLA, 0.2 mm layers, no supports.
//
//  Fit: screws in by hand, snug, no wobble.
//    Too tight / jams  -> ts_clr in params.scad 0.3 -> 0.4
//    Wobbly / loose    -> ts_clr 0.3 -> 0.2
// ==========================================================

include <params.scad>

part = "block";

block_w = ts_post_w + 6;
block_h = ts_d + 10;

if (part == "block") difference() {
  // the threaded post (12 mm deep along y), standing on its bottom face
  translate([-block_w/2, 0, 0]) cube([block_w, ts_post_d, block_h]);
  // threaded hole along y, same direction as on the case (screw comes in from +y)
  translate([0, ts_post_d + 0.01, block_h/2]) rotate([90, 0, 0])
    round_thread(ts_post_d + 0.02, ts_clr);
  // small lead-in chamfer at the entry
  translate([0, ts_post_d + 0.01, block_h/2]) rotate([90, 0, 0])
    cylinder(d1 = ts_d + 2*ts_clr + 1, d2 = ts_d - 2*ts_depth, h = 1.5);
  // label: clearance value engraved on the side
  translate([block_w/2 - 0.6, ts_post_d/2, block_h/2]) rotate([90, 0, 90])
    linear_extrude(1) text(str(ts_clr), size = 4, halign = "center", valign = "center");
}

if (part == "screw") thumb_screw();
