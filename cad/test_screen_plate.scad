// ==========================================================
//  TEST PRINT 1 - a slice of the sloped front face  (v2)
//  Screen: no posts any more. The red board sits flat in a shallow
//  pocket on the inside and the glass pokes ~1.5 mm out through a
//  glass-sized window. Only 1.5 mm of plastic where the bolts go.
//  Button strip: unchanged from v1 (owner: "perfect").
//
//  Checks: the glass slides into the window without force, the
//  4 M3 holes line up, nothing presses on the flex cable, the
//  button still clicks.
//
//  Print exactly as exported: smooth front face DOWN on the bed.
//  PLA, 0.2 mm layers, no supports.
//  Screen: 4x M3 x 6 (or x 8) pan/button head from the FRONT, M3 nuts
//  on the back of the red board, held by hand.
//  Button strip: 4x M2 x 12 countersunk from the front + M2 nuts, with
//  the LONGER side of the strip (35.5 mm) on the right seen from the front.
// ==========================================================

include <params.scad>

margin    = 5;     // plate border
btn_y     = -(lcd_pcb_h/2 + btn_below_lcd);   // button centre (screen board centre = 0,0)
plate_w   = max(lcd_pcb_w, strip_l + 2*abs(strip_btn_off)) + 2*margin;
plate_top = lcd_pcb_h/2 + margin;
plate_bot = btn_y - strip_h/2 - margin;

// The shared helpers in params.scad use "z out of the case, x = right seen from the front".
// This plate lies outside-face-down (inside faces +z); seen from the front (from below)
// "right" is -x here. Turning 180 deg about y maps both: z -> -z and x -> -x.
module front_frame() rotate([0, 180, 0]) children();

difference() {
  union() {
    translate([0, (plate_top + plate_bot)/2, 0])
      linear_extrude(front_wall) rounded_rect(plate_w, plate_top - plate_bot, 4);
    front_frame() translate([0, btn_y, 0]) btn_posts();
  }
  front_frame() lcd_cuts();
  front_frame() translate([0, btn_y, 0]) btn_cuts();
}
