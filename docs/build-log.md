# Build log: phase by phase

[Back to the README](../README.md)

This is the story of how the clock went from a breadboard to a printed case: what we did in each phase, the challenges we hit, and how we solved them. I (the owner) made the decisions and did all the printing and assembly; Claude helped with the CAD code, the firmware and the checks.

```mermaid
flowchart TD
    P0["Phase 0: measure the parts with a ruler"] --> P1["Phase 1: concept, sketch, fastener rules"]
    P1 --> P2["Phase 2: three small test prints"]
    P2 --> P3["Phase 3: perfboard wiring and self-test sketches"]
    P3 --> P4["Phase 4: the real case plus automated checks"]
    P4 --> P5["Phase 5: printing the main case"]
    P5 --> P6["Phase 6: assembly and fit fixes"]
    P6 --> L["Lessons learned"]
    P2 -. "fixes feed back into" .-> P4
    P6 -. "model updated with the pad built in" .-> P4
```

- [Phase 0: measuring with a ruler](#phase-0-measuring-with-a-ruler)
- [Phase 1: concept](#phase-1-concept)
- [Phase 2: small test prints](#phase-2-small-test-prints-before-the-big-one)
- [Phase 3: wiring without a multimeter](#phase-3-wiring-without-a-multimeter)
- [Phase 4: the real case](#phase-4-the-real-case)
- [Phase 5: printing](#phase-5-printing)
- [Phase 6: assembly and fit fixes](#phase-6-assembly-and-fit-fixes)

---

## Phase 0: measuring with a ruler

**What we did.** Before drawing anything, I measured every part. These are ruler measurements (about +/- 1 mm):

| Part | Measurement |
|---|---|
| LCD red board | **67 x 40 mm** |
| LCD M3 hole spacing | **62 x 34.5 mm** (centre to centre) |
| LCD glass (with its white frame) | **55 x 40 x 3 mm**, roughly centred on the board (about 6 mm of red board each side) |
| Button body | 12 mm square |
| Button cap | 11.5 mm diameter, about 9 mm tall with cap |
| XIAO in its socket on the perfboard | about **17 mm tall** (perfboard surface to top of the USB-C) |
| Perfboard | 4 x 6 cm, 2.54 mm pitch, about M2 corner holes (spacing about 56 x 36 mm, estimated from a photo) |
| Button strip | 2 x 8 cm perfboard, about M2 holes (about 76 x 16 mm apart, estimated from a photo) |

<img src="images/perfboard_4x6.jpg" alt="4 x 6 cm perfboard" width="320"> <img src="images/perfboard_strip_2x8.jpg" alt="2 x 8 cm perfboard strip" width="200">

**Challenge.** The product listing said the display was 9.8 x 5.9 x 1.9 cm. That is the **package**, not the module. If I had designed around it the case would have been far too big.

**Solution.** Measure the real thing, and flag every number that is only an estimate. In `cad/params.scad`, anything not measured is commented `ESTIMATE` so you know what to double-check with calipers.

---

## Phase 1: concept

**What we did.** I drew a hand sketch of a **wedge / tent** shape lying on the desk:

- The perfboard with the XIAO lies flat on the floor of the case, with its USB edge against the back wall.
- The display sits on a **sloped front face tilted 65 degrees** from the desk, in landscape.
- One push button sits below the screen.
- **Soft rounded corners.** The whole shell is a `minkowski` of the side profile (5 mm corner radius), so the wall thickness is even everywhere and there are no pointy corners.
- **Everything is parametric**: all measurements are in `params.scad`, and the case size is computed from the parts rather than typed in. The case came out about 89 W x 66 D x 73 H mm.

**Fastener philosophy** (my rule, after thinking about what could go wrong):

> **Nuts and bolts only.** Nothing threads into plastic and nothing is pressed into it. No heat-set inserts, no hex nut traps.

Holes are plain clearance holes. A bolt **head** sits in a **round** recess or countersink. The **nut** goes on the side your fingers can reach and is held by hand while the bolt turns.

**Challenge.** My bolts were short, so every stack (plastic + board + nut) has to be sized so a short bolt still reaches through the whole nut. `params.scad` lists the needed bolt length for each joint.

---

## Phase 2: small test prints before the big one

A full case takes hours to print, so I made a few small test pieces first.

### Test 1: `test_screen_plate` (the screen mount)

**What we did.** A small plate with the display's window and bolt holes.

**Challenge.** The first version had **posts behind the screen** for the bolts. But my M3 screws are only **6 mm long including the head**, so they could not reach the nuts.

**Solution.** No posts at all. The **glass pokes out through a window** cut to the glass size (so the white edge of the glass shows), and the red board sits in a **1.5 mm pocket** on the inside of the front wall. That leaves only **1 mm of plastic** where the bolts go, so the short screws reach the nut. (If you buy M3 x 8 you have more room.) There is also a small dip beside the glass on the pin side in case the flex cable folds there.

> `test_screen_plate.stl` is **stale** (older than the final case, before the 1 mm screen face). It is kept for the story only.

### Test 2: `test_usb_corner` (USB hole and standoffs)

**What we did.** A corner of the case with the USB-C hole and a perfboard standoff.

**Challenges and fixes.**

- The USB hole at **13 x 8.5 mm** fitted, but looked too big. It went down to **11.5 x 7.5 mm**.
- The standoffs were **8 mm** tall, which was too tall for my bolts. They went down to **4 mm** (just enough room for solder joints under the board).
- Wires from the display come round the sides of the perfboard, so we added **12 mm of wire room each side** (and 6 mm in front). Nothing may cross the standoff corners, and wires cannot exit past the USB edge.

### Test 3: the button strip

The button strip mount (its 80 mm perfboard strip bolts onto 4 posts with M2 x 12 countersunk bolts from the front, with nuts behind) was **perfect the first time**, so we left it alone. The posts set the cap to stick out 2 mm. The strip length is what sets the case width.

### Test 4: `test_thread` (the thumb-screw thread)

**What we did.** The case lid is held by two **printed thumb screws**, so I printed just the screw and a threaded block to try the thread.

**Challenge.** Printed threads are fiddly: too tight and they jam, too loose and they wobble.

**Solution.** The fit is controlled by one number, `ts_clr` in `params.scad`. A clearance of **0.3 mm turned out snug**. That value is now locked in.

| Test | File | Result |
|---|---|---|
| Screen plate | `test_screen_plate` | Posts did not work, so window + pocket (1 mm face) |
| USB corner | `test_usb_corner` | USB 11.5 x 7.5, standoffs 4 mm, 12 mm wire room |
| Button strip | (in the test plate) | Perfect first time |
| Thread | `test_thread` | `ts_clr` 0.3 mm snug |

---

## Phase 3: wiring without a multimeter

I had no multimeter, so we let the XIAO test its own wiring. Two sketches in this repo do that.

### `wire_test/wire_test.ino`

**Idea.** Every signal pin is set to input with a weak internal **pull-up** (it reads HIGH unless something drags it LOW). Then:

1. Any pin that reads LOW with nobody driving it must be touching **GND**.
2. The sketch drives each pin LOW in turn. Any other pin that follows it LOW is **connected** to it, either through your test jumper or through a solder bridge.

**How I used it.**

1. Unplug the display from the 8-hole connector.
2. Flash `wire_test`, open the Serial Monitor at 115200.
3. Push one end of a bare jumper into the connector hole that goes to the display's GND pin, and the other end into each other hole in turn.
4. The monitor names the XIAO pin you reached (CS to D1, RESET to D2, DC to D3, SDI to D10, SCK to D8). Pressing the button should show D0 to GND.

| What you see | Meaning |
|---|---|
| Nothing for a hole | That wire or one of its solder joints is open |
| A different pin than expected | Wires swapped: fix the order |
| Two pins at once, or a pin with no jumper | Solder bridge / short |

It deliberately does **not** let you poke VCC or LED into signal holes: 5 V on an ESP32 pin could damage it.

### `power_test/power_test.ino`

The matching check for the display's **VCC and LED** wires. The signal pins are set to **pull-downs and never driven**. A jumper from the CS hole to the VCC or LED hole should report 3V3. This is only safe because VCC and LED are wired to **3V3, not 5V**. Never join VCC or LED to the GND hole.

### Challenge: flipped connector

The 8-wire connector only works **one way round**. Plugged in flipped, the screen stays **completely dark** (this happened to me once). All 8 wires were checked with these sketches, so I knew the wiring was fine and the connector was the problem.

---

## Phase 4: the real case

**What we did.** `cad/case.scad` makes **three printed parts**:

- **Main body**: floor, sides, the sloped front with the screen window and button, perfboard standoffs, the USB hole and 2 threaded posts.
- **Top-back lid** that **lifts straight up**.
- **2 big printed thumb screws** (10 mm, coarse 3 mm round thread, made in OpenSCAD by twisting an off-centre circle). They go in from the back through clearance holes in the lid into the threaded posts.

![Cutaway](../cad/renders/cutaway_side.png)

**The cut.** One flat plane splits the body from the lid. Because the lid lifts straight up, its locating lips are only on the two sides (a lip on the back or top would hook on the body).

### Automated checks before printing

Because a failed print costs hours, we scripted checks and re-ran them after every change:

| Check | What it proves |
|---|---|
| **Clash checks** (`part="clash"`): body and lid against each stand-in (screen, jumpers, button, perfboard, wire zones), and body vs lid | Nothing collides. Body vs lid should be **zero volume** |
| **Lift check** (`part="lift"`) at several heights | The lid comes off clear |
| **One-piece check**: count separate pieces in each STL | Each part must be 1 piece (a missing overlap once left the posts floating) |
| **Non-manifold edge check**: every edge shared by exactly 2 triangles | The slicer will accept the file |

**Challenge.** Bambu Studio reported **"1 non-manifold edge"**. Two solids only touched exactly along a line (the lid lip on the cut line, and the screw-tip chamfer), so the model was not a clean solid.

<img src="images/bambu_non_manifold_error.png" alt="Bambu Studio error: 1 non-manifold edge on lid.stl" width="420">

**Solution.** Always **overlap unioned parts by at least 0.5 mm**, never exact contact or a shared coplanar face.

![Exploded view](images/render_exploded.png)

---

## Phase 5: printing

**What we did.** Printed the main body, the lid and 2 thumb screws in PLA on a Bambu A1 Mini.

The plan in Bambu Studio. The thin tree supports along the side walls hold up the button-strip posts, which stick out from the inside of the sloped front:

<img src="images/slicer_tree_supports.png" alt="Bambu Studio preview of the main body with tree supports inside" width="640">

**Challenge.** The slicer's **tree supports** for the 4 button-strip posts grew up from the tops of the **perfboard standoffs**, and one of those supports **snapped mid-print**. I kept printing anyway and the case survived.

<img src="images/print_snapped_support.jpg" alt="Main body mid-print: a tangle of snapped support on top of a perfboard standoff" width="420">

*Mid-print: the tangle on the standoff at the top left is the support that snapped.*

**Solution / recommendation.** Use **"Support on build plate only"**, or design features that are self-supporting. (Supports used in my print: tree/auto, for the top edge of the glass window and the 5 mm strip of top.)

<!-- TODO: photo/GIF of the thumb screws going in -->

---

## Phase 6: assembly and fit fixes

**What we did.** Fitted the screen, button strip, perfboard and lid.

**Challenge 1: pin stubs.** The display's **header-pin solder stubs stick out of the FRONT of the red board**, next to the glass. With only a 1 mm screen face they hit the plastic, so the board could not sit flat. **I cut a slot by hand** to make room.

<img src="images/hand_cut_pin_slot.jpg" alt="Front of the printed case with a hand-cut slot beside the glass showing the red board and pin stubs" width="420">

*The hand-cut slot on the right of the glass. You can see the red board and the pin stubs through it.*

**Solution: a cover strip.** `cad/cover_strip.scad` is a printed cover that hides the slot. It went through iterations:

1. Claude's first idea: a strip with ends scooped round the screw heads, glued or taped on. Not what I wanted, so it was never printed.
2. My sketch of a **rectangle with 2 holes**, held by the two right-hand screen bolts:

   <img src="images/cover_strip_sketch.png" alt="My sketch: a long rectangle with a hole near each end" width="120">

3. A **flat** version with **head recesses**, so the short screws still reach the nut. It's printed at **0.12 mm layers** so the thin parts under the screw heads get 5 layers instead of 3. The first version of this would have printed with its thin ends hanging in mid-air, which showed up when I checked it in the slicer. It was fixed before printing.

   <img src="images/slicer_012_layers.png" alt="Bambu Studio set to 0.12 mm layer height for the cover strip" width="640">

**The model has since been updated** with that pad built into the case itself (a raised pad on the outside of the face, with a hollow behind it for the pin stubs), so a new print does not need the slot or the strip. `cover_strip.stl` stays in the repo as the retrofit.

![Front of the case with the pin-side pad](../cad/renders/assembled_front.png)

**Challenge 2: tricky assembly.** Holding tiny nuts with fingers in tight spots was fiddly. See [lessons learned](../README.md#lessons-learned).

The finished clock, with the cover strip fitted on the right of the glass:

<img src="images/finished_front.jpg" alt="Finished clock from the front with the cover strip fitted" width="420"> <img src="images/finished_inside.jpg" alt="Inside the finished clock with the lid off" width="420">
<!-- TODO: GIF of the finished clock running -->

---

## What I'd do differently

1. **Design for assembly.** A removable front panel or a sled the electronics slide out on, and a more elegant build.
2. **Clamp the lid at both ends.** Two thumb screws low on the back let the lid pivot and gap at the top seam.
3. **Model the hidden bits** of bought modules: pin stubs, solder, flex cables.
