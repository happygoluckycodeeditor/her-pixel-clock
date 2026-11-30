// ==========================================================
//  HER PIXEL CLOCK - shared measurements (all in mm)
//  Ruler-measured (+/- 1 mm) unless noted. Change a number
//  here and every part that includes this file updates.
// ==========================================================

$fn = 64;   // smoothness of round holes

// ---------- print fit ----------
clr        = 0.3;   // gap for parts that drop/slide into a pocket
wall       = 2.5;   // normal wall thickness
front_wall = wall;  // sloped front face (same as the rest so the rounded shell is even)
floor_t    = 3.5;   // floor - thick enough to hide the perfboard bolt heads in round recesses underneath

// ---------- display module (Hailege 2.2" ILI9341) ----------
lcd_pcb_w   = 67;    // red board, long side
lcd_pcb_h   = 40;    // red board, short side
lcd_pcb_t   = 1.6;
lcd_glass_w = 55;    // glass incl. white frame
lcd_glass_h = 40;
lcd_glass_t = 3.0;
lcd_glass_off_x = 0; // glass centre vs board centre (+ = toward the pin-header side).
                     // Measured ~6 mm of red board on each side -> centred.
lcd_hole_dx = 62;    // M3 hole spacing along the long side, centre to centre
lcd_hole_dy = 34.5;  // M3 hole spacing along the short side
lcd_back_depth = 32; // ESTIMATE: header pins + jumper plugs + wire bend behind the red board

// ---------- screen mounting: the glass pokes out through the front (owner's choice) ----------
// No posts. The red board sits in a shallow pocket on the INSIDE of the front wall, pressed
// flat against it; the glass goes through a window cut to the glass size, so its white
// edge shows and it sticks out a little. Bolts only pass through thin plastic + board + nut.
lcd_pin_side      = 1;     // +1 = header pins on the RIGHT seen from the front (as in the photos)
lcd_pocket_d      = 1.5;   // board pocket depth -> 1.0 mm face, because the owner's M3 x 6 is
                           // 6 mm INCLUDING the head (~4 mm of thread)
lcd_win_clr       = 0.3;   // gap round the glass in the window
lcd_flex_relief   = [4, 26, 0.6];   // [wide, tall, extra depth] dip on the pin side for the
                                    // flex cable that folds round the glass edge (just in case)
lcd_face_t        = front_wall - lcd_pocket_d;   // plastic in front of the red board (1.5 mm)
lcd_glass_out     = lcd_glass_t - lcd_face_t;    // how far the glass sticks out (1.5 mm)

// Header pin stubs: the 1x9 header's solder stubs stick out of the FRONT of the red board, beside
// the glass on the pin side. On case print 1 they hit the 1.0 mm face, so the board couldn't sit
// flat; the owner cut a slot by hand and covered it with cover_strip.scad. From case print 2 on,
// the case itself has that strip built in as a raised PAD on the outside of the face (lcd_pad),
// with a hollow running from the board pocket up into the pad for the stubs (lcd_pad_cuts).
// The bolt heads sink into round recesses in the pad down to the normal face, so the M3 x 6
// stack is unchanged. Stub room = face 1.0 + hollow 1.0 = 2.0 mm, which worked on print 1.
lcd_stub_h  = 2.0;             // ESTIMATE (not measured): stubs + solder stand this far off the board
lcd_pin_x   = lcd_hole_dx/2;   // ESTIMATE from a photo: the pin column lines up with the M3 holes
lcd_pin_len = 9*2.54;          // 9 pins
m3_head_d   = 6.0;             // ESTIMATE: M3 pan/button head diameter

// ---------- pin-side pad / cover strip (same outline for both) ----------
// cover_strip.scad (print-1 retrofit): a loose plate held by the two right-hand screen bolts, its
// heads in recesses with only cov_end_t under them (M3 x 6 -> ~0.8 mm into the nut).
cov_end_t    = 0.6;   // retrofit strip only: plastic under each bolt head (0.12 mm layers)
cov_t        = 1.6;   // pad / strip thickness (the glass still sticks out ~0.4 mm more)
cov_pocket_d = 1.0;   // hollow into the pad / strip for the pin stubs + folded flex
cov_out      = 3.0;   // plastic outside the bolt column
cov_end      = 3.5;   // plastic beyond each hole, top and bottom
assert(lcd_face_t + cov_pocket_d >= lcd_stub_h, "not enough room for the header pin stubs");

