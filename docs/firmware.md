# Firmware deep dive

[Back to the README](../README.md)

The firmware is one Arduino sketch, [`clock_code/HerPixelClock.ino`](../clock_code/HerPixelClock.ino), plus the generated sprite data [`her_scenes.h`](../clock_code/her_scenes.h). It was written with AI assistance and tested on the real hardware.

## The main loop

The sketch is **cooperative**: there are no tasks or threads, just one `loop()` that does small jobs in order and draws a frame every `FRAME_MS = 80` ms (about 12 fps).

```mermaid
flowchart TD
    A["loop starts"] --> B["handleButton: debounce, short press, long press, 30 s auto-return"]
    B --> C["maybeUpdateWeather: fetch every 15 min, retry every 1 min until first success"]
    C --> D{"80 ms since last frame?"}
    D -- "no" --> A
    D -- "yes" --> E["read time from NTP clock"]
    E --> F{"screen mode"}
    F -- "clock" --> G["renderClock into the canvas"]
    F -- "weather" --> H["renderWeather into the canvas"]
    G --> I["drawTransitionMask: pixel dissolve for 360 ms after a switch"]
    H --> I
    I --> J["drawHoldOverlay: KEEP HOLDING progress while button is held"]
    J --> K["pushFrame: diff against sentFrame, send only changed 8-row bands"]
    K --> A
```

## Drawing: frame buffer in PSRAM

- `Arduino_Canvas *gfx` is a 320 x 240 frame buffer (about 150 KB), allocated in **PSRAM**. `gfx->begin()` fails without **Tools > PSRAM > "OPI PSRAM"**, and the sketch prints a hint to the Serial Monitor.
- All drawing goes into `gfx` (the canvas), **never straight to `panel`**, or the diff described below gets out of sync.
- The display runs in landscape (`SCREEN_ROTATION 1`; use 3 if the picture is upside down), over SPI at 40 MHz (drop to 27 MHz if you see glitches). It uses the library's "type2" ILI9341 init, which includes gamma tables for much better contrast.

## Anti-flicker flush

`pushFrame()` keeps `sentFrame`, a second PSRAM copy of what is currently on the glass.

1. Compare the new frame with `sentFrame` in **8-row bands** with `memcmp`.
2. Merge neighbouring changed bands into one transfer.
3. Send only those with `panel->draw16bitRGBBitmap`, and copy them into `sentFrame`.

The big clock digits only change once a minute, so most frames send just the animated sprite and the blinking colon. If the extra buffer cannot be allocated, it falls back to a full push.

## Sprites: RLE-compressed 64 x 64 frames

