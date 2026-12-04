# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

A 3D-printed desk clock ("Her Pixel Clock"): a XIAO ESP32-S3 drives a 2.2" ILI9341 SPI TFT showing pixel-art scenes, the time, and weather. This is the owner's first hardware project, so explain hardware/CAD decisions plainly and flag anything that needs a physical measurement before printing.

- `clock_code/` — Arduino firmware (`HerPixelClock.ino` + `her_scenes.h`, which must sit in the same folder).
- `wire_test/` — a sketch that checks the perfboard wiring without a multimeter. With the display unplugged, it reports which XIAO pin a jumper reaches from the connector's GND hole, and also catches shorts.
- `power_test/` — the matching check for the display's VCC and LED wires: the signal pins use pull-downs and are never driven, and a jumper from the CS hole reports 3V3. Only safe because VCC and LED are wired to 3V3, not 5V.
- `reference photos/` — photos of the breadboard prototype, the perfboards, and product listings for the LCD and pin headers. Photos are 4032×3024; downscale them (e.g. `sips -Z 1200`) into the scratchpad before viewing.
- `cad/` — OpenSCAD enclosure. `params.scad` holds every measurement and fit tolerance; part files `include` it. Change numbers there, not in the part files. Export STLs with `openscad -o cad/stl/<name>.stl cad/<name>.scad`.

## Firmware: build and flash

No tests, linter, or build scripts. The firmware is built with the Arduino IDE:

- Board: `XIAO_ESP32S3` (esp32 core by Espressif), **Tools > PSRAM > "OPI PSRAM"** — required, the 320×240 frame buffers are allocated in PSRAM and `gfx->begin()` fails without it.
- Libraries: "GFX Library for Arduino" (moononournation), "ArduinoJson" v7.
- Serial monitor at 115200 baud.

With arduino-cli the equivalent should be (FQBN option name unverified against the installed core):

```bash
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3:PSRAM=opi clock_code
```

```bash
arduino-cli upload -p <port> --fqbn esp32:esp32:XIAO_ESP32S3:PSRAM=opi clock_code
```

## Firmware architecture

Single sketch, cooperative main loop, ~12 fps (`FRAME_MS = 80`):

