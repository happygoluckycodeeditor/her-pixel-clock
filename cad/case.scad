// ==========================================================
//  HER PIXEL CLOCK - the real case
//
//  Pick what to show/export with `part` (or: openscad -D 'part="body"'):
//    "body"       main body: floor, sides, front slope, screen + button mounts,
//                 perfboard standoffs, USB hole, 2 threaded posts      -> PRINT as is
//    "lid"        top-back lid, in its in-use position
//    "print_lid"  the lid turned back-face-down for printing           -> PRINT
//    "screw"      printed thumb screw, knob down                        -> PRINT x2
//    "assembly" / "cutaway" / "exploded"   pictures
//    "clash"      overlap of clash_a and clash_b (should be EMPTY or zero volume)
//    "lift"       body overlap with the lid lifted `lift` mm straight up (should be EMPTY)
//
//  Axes: x = left->right seen from the front, y = front->back, z = up.
//  All sizes live in params.scad.
// ==========================================================

include <params.scad>

part    = "assembly";
clash_a = "body";
clash_b = "lid";
lift    = 1;

// ---------------- derived layout ----------------
in_w = max(lcd_pcb_w + 2, pb_w + 2*pb_side_gap, strip_l + 2*abs(strip_btn_off) + 2);   // inside width
W    = in_w + 2*wall;                                                                   // outside width

ct = cos(tilt);  st = sin(tilt);
// [y, z] of a point on the OUTSIDE of the slope, s mm up the slope, n mm in toward the inside
function slope_pt(s, n = 0) = [s*ct + n*st, toe_h + s*st - n*ct];

s_btn = slope_bot + strip_h/2;                  // button centre, along the slope
s_lcd = s_btn + btn_below_lcd + lcd_pcb_h/2;    // screen board centre
s_len = s_lcd + lcd_pcb_h/2 + slope_top;        // whole slope
top_front = slope_pt(s_len);
H = top_front[1];

// how deep the inside has to be - whichever needs more room wins
lcd_back_n   = lcd_face_t + lcd_pcb_t;                      // outside face -> back of red board
jump_corner  = slope_pt(s_lcd + 12, lcd_back_n + lcd_back_depth);
n_strip_back = strip_n + strip_t + 3;                       // back of button strip + solder joints
z_wires      = floor_t + pb_standoff_h + pb_t + 3;
s_cross      = min(max((z_wires - toe_h + n_strip_back*ct)/st, s_btn - strip_h/2), s_btn + strip_h/2);
btn_y_need   = max(slope_pt(s_btn - strip_h/2, n_strip_back)[0], slope_pt(s_cross, n_strip_back)[0]);
in_back = max(jump_corner[0] + 2,                                         // jumpers behind the screen
              btn_y_need + pb_front_gap + pb_d + usb_overhang + 0.5);     // button strip + wire room + perfboard
D = in_back + wall;

pb_back_y = in_back - usb_overhang - 0.5;
pb_cy     = pb_back_y - pb_d/2;
pb_z      = floor_t + pb_standoff_h;            // underside of the perfboard
usb_x     = -usb_off_x;                         // right of centre seen from behind = left seen from the front
usb_z     = pb_z + pb_t + usb_centre_above_pb;

// the cut between body and lid: a flat plane through line A (back wall, above the USB hole)
// and line B (on the flat top, just behind the top-front edge)
cut_A = [D, usb_z + usb_hole_h/2 + lid_above_usb];
cut_B = [top_front[0] + lid_top_keep, H];
cut_u = (cut_B - cut_A) / norm(cut_B - cut_A);
cut_n = [cut_u[1], -cut_u[0]];                  // points back-and-up, toward the lid
ts_z  = cut_A[1] + ts_above_cut;                // height of the thumb screws
post_z0 = pb_z + pb_t + 9;                      // threaded posts start here (clear of nuts + bolt tips on the board)
post_gap = 0.3;                                 // gap between a post and the inside of the lid's back wall
post_back = D - wall - post_gap;                // back face of the posts = where the thread starts

