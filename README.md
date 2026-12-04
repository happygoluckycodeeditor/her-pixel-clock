# Her Pixel Clock

> **AI Disclosure:** First and foremost, let me be clear about the use of AI. Some elements of this project were made with the help of Claude (Anthropic's AI). The original designs for the 3D models, the measurements and the concept drawings were made by hand, and the pixel art was drawn by hand in Aseprite. Claude checked the code and helped fix errors in it, and helped create and properly edit the OpenSCAD drawings. I would always encourage people to make their own art and their own designs first, and use AI as a supplement to polish their work. Thank you for understanding.

A 3D-printed desk clock that shows a little pixel-art character living her day, the time, and the weather. It runs on a **Seeed XIAO ESP32-S3** driving a **2.2" ILI9341 TFT**, in a wedge-shaped case you can print on almost any 3D printer. The case is engraved "HerClock V1".

This was my first hardware project, so this repo is written for beginners: it explains what we did, what went wrong, and how we fixed it.

<img src="docs/images/finished_front.jpg" alt="The finished clock on my desk, showing the study-mode scene, the time and the weather" width="480">

*The finished clock: study-mode scene, the time, and the weather (12°C).*

<!-- TODO: add a short GIF of the clock running (scene + time) -->

<img src="docs/images/render_assembly.png" alt="3D render of the finished case" width="480">

*Render of the case with stand-ins for the screen and button (made in OpenSCAD, not a photo).*

## What it does

- Shows a **64x64 pixel-art scene** (drawn by hand), scaled 2x, next to a big stacked clock.
- The scene changes with the time of day:

| When | Scene |
|---|---|
| Every day 23:00-06:00 | Sleeping |
| Every day 06:00-09:00 | Good morning (coffee) |
| Weekdays 09:00-18:00 | Work mode (laptop + lamp) |
| Sat / Sun 09:00-13:00 | Weekend (ice cream in the park) |
| Sat / Sun 13:00-18:00 | Game time |
| Every day 18:00-23:00 | Evening (phone + hearts) |
| Raining (while awake) | Umbrella scene |

- **One button.** A short press flips between the clock and the weather screen (it goes back by itself after 30 s). Hold it for 5 s to set up WiFi.
- **WiFi is set from your phone**, so no password is stored in the code.
- Weather comes from [Open-Meteo](https://open-meteo.com/) (free, no API key).

## The journey at a glance

```mermaid
flowchart LR
    P0["Phase 0<br/>Measure with a ruler"] --> P1["Phase 1<br/>Concept and sketch"]
    P1 --> P2["Phase 2<br/>Small test prints"]
    P2 --> P3["Phase 3<br/>Wire it, no multimeter"]
    P3 --> P4["Phase 4<br/>The real case in CAD"]
    P4 --> P5["Phase 5<br/>Printing"]
    P5 --> P6["Phase 6<br/>Assembly and fit fixes"]
    P6 --> L["Lessons learned"]
```

The full story, phase by phase (what we did, the challenges, and the fixes), is in **[docs/build-log.md](docs/build-log.md)**.

## Contents

- [Bill of materials](#bill-of-materials)
- [Wiring](#wiring)
- [How the code works](#how-the-code-works) (deep dive: [docs/firmware.md](docs/firmware.md))
- [Build and flash the firmware](#build-and-flash-the-firmware)
- [The art (Aseprite)](#the-art-aseprite)
- [The case (OpenSCAD)](#the-case-openscad)
- [Build log, phase by phase](docs/build-log.md)
- [Lessons learned](#lessons-learned)
- [Recommendations if you build one](#recommendations-if-you-build-one)
- [Repo map](#repo-map)

## Bill of materials

| Qty | Part | Notes |
|---|---|---|
| 1 | Seeed **XIAO ESP32-S3** | ~21 x 17.5 mm, USB-C. Needs **OPI PSRAM** (it has it). |
| 1 | **Hailege 2.2" ILI9341 SPI TFT**, 240x320 | Red PCB, M3 corner holes, 1x9 pin header on one short edge. |
| 1 | **12 x 12 mm tactile button** with round cap | Cap about 11.5 mm wide, about 9 mm tall with cap. |
| 1 | **4 x 6 cm perfboard** (2.54 mm pitch) | Holds the XIAO. |
| 1 | **2 x 8 cm perfboard strip** | Holds the button. |
| a few | Female pin sockets (2.54 mm) | The XIAO plugs into these. |
| a few | Dupont jumper wires | Display to perfboard, plus the 8-hole female connector. |
| 4 | **M3 bolts + nuts** (screen) | **M3 x 8 recommended.** I used M3 x 6, which only just reach the nut. |
| 4 | **M2 x 12 countersunk bolts + nuts** | Button strip. |
| 4 | **M2 x 10 bolts + nuts** | Perfboard (M2 x 8 just about works). |
| 1 | USB-C cable | Power and programming. |
| - | PLA filament | |
| - | 3D printer | I used a **Bambu A1 Mini** (180 mm bed). Anything with a bed of at least ~100 mm works. |

Software: **Arduino IDE**, the **esp32 core** by Espressif, and these libraries: **GFX Library for Arduino** (moononournation) and **ArduinoJson v7**. For the case: **OpenSCAD** and a slicer (I used Bambu Studio). For the art: **Aseprite**.

Tools I wished I had: **digital calipers** (see [recommendations](#recommendations-if-you-build-one)).

## Wiring

![Wiring diagram](docs/images/wiring.svg)

| Signal | XIAO pin | Display pin |
|---|---|---|
| SPI clock | D8 | SCK |
| SPI data | D10 | SDI (MOSI) |
| Chip select | D1 | CS |
| Data / command | D3 | DC / RS |
| Reset | D2 | RESET |
| Power | 3V3 | VCC |
| Backlight | 3V3 | LED |
| Ground | GND | GND |
| Button | D0 | (other leg to GND) |

The display's **MISO/SDO** and SD-card pins are not used. VCC and LED are wired to **3V3, not 5V**.

**Gotchas**

- The 8-wire connector only works **one way round**. If it is plugged in flipped, the screen stays completely dark. (This happened to me.)
- You can check the perfboard wiring without a multimeter: see [Phase 3 in the build log](docs/build-log.md#phase-3-wiring-without-a-multimeter) and the `wire_test/` and `power_test/` sketches.

Prototype on a breadboard (the screen is showing the WiFi setup page):

![Breadboard prototype](docs/images/prototype_breadboard.jpg)

Inside the finished clock (lid off). The XIAO sits on the 4 x 6 cm perfboard on the floor, the USB-C cable comes out of the back, and the two white blocks are the threaded posts the thumb screws go into:

<img src="docs/images/finished_inside.jpg" alt="Inside the finished clock with the lid off: perfboard, XIAO, wires and the two threaded posts" width="480">

<!-- TODO: add a close-up of the perfboard wiring (front and back) -->

## How the code works

The firmware is a single Arduino sketch, [`clock_code/HerPixelClock.ino`](clock_code/HerPixelClock.ino), plus [`her_scenes.h`](clock_code/her_scenes.h) (the sprite data). The code was written with AI assistance and then tested on the real hardware. Here is the plain-English version; [docs/firmware.md](docs/firmware.md) has more detail and diagrams.

- **A simple loop, about 12 frames per second.** There are no operating-system tasks. `loop()` does a few small jobs in order, then draws one frame every 80 ms (`FRAME_MS`). 12 fps feels nicely "pixel-y" and is plenty for a clock.
- **Draw in memory first.** Everything is drawn into a 320 x 240 **frame buffer** that lives in the ESP32-S3's **PSRAM** (extra RAM). That is why you must set **Tools > PSRAM > "OPI PSRAM"** in the Arduino IDE: without it the buffer cannot be allocated and the screen never starts.
- **Anti-flicker: only send what changed.** Re-sending the whole picture 12 times a second makes the screen flicker. Instead the code keeps a second copy of what is currently on the glass and compares the new frame to it in strips of 8 rows. Only strips that changed are sent over SPI. The big digits change once a minute, so they stay rock solid.
- **Compressed sprites.** Each scene is a set of **64 x 64 frames**, stored run-length encoded (RLE: "this colour, N pixels in a row") with a 36-colour palette, all in flash. The scene is decoded straight into the frame buffer at **2x scale** (so 64x64 becomes 128x128 on screen).
- **Picking the scene.** `pickScene()` looks at the hour and the day of the week, and switches to the umbrella scene when Open-Meteo says it is wet (rain, snow or thunder) and she is awake.
- **Custom pixel font.** Text uses a hand-made **3 x 5 pixel font** (uppercase only; `*` is drawn as a degree sign). Glyphs are tiny bitmaps, scaled up with filled rectangles.
- **Weather.** The clock asks Open-Meteo for the current conditions and a 4-day forecast over HTTPS every 15 minutes (retrying every minute until the first success).
- **WiFi setup from your phone.** On first boot the clock opens its own WiFi network **`HerClock-Setup`**. Join it from your phone, a setup page pops up (or go to `192.168.4.1`), pick your WiFi and password, and it saves them in flash and restarts.
- **The button.** A short press (under 1 s) toggles clock / weather. Holding for 5 s opens WiFi setup, with an on-screen "keep holding" progress bar.

Pin map: see [Wiring](#wiring).

### Build and flash the firmware

1. Install the **Arduino IDE** and add the **esp32 core by Espressif** (Boards Manager).
2. Install the libraries (Library Manager): **GFX Library for Arduino** (moononournation) and **ArduinoJson** (version 7).
3. Open `clock_code/HerPixelClock.ino`. `her_scenes.h` must sit in the same folder (it shows up as a second tab).
4. Select **Tools > Board > XIAO_ESP32S3** and **Tools > PSRAM > "OPI PSRAM"**.
5. Edit your settings near the top of the sketch (see below), then upload.
6. Open the Serial Monitor at **115200 baud** to see logs.
7. If the picture is upside down, change `SCREEN_ROTATION` from 1 to 3.

With `arduino-cli` the equivalent should be (the FQBN option name is unverified against the installed core):

```bash
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32S3:PSRAM=opi clock_code
arduino-cli upload -p <port> --fqbn esp32:esp32:XIAO_ESP32S3:PSRAM=opi clock_code
```

**Location is automatic.** At every boot the clock asks [ip-api.com](https://ip-api.com/) where its internet connection is, and uses that city, its coordinates and its time zone for the clock and the weather. The place is remembered in flash, and Open-Meteo's answer keeps the time zone right through daylight-saving changes. It's your internet provider's location, so it may be a nearby town. `FALLBACK_CITY` / `FALLBACK_LAT` / `FALLBACK_LON` / `FALLBACK_UTC_OFFSET` near the top of the sketch (Tokyo) are only used until the first lookup works.

## The art (Aseprite)

Every sprite and scene in this clock was **drawn by hand in Aseprite**. The animation frames were then converted into the RLE data in `her_scenes.h` by a small generator script that is not part of this repo, so please treat `her_scenes.h` as generated output (don't hand-edit it).

The animated GIFs of every scene are in [`sprites/`](sprites/README.md).

### Scenes

There are 7 scenes, each a small looping animation. The in-code order is `HER_NIGHT, HER_MORNING, HER_STUDY, HER_EVENING, HER_RAIN, HER_WEEKEND_PARK, HER_WEEKEND_GAME`.

<table>
<tr>
<td align="center"><img src="sprites/gf_night.gif" width="160" alt="Night scene"><br><b>Night</b><br><sub>23:00-06:00</sub></td>
<td align="center"><img src="sprites/gf_morning.gif" width="160" alt="Morning scene"><br><b>Morning</b><br><sub>06:00-09:00</sub></td>
<td align="center"><img src="sprites/gf_study.gif" width="160" alt="Study scene"><br><b>Study</b><br><sub>Weekdays 09:00-18:00</sub></td>
<td align="center"><img src="sprites/gf_evening.gif" width="160" alt="Evening scene"><br><b>Evening</b><br><sub>18:00-23:00</sub></td>
</tr>
<tr>
<td align="center"><img src="sprites/gf_rain.gif" width="160" alt="Rain scene"><br><b>Rain</b><br><sub>When raining, while awake</sub></td>
<td align="center"><img src="sprites/gf_weekend_park.gif" width="160" alt="Weekend park scene"><br><b>Weekend park</b><br><sub>Sat/Sun 09:00-13:00</sub></td>
<td align="center"><img src="sprites/gf_weekend_game.gif" width="160" alt="Weekend game scene"><br><b>Weekend game</b><br><sub>Sat/Sun 13:00-18:00</sub></td>
</tr>
</table>
<!-- TODO: screenshot / photo of the weather screen -->

## The case (OpenSCAD)

The case is a wedge ("tent") shape with the screen on a front slope tilted **65 degrees** from the desk. Everything is parametric: all measurements live in [`cad/params.scad`](cad/params.scad), and the part files `include` it. Change numbers there, not in the part files.

![Exploded view: body, lid and two thumb screws](docs/images/render_exploded.png)

*Exploded view. The lid lifts straight up; two printed thumb screws from the back hold it on.*

![Cutaway side view](cad/renders/cutaway_side.png)

*Cutaway: perfboard on standoffs in the base, the screen on the sloped front, the button below it, and the USB-C cable at the back.*

Printable parts (in [`cad/stl/`](cad/stl/)):

| File | What | Print |
|---|---|---|
| `main_body.stl` | Floor, walls, sloped front with screen window and button, standoffs, USB hole, 2 threaded posts | As exported, floor down |
| `lid.stl` | Top-back lid | Lying back-face-down (`part="print_lid"` in `case.scad`) |
| `thumbscrew.stl` | Printed thumb screw (print 2) | Knob down |
| `cover_strip.stl` | Retrofit cover for the pin-stub slot (only for the first print; the current case has it built in) | Flat |
| `test_*.stl` | Small test pieces (see the build log) | |

> **Heads up:** `test_screen_plate.stl` is **stale**: it is an older version than the final case (it predates the 1 mm screen face). It is kept only for the story.

Export STLs yourself with:

```bash
openscad -o cad/stl/main_body.stl --backend=manifold -D 'part="body"' cad/case.scad
```

**Fasteners: nuts and bolts only.** Nothing threads into or is pressed into plastic (no heat-set inserts, no hex nut traps). Holes are plain clearance holes, and bolt heads sit in round recesses. The one exception is the lid's printed thumb screws, which use a coarse round thread I made in OpenSCAD.

## Lessons learned

1. **Design for assembly.** Putting the case together was fiddly, with my hands in tricky spots holding nuts while bolts turned. Next time I would design a removable front panel or a sled the electronics slide out on, and make the whole thing more elegant.
2. **Clamp lids at both ends.** My lid is held only by two thumb screws low on the back, so it pivots and the seam at the top gaps. Add a second fixing near the top.
3. **Model the hidden bits of bought modules.** Header-pin solder stubs, solder blobs and flex cables all take up space that the listing never mentions. The display's pin stubs stuck out of the front of the red board and hit my 1 mm screen face.

## Recommendations if you build one

- **Use calipers, not a ruler.** My ruler measurements were only good to about +/- 1 mm, which is why the CAD has fit tolerances and test prints.
- **Measure your own modules.** Listing sizes vary, and some are the *package*, not the part.
- **Print small test pieces first** (a screen plate, the USB corner, the thread). Each one cost minutes and saved a full re-print.
- **Buy M3 x 8** for the screen. M3 x 6 only reaches about 3 turns into the nut.
- If the picture is upside down, set **`SCREEN_ROTATION` to 3**.
- Location and time zone come from the IP address automatically; the `FALLBACK_*` settings only matter if that lookup has never worked.
- Enable **OPI PSRAM** in the Arduino IDE, or the screen will not start.
- Power VCC and LED from **3V3**, never 5V.
- Use **tree supports carefully**, or "support on build plate only" (see the build log).
- Keep unioned solids **overlapping by at least 0.5 mm** in CAD, or your slicer may complain about non-manifold edges.
- Use the **wire-test sketches** to check your soldering instead of buying a multimeter, but do buy one if you can.

## Repo map

```
.
├── README.md                  <- you are here
├── CLAUDE.md                  <- detailed project notes (hardware, decisions, lessons)
├── clock_code/
│   ├── HerPixelClock.ino      <- the firmware
│   └── her_scenes.h           <- generated sprite data (RLE frames + palette)
├── wire_test/wire_test.ino    <- check perfboard wiring without a multimeter
├── power_test/power_test.ino  <- check the display's VCC/LED wires
├── cad/
│   ├── params.scad            <- every measurement and fit tolerance
│   ├── case.scad              <- the real case (body, lid, thumb screws, previews)
│   ├── cover_strip.scad       <- retrofit cover for the pin-stub slot
│   ├── test_screen_plate.scad <- test print 1 (stale, older design)
│   ├── test_usb_corner.scad   <- test print 2
│   ├── test_thread.scad       <- test print 3 (thumb-screw thread)
│   ├── stl/                   <- printable files (.stl and .3mf)
│   └── renders/               <- PNG renders
├── docs/
│   ├── build-log.md           <- the build, phase by phase
│   ├── firmware.md            <- code deep dive and diagrams
│   └── images/                <- wiring diagram, photos, renders
└── sprites/                   <- hand-drawn scene GIFs (Aseprite exports)
```

## Credits and tools

- Firmware libraries: [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX), [ArduinoJson](https://arduinojson.org/).
- Weather data: [Open-Meteo](https://open-meteo.com/).
- Pixel art: Aseprite. Case: OpenSCAD. Written with help from Claude (Anthropic).