// ---------- bolts + nuts (owner's rule: nothing threads into or gets pressed into plastic) ----------
// Holes are plain clearance holes. A bolt HEAD sits in a ROUND recess (it never needs holding);
// the NUT goes on the side your fingers can reach and you hold it while turning the bolt.
m3_clear  = 3.4;   // M3 bolt slides through freely
m2_clear  = 2.4;   // M2 bolt slides through freely
m2_head_d = 3.8;   // M2 socket / pan head
m2_head_h = 2.0;
head_recess_extra = 2;   // round recess this much wider than the head
pb_ceiling = 1.0;        // plastic left above the perfboard bolt-head recess
// Front face (owner chose visible heads): bolts go in from the FRONT, nuts go on behind by hand.
m3_csk_d  = 6.4;   // (unused now - no room for a countersink beside the glass)
m2_csk_d  = 4.2;   // top of the countersink: M2 flat head (~3.8 mm) + a little
// bolt lengths needed (shortest that reaches through the whole nut):
//   screen    : 1.0 face + 1.6 board + 2.4 nut           = 5.0  -> owner's M3 "x 6" is 6 mm incl. head,
//               ~4 mm thread -> ~1.4 mm into the nut (about 3 turns). OK for the screen; M3 x 8 is better.
//   strip     : 2.5 wall + 4.5 post + 1.6 strip + 1.6 nut = 10.2 -> M2 x 12 countersunk (owner: works)
//   perfboard : 1.0 ceiling + 4 standoff + 1.6 + 1.6 nut  = 8.2  -> M2 x 10 (x 8 just about)

// ---------- button: 12x12 tactile switch + round cap, soldered on a 2 x 8 cm perfboard strip ----------
btn_body      = 12;
btn_cap_d     = 11.5;
btn_total_h   = 9;     // strip surface -> top of the cap (CHECK now it's soldered on)
btn_body_h    = 4;     // GUESS: switch body height (the pocket in the wall allows up to ~5.8)
btn_hole_d    = btn_cap_d + 1.5;
btn_skin      = 1.2;   // front skin left in front of the switch-body pocket
btn_protrude  = 2;     // how far the cap sticks out of the front face
btn_gap_lcd   = 1.5;   // gap between the strip's top edge and the screen
strip_l = 80;  strip_h = 20;  strip_t = 1.6;
strip_hole_dx = 76;  strip_hole_dy = 16;   // FROM A PHOTO: M2 holes ~2 mm in from each corner
strip_btn_off = 1;     // strip centre is this far RIGHT of the button, seen from the front.
                       // Measured 33.4 / 35.5 mm button-to-ends -> mount the LONGER side on the right.
strip_post_d  = 5;
// derived - don't edit
btn_below_lcd = strip_h/2 + btn_gap_lcd;     // button centre -> bottom edge of the red board
strip_n       = btn_total_h - btn_protrude;  // outside face -> front of the strip

// ---------- perfboard + XIAO ----------
pb_w = 60;  pb_d = 40;  pb_t = 1.6;
pb_hole_dx = 56;  pb_hole_dy = 36;   // FROM A PHOTO, not measured: holes ~2 mm in from each edge
pb_standoff_h = 4;     // room under the board for solder blobs + wires (was 8: owner's bolts
                       // couldn't reach through; owner says 4 is plenty)
pb_standoff_d = 5;
pb_side_gap   = 12;    // free space beside the LEFT and RIGHT edges - lots of wires come out there
pb_front_gap  = 6;     // free space in front of the front edge for wires wrapping round it.
                       // Nothing at the back (USB) edge - that one sits ~1.5 mm from the wall.
xiao_top      = 17;    // perfboard top -> top of the USB-C port
usb_off_x     = 2;     // USB-C centre is this far RIGHT of the board centre,
                       // looking at the port head-on (from behind the clock)
usb_overhang  = 1;     // USB-C sticks out past the perfboard edge by about this
usb_centre_above_pb = xiao_top - 1.6;   // USB-C receptacle is ~3.2 mm tall
usb_hole_w = 11.5;  usb_hole_h = 7.5;  usb_hole_r = 2.5;   // ~12% smaller than the first test
                                                          // print (13 x 8.5 fit but looked huge)