echo(str("CASE OUTSIDE: ", W, " wide x ", D, " deep x ", H, " tall (mm)"));
echo(str("CUT: back wall at z = ", cut_A[1], ", top at y = ", cut_B[0], ", ", atan2(cut_u[1], -cut_u[0]), " deg"));
assert(back_upright >= ts_z + ts_d/2 + ts_hole_clr + 3, "thumb screws run into the leaning part of the back");

// ---------------- helpers ----------------
module side_profile() polygon([
  [0, -corner_r - 1], [0, toe_h], top_front,
  [top_front[0] + top_flat, H], [D, back_upright], [D, -corner_r - 1]]);

// solid case shape with every edge rounded by r (r = corner_r - wall gives the inside)
module body_shape(r) minkowski() {
  rotate([90, 0, 90]) linear_extrude(W - 2*corner_r, center = true)
    offset(delta = -corner_r) side_profile();
  sphere(r = r, $fn = 36);
}

// local frame glued to the slope: x right, y up the slope, z out of the case (z<0 = inside)
module on_slope(s) {
  p = slope_pt(s);
  multmatrix([[1, 0, 0, 0], [0, ct, -st, p[0]], [0, st, ct, p[1]], [0, 0, 0, 1]]) children();
}

// everything on the lid side of the cut, with the cut moved `off` mm along cut_n
module lid_side(off = 0)
  translate([0, cut_A[0] + off*cut_n[0], cut_A[1] + off*cut_n[1]])
    rotate([atan2(-cut_n[0], cut_n[1]), 0, 0]) translate([-200, -200, 0]) cube([400, 400, 400]);

module pb_holes() for (sx = [-1, 1], sy = [-1, 1]) translate([sx*pb_hole_dx/2, pb_cy + sy*pb_hole_dy/2, 0]) children();
module ts_xy()    for (sx = [-1, 1]) translate([sx*ts_x, 0, 0]) children();

// closed shell with a flat floor inside
module shell() difference() {
  intersection() { body_shape(corner_r); translate([-W, -1, 0]) cube([2*W, D + 2, H + 10]); }
  intersection() { body_shape(corner_r - wall); translate([-W, -1, floor_t]) cube([2*W, D + 2, H + 10]); }
}

// threaded posts on the body, against the back wall, either side of the USB port
module ts_posts() ts_xy() {
  translate([-ts_post_w/2, post_back - ts_post_d, post_z0])
    cube([ts_post_w, ts_post_d, ts_z + ts_d/2 + 3 - post_z0]);
  // anchor: fills the gap to the body's back wall and grips it (only below the cut, so it
  // never touches the lid)
  translate([-ts_post_w/2, post_back - 0.01, post_z0]) cube([ts_post_w, post_gap + wall*0.6, cut_A[1] - 0.5 - post_z0]);
}

// ---------------- printed parts ----------------
module main_body() difference() {
  union() {
    difference() { shell(); lid_side(); }
    on_slope(s_btn) btn_posts();
    on_slope(s_lcd) lcd_pad();      // raised pad beside the glass over the header pin stubs
    pb_holes() translate([0, 0, floor_t - 0.01]) cylinder(d = pb_standoff_d, h = pb_standoff_h + 0.01);
    ts_posts();
  }
  on_slope(s_lcd) lcd_cuts();     // board pocket, glass window, flex dip, M3 bolt holes, pin-stub hollow
  on_slope(s_btn) btn_cuts();     // cap hole, switch pocket, M2 bolt holes
  // USB-C cable hole
  translate([usb_x, D - wall - 1, usb_z]) rotate([-90, 0, 0])
    linear_extrude(wall + 2) rounded_rect(usb_hole_w, usb_hole_h, usb_hole_r);
  // perfboard M2 bolts from underneath, heads in round recesses
  pb_holes() {
    translate([0, 0, -1]) cylinder(d = m2_clear, h = floor_t + pb_standoff_h + 2);
    translate([0, 0, -0.01]) cylinder(d = m2_head_d + head_recess_extra, h = floor_t - pb_ceiling);
  }
  // threads in the posts (screw comes in from the back) + a small lead-in
  ts_xy() translate([0, post_back + 0.01, ts_z]) rotate([90, 0, 0]) {
    round_thread(ts_post_d + 0.02, ts_clr);
    cylinder(d1 = ts_d + 2*ts_clr + 1, d2 = ts_d - 2*ts_depth, h = 1.5);
  }
}