1. `loop()` → `handleButton()` → `maybeUpdateWeather()` → render the current screen (`renderClock` or `renderWeather`) into an `Arduino_Canvas` frame buffer → overlays (`drawTransitionMask`, `drawHoldOverlay`) → `pushFrame()`.
2. **Anti-flicker flush:** `pushFrame()` diffs the canvas against `sentFrame` (a PSRAM copy of what's on the glass) in 8-row bands and only sends changed bands via `panel->draw16bitRGBBitmap`. Draw into `gfx` (the canvas), never directly to `panel`, or the diff gets out of sync.
3. **Scenes:** `her_scenes.h` is auto-generated (generator not in this repo — don't hand-edit). It holds 64×64 RLE frames, a 36-colour RGB565 palette, `HER_FRAME_OFS`, and `HER_SCENES[]` indexed by `HerSceneId`. `drawHerFrame()` decodes RLE straight into the framebuffer at 2× scale. The `STYLE[]` array in the .ino **must stay in the same order as `HerSceneId`**. `pickScene()` chooses by hour/weekday, with rain overriding while awake.
4. **Text:** custom 3×5 pixel font (`FONT[]`), uppercase only (lowercase is folded), limited punctuation; `*` renders as a degree sign. Unknown chars become spaces — add glyphs to `FONT[]` if new characters are needed.
5. **Weather:** Open-Meteo over HTTPS (`setInsecure`), every 15 min (retries every 1 min until the first success). Location is automatic: `fetchLocation()` asks ip-api.com (plain HTTP) at boot for city/lat/lon/UTC offset, caches it in NVS (`Preferences` namespace `"loc"`), and builds a fixed-offset POSIX TZ (`applyUtcOffset`). The weather URL uses `timezone=auto`, and its `utc_offset_seconds` re-applies the offset each fetch (handles DST). `FALLBACK_*` constants (Tokyo) are used only before any lookup has succeeded. City names are folded to A-Z by `toPlainText()`. The `HER_STUDY` scene is labelled "WORK MODE" in `STYLE[]`.
6. **WiFi:** credentials live in NVS (`Preferences` namespace `"wifi"`), not code. Captive-portal setup (`runSetupPortal`, AP `HerClock-Setup`, page at 192.168.4.1) runs on first boot, on WiFi failure, when the button is held at boot, or on a 5 s long-press. It never returns — it ends in `ESP.restart()`.
7. **Button:** single button, `INPUT_PULLUP` on D0 to GND. Short press (<1 s) toggles clock/weather (auto-returns after 30 s); hold 5 s opens WiFi setup.

Struct/enum types are declared at the very top of the .ino on purpose so the Arduino IDE's auto-generated prototypes can see them — keep new types there.

## Hardware

Pin map (from the .ino, verified working on the breadboard prototype):

| Signal | XIAO pin |
|---|---|
| TFT SCK | D8 |
| TFT SDI/MOSI | D10 |
| TFT CS | D1 |
| TFT DC/RS | D3 |
| TFT RESET | D2 |
| Button | D0 (other leg to GND) |

TFT also needs VCC, GND and LED (backlight). MISO and the module's SD-card pins are unused.

Parts and known dimensions:
- **MCU:** Seeed XIAO ESP32-S3 (~21 × 17.5 mm), USB-C for power.
- **Display:** Hailege 2.2" ILI9341 SPI TFT, 240×320 (run in landscape, `SCREEN_ROTATION 1`; use 3 if upside down), red PCB with **M3** corner holes, 1×9 pin header on one short edge plus an SD-card header on the other. (The listing's 9.8 × 5.9 × 1.9 cm is the *package*, not the module.)
  - Ruler-measured (±1 mm, re-check with calipers before final print): PCB **67 × 40 mm**; M3 hole spacing **62 × 34.5 mm** centre-to-centre; glass (incl. white frame) **55 × 40 × 3 mm**, roughly centred on the PCB (~6 mm of red board each side).
  - The lit picture may sit off-centre inside the glass (darker strip on the flex-cable/pin side); confirm with the screen test print.
  - Wires connect with **Dupont jumpers** on the straight header pins → budget ~32 mm behind the red board (estimate). This, not the perfboard, sets the case depth.
- **Button:** 12 × 12 mm tactile switch with round cap (cap Ø11.5 mm, ~9 mm tall including cap), soldered roughly in the middle of a **2 × 8 cm perfboard strip** (80 × 20 mm, M2 corner holes ~76 × 16 mm apart, estimated from a photo). Its body is 33.4 mm from one end and 35.5 mm from the other, so the strip is ~1 mm off-centre (`strip_btn_off`). Mount it with the longer side on the right, seen from the front.
- **Perfboard:** 4 × 6 cm, 2.54 mm pitch, ~**M2** corner holes (spacing ~56 × 36 mm, estimated from a photo, not measured). The XIAO plugs into female pin sockets already soldered at the middle of one **60 mm edge**, USB-C pointing out past that edge (overhangs ~1 mm). USB-C centre is ~27.5 + 4.5 mm from the left edge seen head-on, i.e. ~2 mm right of centre. Perfboard surface to top of USB-C ≈ **17 mm**.
- **Printer:** Bambu A1 Mini (180 × 180 × 180 mm bed), Bambu Studio installed. Screen tilt: **65°** from the desk.
- **Pin headers/sockets:** 2.54 mm, 40-pin strips. Socket body ~8.5 mm tall + ~3.2 mm pins; male header ~3 mm top + 2.5 mm plastic + ~6 mm bottom pin.
- Display ↔ perfboard connected by wires that end in an 8-hole female connector, which plugs onto display pins VCC…LED (SDO stays bare). It only works one way round: plugged in flipped, the screen stays completely dark (this happened once). All 8 wires were verified with `wire_test` / `power_test`.

## Enclosure concept (from the owner's sketch)

Side-profile wedge/tent shape lying on the desk:
- Perfboard with the XIAO lies flat on the floor of the case on M2 standoffs, its 60 mm (USB) edge against the **back** wall; USB-C cut-out sized for a cable plug, not just the receptacle.
- Wires are soldered on the perfboard's **underside** and wrap around its edges to go up. Keep 4 mm under the board (`pb_standoff_h`; 8 mm was too tall for the owner's bolts), **12 mm** free beside the left and right edges (`pb_side_gap`; lots of wires exit there), and 6 mm in front (`pb_front_gap`). Nothing may cross the standoff corners, and wires can't exit past the back (USB) edge.
- Display on the **front sloped face** (65°), landscape. **The glass pokes out through a glass-sized window** (owner's choice after test print 1; the white edge shows). No posts: the red board sits flat in a 1.5 mm pocket on the inside of the front wall, so only 1.0 mm of plastic is left where the bolts go and the glass sticks out ~2 mm. The owner's M3 screws are 6 mm long **including the head** (~4 mm of thread), so they only reach ~3 turns into the nut. That's fine for the screen, but suggest M3 × 8 if they buy more. There's a small dip beside the glass on the pin side, in case the flex cable folds there.
- The single push button sits on the sloped front face, below the screen (its perfboard strip screws onto posts, see below).

Decisions agreed with the owner:
- `cad/case.scad` is the real case, with three printed parts:
  - **Main body** (`part="body"`): floor, sides, front slope with screen and button, perfboard standoffs, USB hole, and 2 threaded posts. It prints as exported, floor down. Supports: tree/auto, for the top edge of the glass window and the 5 mm strip of top.
  - **Top-back lid** (`part="lid"`; `part="print_lid"` lies it back-face-down for printing).
  - **Printed thumb screws** (`part="screw"`, print 2, knob down).
- **The cut:** one flat plane from the back wall 2.75 mm above the USB hole (z = 31) up to the flat top, 5 mm behind the top-front edge (~55°). The lid **lifts straight up**, so its locating lips are only on the two sides: a lip along the back or top would hook on the body. The back is upright to 50 mm so the knobs sit on a flat patch.
- **Lid fastening:** 2 printed thumb screws from the back. They are 10 mm, with a coarse 3 mm pitch round thread made by twisting an off-centre circle (`round_thread()` in params), and right-handed. They go through clearance holes in the lid into 15 × 12 mm threaded posts on the body at x = ±19. The posts start above the perfboard's nuts and bolt tips, clear the XIAO and the jumper bundle, and leave a 0.3 mm gap to the lid. Fit is tuned by `ts_clr` using `test_thread.scad` (block + screw). If that changes, re-export `thumbscrew.stl` and `main_body.stl`.
- Checks to re-run after any change: `part="clash"` pairs (body/lid against each stand-in, and body vs lid, which should be zero volume), `part="lift"` at several `lift` values (lid must come off clear), a count of separate pieces in each STL (each part must be 1 piece; a missing overlap once left the posts floating), and a **non-manifold edge check** on every exported STL (each edge shared by exactly 2 triangles). Bambu Studio rejects files that fail this. It happened once when two solids only touched along a line or a coplanar face (the lid lip on the cut line, the screw-tip chamfer). Union pieces with a real overlap (≥ 0.5 mm), never exact contact.
- All outer edges rounded (`corner_r` = 5 mm; the owner wants soft corners, not pointy ones). The shell is a minkowski of the side profile, so wall thickness is even everywhere.
- **Fasteners: nuts and bolts only. Nothing threads into or gets pressed into plastic** (the owner rejected hex nut traps too). Holes are plain clearance holes (`m3_clear`, `m2_clear`). A bolt **head** sits in a **round** recess or countersink. The **nut** goes on the side fingers can reach and is held by hand while the bolt turns.
  - The owner's bolts are short. Size every stack (plastic + board + nut) so a short bolt reaches through the whole nut; `params.scad` lists the needed length for each joint.
  - Screen: 4× M3 × 6 (× 8 is comfier) pan/button-head bolts from the **front**. The heads sit on the surface because there's no room for a countersink beside the glass. Nuts go on the back of the red board. (The sketch had one screw; one screw lets it rotate.)
  - Button (owner: "perfect" after test print 1, don't change): its 80 mm strip bolts onto 4 posts with M2 × 12 countersunk bolts from the front, nuts behind the strip. The posts set the cap to stick out `btn_protrude` (2 mm). A square pocket in the wall (1.2 mm skin left) leaves room for the switch body. The strip's length is what sets the case width.
  - Perfboard: 4× M2 × 10 (× 8 just about) bolts from **under the floor**, heads in round recesses with 1 mm of plastic above (`pb_ceiling`), nuts on top of the board.
- USB-C hole: 11.5 × 7.5 mm (the first test's 13 × 8.5 fitted but looked too big).
- Case width and depth are computed, not hand-set. Width is the widest of the screen board, perfboard + wire gaps, or the button strip. Depth is whichever needs more: the jumper bundle behind the screen, or button strip + solder joints + wire gap + perfboard. Currently ~89 W × 66 D × 73 H mm.
- Test pieces (`cad/test_screen_plate`, `test_usb_corner`) were printed and checked: board hole spacings confirmed, M2 bolts long enough, button mount approved. `test_screen_plate.stl` predates the 1 mm screen face. Thread test printed: **`ts_clr` = 0.3 is snug** (confirmed by the owner), so don't change it. **Status: v1 is finished and assembled (2026-11-30). The project is closed for now.**
- **Header pin stubs (fixed in the model after print 1):** the display's 1×9 header has solder stubs sticking out of the *front* of the red board, beside the glass on the pin side. On print 1 they hit the 1.0 mm face, so the owner cut a slot by hand and covered it with `cad/cover_strip.scad`:
  - a 1.6 mm plate held by the two right-hand screen bolts;
  - the heads sit in recesses with 0.6 mm under them;
  - a 1 mm hollow underneath;
  - printed back-face down at 0.12 mm layers.

  `main_body.stl` now has the same shape built in: a raised pad (`lcd_pad()`), a hollow running from the board pocket up into the pad (`lcd_pad_cuts()`, called from `lcd_cuts()`), and head recesses down to the normal face, so the bolt stack is unchanged. That gives 2.0 mm of room for the stubs, which worked on print 1. `lcd_stub_h`, `lcd_pin_x` and `m3_head_d` are estimates, so measure them before the next print. `test_screen_plate.scad` doesn't get the pad.
- Print problem seen on the main body: Bambu's tree supports for the 4 button-strip posts grew from the tops of the perfboard standoffs, and one snapped mid-print. The case survived. For a reprint, consider a sloped wedge under each button post plus "Support on build plate only".
- **Owner's lessons from v1** (apply to v2 or the next enclosure):
  1. **Assembly was fiddly.** Holding nuts and turning bolts deep inside the case was awkward. Next time, design for assembly: parts mount onto something reachable (e.g. a removable front panel or sled) before it goes into the shell. The owner also wants a more elegant case.
  2. **The lid gaps at the top.** It is held only by the two thumb screws low on the back, so it pivots about them and the top-front seam opens a little. Next time, clamp near the far edge too (a hook/tongue under the body's top strip, or a fastener near the top), not just at one edge.

`case.scad` also has preview parts (`part="assembly" | "cutaway" | "exploded"`) with stand-ins for the screen, jumpers, button, perfboard/XIAO and wire zones. `part="clash"` with `clash_a`/`clash_b` intersects two of them; an empty result means they don't collide. Re-run the clash checks after changing params, and re-render `cad/renders/` (renders need the default preview mode, not `--render`, to keep colours).