// ---------- overall case shape (case.scad) ----------
tilt         = 65;  // screen angle from the desk, degrees
corner_r     = 5;   // roundness of every outer edge - bigger = softer/curvier
toe_h        = 8;   // short upright strip at the front bottom, under the slope
slope_bot    = 4;   // slope border below the button strip (keeps it above the front base posts)
slope_top    = 6;   // slope border above the screen's red board
top_flat     = 20;  // depth of the flat top
back_upright = 50;  // back wall goes straight up this high, then leans forward to the top
                    // (50 so the thumb-screw knobs sit on a flat, upright patch of the back)

// ---------- top-back lid ----------
// The case splits along one flat cut: from the back wall just above the USB hole, up to the
// flat top just behind the top-front edge. Main body = floor, sides, front slope, screen,
// button, perfboard, USB hole. Lid = the rest; it lifts off backwards-and-up.
lid_above_usb   = 2.75;  // body's back wall keeps this much plastic above the USB hole
lid_top_keep    = 5;     // body keeps this much of the flat top behind the top-front edge
                         // (a few mm so the cut crosses the top wall at a decent angle, not a knife edge)
lid_lip_t       = 1.2;   // lip round the lid's edge that drops just inside the body -> snug + lined up
lid_lip_h       = 3;
lid_lip_clr     = 0.2;   // gap between lip and body wall (smaller = snugger)

// ---------- printed thumb screws (2, from the back, through the lid into posts on the body) ----------
// Coarse round thread made by twisting an off-centre circle: prints well, no hardware.
ts_d       = 10;    // outside diameter of the thread
ts_pitch   = 3;     // mm per turn
ts_depth   = 1.6;   // thread depth
ts_clr     = 0.3;   // radial gap screw <-> threaded hole. CONFIRMED snug by test_thread print.
                    //   (if a new printer/filament changes it: too tight -> 0.4, wobbly -> 0.2)
ts_len     = 14;    // threaded length (through the lid wall + into the 12 mm post)
ts_knob_d  = 18;    ts_knob_h = 6;
ts_x       = 19;    // screws at x = +/- this (clear of the XIAO and the jumper bundle)
ts_above_cut = 9;   // screw centre this far above the cut line on the back wall
ts_post_w  = 15;    // threaded post on the body: width (x)
ts_post_d  = 12;    // ... and depth (y) = thread engagement
ts_hole_clr = 0.4;  // clearance hole in the lid's back wall, on top of ts_d

// thread module: z-axis, starts at z = 0. grow = extra radius (use ts_clr for the hole)
module round_thread(len, grow = 0) {
  linear_extrude(height = len, twist = -360*len/ts_pitch, slices = ceil(len/ts_pitch*48), convexity = 6)
    translate([ts_depth/2, 0]) circle(d = ts_d - ts_depth + 2*grow, $fn = 60);
}

// the thumb screw, knob on the bed (z = 0), thread pointing up
module thumb_screw() {
  difference() {
    cylinder(d = ts_knob_d, h = ts_knob_h, $fn = 72);
    for (i = [0:11]) rotate(i*30) translate([ts_knob_d/2 + 0.6, 0, -1]) cylinder(d = 3, h = ts_knob_h + 2, $fn = 24);
    // soft top edge
    translate([0, 0, ts_knob_h - 1]) difference() {
      cylinder(d = ts_knob_d + 2, h = 2);
      cylinder(d1 = ts_knob_d, d2 = ts_knob_d - 2, h = 1, $fn = 72);
    }
  }
  translate([0, 0, ts_knob_h - 0.01]) intersection() {
    round_thread(ts_len + 0.01);
    union() {   // chamfered tip so it starts easily (1 mm, 45 deg). The cone runs on past the
                // tip so its flat top never lines up with the thread's top (that left a bad edge)
      cylinder(d = ts_d + 1, h = ts_len - 1);
      translate([0, 0, ts_len - 1 - 0.01]) cylinder(d1 = ts_d, d2 = ts_d - 3.75, h = 1.5);
    }
  }
}

// ---------- helpers ----------
module rounded_rect(w, h, r) {
  offset(r = r) square([w - 2*r, h - 2*r], center = true);
}

// In a front-face frame (x right seen from the front, y up the face, z OUT of the case,
// outside face at z = 0, button centre at the origin):
module strip_holes() for (sx = [-1, 1], sy = [-1, 1])
  translate([strip_btn_off + sx*strip_hole_dx/2, sy*strip_hole_dy/2, 0]) children();

