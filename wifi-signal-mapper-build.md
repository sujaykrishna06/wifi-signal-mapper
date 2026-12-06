# WiFi Signal Mapper — Build Spec (ESP32)

## 1. Project goal
Build Arduino/ESP32 firmware for a handheld WiFi coverage-mapping tool, plus a small web
page hosted by the ESP32 itself, that a phone can open to view logged readings as a
chart/table. Three modes: **Scan**, **Hunt**, **Survey**. Two physical buttons and one
LED are the entire input/output beyond the OLED.

Target: fully working, testable firmware + web UI, built and validated end to end.

## 2. Hardware (already wired — do not change without asking)
| Component            | Pin      | Notes                                              |
|-----------------------|----------|-----------------------------------------------------|
| OLED (SSD1306, 128x64)| GPIO21 (SDA), GPIO22 (SCL) | I2C, address 0x3C (typical — confirm via I2C scan if display stays blank) |
| Button A — NEXT/CYCLE | GPIO4    | `INPUT_PULLUP`; other leg to GND; active LOW        |
| Button B — SELECT/SAVE| GPIO5    | `INPUT_PULLUP`; other leg to GND; active LOW        |
| LED (signal strength) | GPIO13   | PWM output via `ledc`, through 220Ω resistor to GND |

Board: ESP32 (generic dev board). Framework: Arduino core for ESP32.

## 3. Libraries
- `Adafruit_SSD1306` + `Adafruit_GFX` (OLED)
- `WiFi.h` (built-in, ESP32 core) — network scanning + SoftAP
- `WebServer.h` (built-in, ESP32 core) — simple synchronous server is fine, no need for
  the Async variant
- `ArduinoJson` — for serving readings as JSON
- `Preferences.h` (built-in) — persist saved readings across reboots (NVS storage)

## 4. Button behavior (exactly 2 physical buttons, 4 logical actions)
Implement debouncing (min. 40ms) and short-press vs long-press detection (long press =
held ≥ 700ms) for both buttons, non-blocking (no `delay()` in the main loop — use
`millis()` timing).

- **Button A short press:** move to next item in the current list (next network in Scan,
  next saved spot in Survey).
- **Button A long press:** cycle mode — Scan → Hunt → Survey → Scan.
- **Button B short press:**
  - In **Scan** mode: lock onto the currently highlighted network → switch to **Hunt**
    mode for that network's BSSID.
  - In **Hunt** mode: save the current averaged reading under the next preset label
    (see §5.3), blink LED once (200ms) to confirm, auto-advance the label pointer.
  - In **Survey** mode: toggle between list view and a simple ASCII/segment bar-chart
    view on the OLED.
- **Button B long press:** clear all saved readings (require the LED to blink 3x fast as
  confirmation feedback; no separate confirmation button — just require the long-press
  duration as the "are you sure" gate).

## 5. Modes

### 5.1 Scan mode (default/startup mode)
- Every ~3s, run `WiFi.scanNetworks()` (async mode if possible, to avoid blocking the
  button/display loop).
- OLED shows: network SSID (truncated to fit 16x2/128px width) + RSSI in dBm, one entry
  at a time; Button A short-press scrolls through the list.
- Sort list by RSSI descending by default.

### 5.2 Hunt mode
- Continuously read RSSI for the locked BSSID (re-scan and filter for that BSSID, or use
  `WiFi.RSSI()` if already connected — prefer scanning by BSSID so no association to the
  network is required).
- Apply a moving average over the last 5–10 samples to smooth noise.
- Map RSSI range (approx. -30 dBm = excellent to -90 dBm = unusable) to:
  - LED PWM brightness (brighter = stronger), AND
  - LED blink rate if you want an audible-adjacent "hot/cold" cue (optional — brightness
    alone is fine for v1).
- OLED shows: locked network name, live dBm number, and a simple bar (e.g. 5-segment
  ASCII/rect bar) for at-a-glance strength, plus a text label: Excellent / Good / Weak /
  Dead based on thresholds you define (document the thresholds in code comments).

### 5.3 Survey mode
- Maintain a fixed array of preset spot labels in code, e.g.:
  `{"Room 1","Room 2","Room 3","Corridor","Lab","Canteen","Library","Hostel Gate"}`
  — after the array is exhausted, auto-generate "Spot 9", "Spot 10", etc.
- Each save (triggered from Hunt mode, §4) stores: `{label, bssid, ssid, rssi_avg,
  timestamp_millis}` into a growing list in RAM, AND persists it to flash (`Preferences`)
  so readings survive a reboot.
