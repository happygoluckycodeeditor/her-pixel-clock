// ==========================================================
//  COVER STRIP - hides the slot cut by hand beside the glass
//  (pin side, right seen from the front) on case print 1.
//
//  A rectangle with 2 holes (owner's sketch), held on by the two
//  right-hand M3 screen bolts: the bolt goes through the strip, then
//  the case face, the red board, and the nut behind.
//  The front is flat. Each bolt head sinks into a round recess so only
//  cov_end_t (0.6 mm) of plastic is under it and the short M3 x 6 bolts
//  still reach the nut. Underneath there's a 1 mm hollow over the pin
//  stubs and the folded flex cable so they don't push the strip off.
//
//  part = "print" -> back face down, front up (as exported). PLA, 0.12 mm layers
//                    (so the thin ends get 5 layers), no supports.
//  part = "fit"   -> in case coordinates (x right seen from the front,
//                    z out of the case, origin = screen board centre).
// ==========================================================

include <params.scad>

part = "print";

// same outline and stub hollow as the pad built into the case from print 2 on (params.scad)
module cover() difference() {
  linear_extrude(cov_t) lcd_pad_2d();
  lcd_pin_hollow(-1);
  for (sy = [-1, 1]) translate([pad_hx, sy*lcd_hole_dy/2, 0]) {
    translate([0, 0, -1]) cylinder(d = m3_clear, h = cov_t + 2, $fn = 48);       // bolt
    translate([0, 0, cov_end_t]) cylinder(d = pad_head_d, h = cov_t, $fn = 64);  // head sinks in
  }
}

// built for the RIGHT-hand side (pins on the right); mirror if lcd_pin_side is -1
module placed() mirror([lcd_pin_side < 0 ? 1 : 0, 0, 0]) cover();

if (part == "fit")   placed();
if (part == "print") placed();   // back (case side) down: flat on the bed, visible face on top

echo(str("COVER STRIP: ", pad_x1 - pad_x0, " x ", 2*pad_yh, " mm, ", cov_t, " mm thick, ", cov_end_t, " mm under the bolt heads"));