// bolt hole through the front face: round 90-degree countersink at the outside (z = 0),
// plain clearance hole going `len` mm into the case
module csk_hole(clear, top, len) {
  translate([0, 0, -len]) cylinder(d = clear, h = len + 1);
  translate([0, 0, -(top - clear)/2]) cylinder(d1 = clear, d2 = top, h = (top - clear)/2 + 0.01);
}

// same frame, screen-board centre at the origin
module lcd_holes() for (sx = [-1, 1], sy = [-1, 1])
  translate([sx*lcd_hole_dx/2, sy*lcd_hole_dy/2, 0]) children();

// pad outline, built for pins on the RIGHT; pin_side() mirrors it when lcd_pin_side = -1
pad_x0 = lcd_glass_off_x + lcd_glass_w/2 + lcd_win_clr + 0.1;    // inner edge, just clear of the glass
pad_hx = lcd_hole_dx/2;                                         // pin-side bolt column
pad_x1 = pad_hx + m3_head_d/2 + 0.4 + cov_out;                  // outer edge
pad_yh = lcd_hole_dy/2 + cov_end;                               // half length
pad_py = lcd_pin_len/2 + 1.5;                                   // stub hollow, half length
pad_px1 = lcd_pin_x + 2.75;                                     // stub hollow, outer edge
pad_head_d = m3_head_d + 0.6;                                   // round recess for a bolt head
assert(pad_py < lcd_hole_dy/2 - pad_head_d/2 - 0.5, "pin hollow runs into the bolt-head recesses");

module pin_side() mirror([lcd_pin_side < 0 ? 1 : 0, 0, 0]) children();
module lcd_pad_2d() translate([(pad_x0 + pad_x1)/2, 0])
  offset(r = 1.5) offset(delta = -1.5) square([pad_x1 - pad_x0, 2*pad_yh], center = true);
module lcd_pin_hollow(z0) translate([pad_x0 - 1, -pad_py, z0]) cube([pad_px1 - pad_x0 + 1, 2*pad_py, cov_pocket_d - z0]);

module lcd_pad() pin_side() translate([0, 0, -0.5]) linear_extrude(cov_t + 0.5) lcd_pad_2d();   // 0.5 into the wall
module lcd_pad_cuts() pin_side() {
  lcd_pin_hollow(-front_wall - 1);                                   // through the face, up into the pad
  for (sy = [-1, 1]) translate([pad_hx, sy*lcd_hole_dy/2, 0]) cylinder(d = pad_head_d, h = cov_t + 1, $fn = 64);
}

module lcd_cuts() {
  gx = lcd_pin_side*lcd_glass_off_x;   // glass centre, x
  // pocket on the inside that the red board sits in
  translate([0, 0, -front_wall - 1]) linear_extrude(1 + lcd_pocket_d)
    square([lcd_pcb_w + 2*clr, lcd_pcb_h + 2*clr], center = true);
  // window the glass pokes through (only cuts the wall, not things deeper inside the case)
  translate([gx, 0, -front_wall - 1]) linear_extrude(front_wall + 6)
    square([lcd_glass_w + 2*lcd_win_clr, lcd_glass_h + 2*lcd_win_clr], center = true);
  // small dip beside the glass on the pin side for the folded flex cable
  translate([gx + lcd_pin_side*(lcd_glass_w/2 + lcd_win_clr + lcd_flex_relief[0]/2 - 0.01), 0, -lcd_face_t])
    cube([lcd_flex_relief[0], lcd_flex_relief[1], 2*lcd_flex_relief[2]], center = true);
  // M3 bolts from the front (pan/button heads on the surface), nuts behind the board
  lcd_holes() translate([0, 0, -10]) cylinder(d = m3_clear, h = 20);
  // header pin stubs: hollow into the pad, and recesses so the pin-side heads sit on the face
  lcd_pad_cuts();
}

module btn_posts() strip_holes()     // posts the button strip bolts onto
  translate([0, 0, -strip_n]) cylinder(d = strip_post_d, h = strip_n - front_wall + 0.5);

module btn_cuts() {
  translate([0, 0, -btn_skin - 1]) cylinder(d = btn_hole_d, h = btn_skin + 2);   // cap hole
  translate([0, 0, -front_wall - 1])                                             // switch-body pocket
    linear_extrude(front_wall + 1 - btn_skin) square(btn_body + 0.6, center = true);
  strip_holes() csk_hole(m2_clear, m2_csk_d, strip_n + 2);   // M2 bolts from the front
}