// lips on the two sides: thin bands that hang below the cut just inside the body's side walls,
// so the lid drops in snug and lined up. Sides only - the lid lifts straight up, and a lip
// along the back or the top would hook on the body.
module lid_lips() intersection() {
  difference() {
    union() {
      // the lip: lip_t thick, lid_lip_clr away from the body wall, from lid_lip_h below the
      // cut to 1 mm above it (overlapping the bridge, so nothing just touches on the cut line -
      // touching pieces gave Bambu Studio a "non-manifold edge")
      intersection() {
        body_shape(corner_r - wall - lid_lip_clr);
        difference() { lid_side(-lid_lip_h); lid_side(1); }
      }
      // bridge from the lip into the lid's own wall, starting 0.5 mm above the cut
      intersection() {
        body_shape(corner_r - wall + 0.5);
        difference() { lid_side(0.5); lid_side(2); }
      }
    }
    body_shape(corner_r - wall - lid_lip_clr - lid_lip_t);
  }
  // only the side walls: not up under the body's strip of top, not round the back corners
  for (sx = [-1, 1]) translate([sx > 0 ? in_w/2 - 4 : -W, -1, 0]) cube([W - (in_w/2 - 4), D - wall - 2 + 1, H - wall - 6]);
}

module lid() difference() {
  union() {
    intersection() { shell(); lid_side(); }
    lid_lips();
  }
  // clearance holes for the thumb screws
  ts_xy() translate([0, D - wall - 1, ts_z]) rotate([-90, 0, 0]) cylinder(d = ts_d + 2*ts_hole_clr, h = wall + 2);
}

// lid turned so its back face lies on the bed
module print_lid() translate([0, 0, D]) rotate([-90, 0, 0]) lid();

// ---------------- stand-ins for the real parts (pictures + clash checks) ----------------
module g_screen() on_slope(s_lcd) {
  zf = -lcd_face_t;                 // front face of the red board
  color("#d8392b") translate([0, 0, zf - lcd_pcb_t/2]) difference() {
    cube([lcd_pcb_w, lcd_pcb_h, lcd_pcb_t], center = true);
    lcd_holes() cylinder(d = 3.2, h = 5, center = true);
  }
  color("#f4f4f4") translate([lcd_glass_off_x, 0, zf + lcd_glass_t/2 - 0.01])
    cube([lcd_glass_w, lcd_glass_h, lcd_glass_t - 0.02], center = true);
  color("#1b1b1f") translate([lcd_glass_off_x, 0, zf + lcd_glass_t - 0.04]) cube([lcd_glass_w - 2, lcd_glass_h - 2, 0.05], center = true);
  translate([lcd_glass_off_x - 1, 0, zf + lcd_glass_t - 0.02]) {   // the lit picture
    color("#24306e") cube([44.6, 33.5, 0.05], center = true);
    color("#ffb428") translate([0, 0, 0.02]) linear_extrude(0.03)
      text("12:34", size = 9, halign = "center", valign = "center");
  }
}
module g_jumpers() on_slope(s_lcd)       // header pins + jumper plugs + wire bend (pins on the right)
  color("#ff9f1c", 0.6) translate([lcd_pcb_w/2 - 6, -12, -lcd_back_n - lcd_back_depth])
    cube([6, 24, lcd_back_depth - 0.01]);
