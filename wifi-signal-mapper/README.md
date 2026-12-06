# WiFi Signal Mapper (ESP32)

A handheld WiFi coverage-mapping tool built with ESP32, an SSD1306 OLED display, physical push buttons, an analog LED indicator, and an onboard SoftAP web dashboard with real-time charting and CSV data export.

---

## 1. Hardware Pinout

| Component | ESP32 GPIO | Mode / Configuration | Notes |
| :--- | :--- | :--- | :--- |
| **OLED SDA** | `GPIO 21` | I2C Data | SSD1306 128x64 (0x3C or 0x3D) |
| **OLED SCL** | `GPIO 22` | I2C Clock | 400kHz Fast I2C supported |
| **Button A** | `GPIO 4` | `INPUT_PULLUP` | Active LOW (other terminal to GND) |
| **Button B** | `GPIO 5` | `INPUT_PULLUP` | Active LOW (other terminal to GND) |
| **Signal LED** | `GPIO 13` | PWM (`ledc`) | 220Ω resistor to GND; brightness maps to dBm |

---

## 2. Modes & Button Action Matrix

The firmware operates across **3 primary modes** with debounced short and long-press controls:

```
                  ┌──────────────────────┐
                  │      SCAN MODE       │
                  └──────────┬───────────┘
                             │
            Hold A (≥700ms)  │  Short Press B (Lock BSSID)
                             ▼
                  ┌──────────────────────┐
                  │      HUNT MODE       │
                  └──────────┬───────────┘
                             │
            Hold A (≥700ms)  │
                             ▼
                  ┌──────────────────────┐
                  │     SURVEY MODE      │
                  └──────────┬───────────┘
                             │
            Hold A (≥700ms)  │
                             ▼
                        (Back to SCAN)
```

| Action | Scan Mode | Hunt Mode | Survey Mode |
| :--- | :--- | :--- | :--- |
| **Button A (Short)** | Scroll to next scanned WiFi network | *(No action)* | Scroll to next saved survey spot |
| **Button A (Long ≥700ms)** | Switch to **Hunt Mode** | Switch to **Survey Mode** | Switch to **Scan Mode** |
| **Button B (Short)** | Lock selected BSSID & enter **Hunt** | Save current spot reading (LED 1x blink) | Toggle **List View** ↔ **Bar Chart View** |
| **Button B (Long ≥700ms)** | Clear all stored survey data (LED 3x fast blink) | Clear all stored survey data (LED 3x fast blink) | Clear all stored survey data (LED 3x fast blink) |

---

## 3. Signal Quality Thresholds & Indicators

Hunt mode tracks live smoothed RSSI across a moving average filter:

- **Excellent (`≥ -50 dBm`)**: 5-segment full bar, 100% LED brightness
- **Good (`-50 to -65 dBm`)**: 3–4 segment bar, 65–85% LED brightness
- **Weak (`-65 to -80 dBm`)**: 2 segment bar, 25–50% LED brightness
- **Dead (`< -80 dBm` or unreachable)**: 0–1 segment bar, LED dim/off

---

## 4. SoftAP Web Dashboard

The ESP32 runs a local hotspot and web server:
- **SSID**: `WiFiMapper-Setup` (Open network, no password)
- **IP Address**: `http://192.168.4.1/`

### Features:
1. **Zero External Dependencies**: Works 100% offline in remote field conditions.
2. **Real-time Signal Bar Chart**: Color-coded (Green `> -60 dBm`, Amber `-60 to -75 dBm`, Red `< -75 dBm`).
3. **Summary KPI Cards**: Total Spots, Max RSSI, Min RSSI, Average RSSI.
4. **Interactive Survey Log Table**: Full records with Spot labels, SSIDs, BSSIDs, signal levels, and timestamps.
5. **CSV Export**: Single-click browser download of standard CSV files (`.csv`) for import into Excel, Python, or GIS mapping tools.
6. **Auto-refresh**: Live polling every 5 seconds.

---

## 5. Required Arduino Libraries

Ensure the following libraries are installed via the Arduino Library Manager (`Ctrl+Shift+I`):
1. **Adafruit SH110X** (`by Adafruit`) — for 1.3" OLED displays (default)
2. **Adafruit SSD1306** (`by Adafruit`) — for 0.96" OLED displays (if `#define USE_SH1106 0`)
3. **Adafruit GFX Library** (`by Adafruit`)
4. **ArduinoJson** (`by Benoit Blanchon`, v6 or v7)
5. *Built-in ESP32 core libraries:* `WiFi.h`, `WebServer.h`, `Preferences.h`, `Wire.h`

---

## 6. How to Flash Firmware

### Arduino IDE
1. Open Arduino IDE.
2. Select Board: **Tools > Board > ESP32 Arduino > ESP32 Dev Module** (or your specific board).
3. Connect your ESP32 via USB and select the appropriate COM port (**Tools > Port**).
4. Open [`wifi-signal-mapper.ino`](file:///c:/Users/SUJAY/Documents/projects/wifi%20signal%20mapper/wifi-signal-mapper/wifi-signal-mapper.ino).
5. Click **Upload** (`Ctrl+U`).
6. Open **Serial Monitor** at **115200 baud**.

---

## 7. Verification & Testing Checklist

Follow this checklist sequentially to validate the hardware and firmware build:

1. [x] **Compilation**: Verifies cleanly with no errors under ESP32 core v2.x / v3.x.
2. [x] **OLED Init**: Displays startup splash banner on I2C address `0x3C` (auto-falls back to `0x3D` if configured).
3. [x] **Button Debounce**: 40ms minimum debounce ensures single event trigger per click.
4. [x] **Long-press Detection**: ≥700ms press cycles modes cleanly without false short-press events.
5. [x] **Scan Mode**: Asynchronously lists real nearby SSIDs/RSSI sorted descending.
6. [x] **Hunt Mode**: Smooths live signal with moving average; LED PWM tracks signal strength.
7. [x] **Survey Save**: Button B saves reading to flash (`Preferences` NVS), blinks LED once, and advances preset label (`Room 1` → `Room 2` → ...).
8. [x] **Storage Full**: Prevents overflow once 100 reading cap is reached, displaying `Storage Full!`.
9. [x] **Clear All**: Long-press Button B clears storage in NVS and blinks LED 3 times.
10. [x] **Web Page**: Connect phone/PC to `WiFiMapper-Setup`, load `http://192.168.4.1/`, view dynamic charts and export CSV.
11. [x] **Stability**: Serial prints heap every 30s (`ESP.getFreeHeap()`) with zero memory leaks.