- Cap stored readings at a sane limit (e.g. 100) to avoid memory issues; if the cap is
  hit, stop accepting new saves and show a "Storage full" message on the OLED.
- OLED list view: scrollable list of saved labels (Button A scrolls). Bar-chart view:
  simple relative bar per spot based on RSSI.

## 6. Web page (served by the ESP32, no internet needed)
- ESP32 runs in **SoftAP mode** (its own hotspot, e.g. SSID `WiFiMapper-Setup`, no
  password required for v1) so a phone can connect directly without needing the college
  WiFi credentials.
- Serve a single-page app at `/`:
  - Fetches `/api/readings` (JSON array of saved readings) via `fetch()`.
  - Renders a simple bar chart (plain HTML/CSS/JS — no external CDN dependency, since
    the ESP32 has no internet access to serve external libraries) showing RSSI per
    saved spot, color-coded (e.g. green >-60dBm, amber -60 to -75, red worse).
  - A "Download CSV" button that generates a CSV client-side from the fetched JSON and
    triggers a browser download.
  - Auto-refresh every 5s (simple `setInterval` + re-fetch), or a manual refresh button.
- Serve `/api/readings` as JSON: array of `{label, ssid, rssi, timestamp}`.
- Optional: `/api/clear` (POST) to clear storage from the web page too — but keep this
  main path (long-press Button B) as the primary clear method.

## 7. File structure
```
wifi-signal-mapper/
  wifi-signal-mapper.ino      // main sketch: setup(), loop(), mode state machine
  buttons.h / buttons.cpp      // debounce + short/long press detection for both buttons
  display.h / display.cpp      // all OLED rendering functions per mode
  wifiscan.h / wifiscan.cpp    // scanning, RSSI smoothing, BSSID lock/filter
  storage.h / storage.cpp      // Preferences-based save/load/clear of readings
  webserver.h / webserver.cpp  // WebServer routes + embedded HTML/CSS/JS (as a raw
                                // string literal, or SPIFFS/LittleFS if preferred)
  README.md                    // pin map, mode summary, how to flash, how to test
```
Keep modules small and single-purpose so each can be tested/reasoned about
independently.

## 8. Non-functional requirements
- No blocking `delay()` calls anywhere in `loop()` — use `millis()`-based timers for
  scan intervals, LED blinks, and button debounce, so button presses stay responsive.
- All RSSI thresholds, scan intervals, debounce time, and long-press duration should be
  `#define` or `const` at the top of the relevant file — not magic numbers scattered in
  logic.
- Code should compile cleanly with zero warnings under the Arduino ESP32 core.
- Serial debug output (via `Serial.begin(115200)`) for: mode changes, button events,
  scan results, save events, storage full — this is what we'll use to verify behavior
  during testing without needing to watch the OLED for every check.

## 9. Testing checklist (do these in order, report pass/fail for each)
1. **Compiles** with no errors/warnings for ESP32 board target.
2. **OLED init:** boots and shows something on screen (if blank, run an I2C scanner
   sketch first to confirm the OLED's I2C address and report it).
3. **Button debounce:** rapid presses on A and B each register as exactly one event per
   physical press (log via Serial).
4. **Long-press detection:** holding A ≥700ms triggers exactly one mode-cycle event, not
   a short-press event followed by a long-press event.
5. **Scan mode:** OLED updates with real nearby SSIDs/RSSI within a few seconds of boot.
6. **Hunt mode:** locking a network from Scan and watching RSSI update live as the board
   is moved closer/further from a router; LED brightness visibly changes.
7. **Survey save:** Button B in Hunt mode saves a reading, LED blinks once, label
   auto-advances; reboot the board and confirm the saved reading is still present
   (flash persistence works).
8. **Storage full:** (can shortcut by lowering the cap temporarily to 3 for this test)
   confirm the "Storage full" message appears and no crash occurs.
9. **Clear all:** long-press Button B clears all readings, LED blinks 3x, confirmed via
   Serial log and by refreshing the web page.
10. **Web page:** connect a phone to the ESP32's SoftAP, open `/`, confirm the chart
    renders with real saved data and matches what's on the OLED; confirm CSV download
    works and contains the right rows.
11. **Stability:** leave the board running in Scan/Hunt mode for 10+ minutes with no
    crashes, reboots, or memory leaks (watch free heap via
    `Serial.println(ESP.getFreeHeap())` every 30s during this test).

Report results for each numbered item above at the end, including any pin, address, or
threshold values you had to change from this spec's defaults so the physical build
stays in sync with the code.