module g_button() on_slope(s_btn) {
  zb = -strip_n;   // front of the strip = bottom of the switch body
  color("#2f9e44") difference() {
    translate([strip_btn_off, 0, zb - strip_t/2]) cube([strip_l, strip_h, strip_t], center = true);
    strip_holes() cylinder(d = 2.2, h = 50, center = true);
  }
  color("#202020") translate([0, 0, zb + btn_body_h/2]) cube([btn_body, btn_body, btn_body_h - 0.02], center = true);
  color("#d9302c") translate([0, 0, zb + btn_body_h]) cylinder(d = btn_cap_d, h = btn_total_h - btn_body_h);
  color("#9a9a9a") translate([0, 0, zb - strip_t - 1.5]) cube([16, 16, 3], center = true);   // solder joints + wire ends
}
module g_board() {
  color("#2f9e44") translate([-pb_w/2, pb_cy - pb_d/2, pb_z]) cube([pb_w, pb_d, pb_t]);
  top = pb_z + pb_t;
  xc  = pb_back_y - 0.5 - 21/2;          // XIAO centre (y)
  color("#111") for (sx = [-1, 1]) translate([usb_x + sx*7.62 - 1.25, xc - 8.9, top]) cube([2.5, 17.8, 8.5]);
  color("#1d1d2b") translate([usb_x - 8.75, xc - 10.5, top + xiao_top - 4.2]) cube([17.5, 21, 1]);
  color("#cfcfcf") translate([usb_x - 6, xc - 8, top + xiao_top - 3.2]) cube([12, 13, 2.4]);       // shield can
  color("#bbbbbb") translate([usb_x - 4.5, pb_back_y - 6.5, top + xiao_top - 3.2]) cube([9, 7.5 + usb_overhang, 3.2]); // USB-C
  // M2 nuts + bolt tips sticking up on top of the board (assume up to 8 mm)
  color("#999") pb_holes() translate([0, 0, top]) cylinder(d = 4.6, h = 8, $fn = 6);
}
module g_wires() color("#ffd43b", 0.35) difference() {   // wire room wrapping round the board edges
  translate([-pb_w/2 - pb_side_gap, pb_cy - pb_d/2 - pb_front_gap, floor_t + 0.01])
    cube([pb_w + 2*pb_side_gap, pb_d + pb_front_gap, pb_standoff_h + pb_t + 3]);
  translate([-pb_w/2, pb_cy - pb_d/2, floor_t]) cube([pb_w, pb_d + 1, 50]);
}
module g_cable() color("#3a3a3a") {
  translate([usb_x - 6, D + 0.2, usb_z - 3.25]) cube([12, 22, 6.5]);
  translate([usb_x, D + 22, usb_z]) rotate([-90, 0, 0]) cylinder(d = 4, h = 30);
}
// screws turned so their thread lines up with the post's thread (a real one finds it by turning)
module g_screws() color("#e8b04a") ts_xy() translate([0, D + ts_knob_h, ts_z]) rotate([90, 0, 0])
  rotate([0, 0, -360*(D - post_back - 0.01)/ts_pitch]) thumb_screw();

module solid(name) {
  if      (name == "body")    main_body();
  else if (name == "lid")     lid();
  else if (name == "screen")  g_screen();
  else if (name == "jumpers") g_jumpers();
  else if (name == "button")  g_button();
  else if (name == "board")   g_board();
  else if (name == "wires")   g_wires();
  else if (name == "cable")   g_cable();
  else if (name == "screws")  g_screws();
}

body_col = "#efe6da";   // just for the pictures - print in any colours you like
lid_col  = "#d9cdbd";

module everything(explode = 0) {
  color(body_col) main_body();
  g_screen(); g_button(); g_board();
  translate([0, 0, explode]) { color(lid_col) lid(); }
  translate([0, explode*1.2, explode*0.5]) g_screws();
  if (explode == 0) { g_jumpers(); g_cable(); }
}

if (part == "body")      main_body();
if (part == "lid")       lid();
if (part == "print_lid") print_lid();
if (part == "screw")     thumb_screw();
if (part == "assembly")  everything();
if (part == "exploded")  everything(45);
if (part == "cutaway") {
  keep = [0, -5, -5];
  intersection() { color(body_col) main_body(); translate(keep) cube([W, D + 30, H + 10]); }
  intersection() { color(lid_col)  lid();       translate(keep) cube([W, D + 30, H + 10]); }
  g_screen(); g_jumpers(); g_button(); g_board(); g_wires(); g_cable(); g_screws();
}
if (part == "clash") intersection() { solid(clash_a); solid(clash_b); }
if (part == "lift")  intersection() { main_body(); translate([0, 0, lift]) lid(); }