`her_scenes.h` is generated (see the [art section](../README.md#the-art-aseprite)) and contains:

- 122 frames of 64 x 64 pixels, stored as **run-length encoded** pairs: `(count - 1, palette index)`.
- A **36-colour RGB565 palette** (`HER_PAL`).
- `HER_FRAME_OFS`: where each frame starts in the data.
- `HER_SCENES[]`: for each scene, its first frame, frame count and per-frame time. They are indexed by the `HerSceneId` enum.

`drawHerFrame()` picks the current frame from `millis()`, then decodes the RLE **straight into the frame buffer at 2x scale** (each art pixel becomes a 2 x 2 block), so a 64 x 64 sprite shows as 128 x 128. The `STYLE[]` array in the sketch (label and colours per scene) **must stay in the same order as `HerSceneId`**.

## Choosing the scene

`pickScene()` works from the hour, the weekday and the weather:

```mermaid
flowchart TD
    S["pickScene"] --> N{"23:00 to 06:00?"}
    N -- "yes" --> NIGHT["Sleeping"]
    N -- "no" --> R{"wet weather: rain, snow or thunder?"}
    R -- "yes" --> RAIN["Rainy day, umbrella"]
    R -- "no" --> M{"before 09:00?"}
    M -- "yes" --> MORN["Good morning"]
    M -- "no" --> D{"before 18:00?"}
    D -- "no" --> EVE["Evening"]
    D -- "yes" --> W{"weekend?"}
    W -- "no" --> STUDY["Work mode"]
    W -- "yes" --> H{"before 13:00?"}
    H -- "yes" --> PARK["Weekend, park"]
    H -- "no" --> GAME["Game time"]
```

Rain overrides everything except sleeping. The progress bar under the clock shows how far through the current time block you are.

## Text: a custom 3 x 5 font

`FONT[]` holds each glyph as 5 rows of up to 3 bits. `drawText()` paints every set bit as a filled `scale x scale` square, so the same tiny font works at any size (the big clock digits use scale 13). Only **uppercase** is defined (lowercase is folded to uppercase), plus digits and a few symbols; `*` is drawn as a **degree sign**. Unknown characters become spaces, so add a glyph to `FONT[]` if you need a new one.

## Weather

`fetchWeather()` calls [Open-Meteo](https://open-meteo.com/) over HTTPS (with `setInsecure()`, which is fine for public weather data) for the current temperature, feels-like, humidity, wind, weather code and a 4-day forecast, and parses it with ArduinoJson v7. Weather codes become one of 7 animated 16 x 16 icons (sun, partly cloudy, cloud, fog, rain, snow, thunder). It refreshes every 15 minutes and retries every minute until the first success.

The location comes from the IP address: at boot, `fetchLocation()` asks ip-api.com (plain HTTP, no key) for the city, latitude, longitude and UTC offset, saves them in flash (`Preferences` namespace `"loc"`), and sets the clock's time zone. The weather request uses `timezone=auto`, and its `utc_offset_seconds` re-sets the time zone on every refresh, so daylight-saving changes are picked up within 15 minutes. If the lookup fails, the last saved place is used (or the `FALLBACK_*` values, Tokyo), and it is retried before the next weather fetch.

## WiFi setup (captive portal)

WiFi credentials are stored in flash (`Preferences`, namespace `"wifi"`), **not in the code**.

```mermaid
flowchart TD
    BOOT["Boot"] --> LOAD["Load saved WiFi from flash"]
    LOAD --> Q{"No saved WiFi, or button held at boot?"}
    Q -- "yes" --> PORTAL
    Q -- "no" --> TRY["Try to connect, up to 20 s"]
    TRY --> OK{"Connected?"}
    OK -- "yes" --> RUN["Sync time with NTP, fetch weather, run the clock"]
    OK -- "no" --> PORTAL
    RUN --> LP{"Button held for 5 s?"}
    LP -- "yes" --> PORTAL
    PORTAL["Setup portal: AP HerClock-Setup, page at 192.168.4.1"] --> SAVE["User picks WiFi and password, then Save"]
    SAVE --> RST["Store in flash, then ESP.restart"]
    RST --> BOOT
    PORTAL -. "5 min timeout, only if a WiFi was saved before" .-> RST
```

How the portal works (`runSetupPortal`):

1. It scans for nearby networks so the page can offer a list.
2. It starts a WiFi access point named **`HerClock-Setup`**, and a small DNS server that answers every address with the clock's own IP.
3. A web server answers `/` (the form) and `/save`. Any other address (phones probe things like `/generate_204`) is redirected to `http://192.168.4.1/`, which is what makes the setup page **pop up by itself**.
4. When you press Save, the credentials go into flash and the clock restarts. It **never returns**; it always ends in `ESP.restart()`.
5. The screen shows the steps (join the WiFi, a page opens or go to 192.168.4.1, pick your WiFi and password, save).

The clock only works with **2.4 GHz** WiFi, not 5 GHz.

## The button

One button on **D0**, wired to GND, using the internal pull-up (`INPUT_PULLUP`).

| Action | Result |
|---|---|
| Short press (under 1 s) | Toggle clock / weather screen. The weather screen returns to the clock after 30 s |
| Hold from 1 s | A "KEEP HOLDING FOR WIFI SETUP" bar appears |
| Hold 5 s | Opens the WiFi setup portal |
| Held while plugging in | Also opens the WiFi setup portal |

Input is debounced with a 30 ms stable window.

## Pin map

| Signal | XIAO pin |
|---|---|
| TFT SCK | D8 |
| TFT SDI / MOSI | D10 |
| TFT CS | D1 |
| TFT DC / RS | D3 |
| TFT RESET | D2 |
| Button | D0 (other leg to GND) |

The TFT also needs VCC, GND and LED (backlight), all on 3V3 and GND. See the [wiring diagram](images/wiring.svg).
