# WiFi Signal Mapper (ESP32)

A handheld ESP32 Wi-Fi coverage-mapping tool with an OLED display, two-button control, PWM signal-strength LED, an onboard SoftAP web dashboard, and a standalone web dashboard you can open from any device via GitHub Pages.

---

## Repository Structure

| Path | Description |
| :--- | :--- |
| `wifi-signal-mapper/` | Arduino/ESP32 firmware (`wifi-signal-mapper.ino`, OLED UI, Wi-Fi scanner, NVS storage, SoftAP web server, and firmware [README](wifi-signal-mapper/README.md)) |
| `docs/` | Standalone responsive web dashboard (`docs/index.html`) ready for **GitHub Pages** on any phone, tablet, or desktop |
| `wifi-signal-mapper-build.md` | Hardware specification, pinout, mode rules, and verification checklist |
| `WiFi_Signal_Mapper_Pitch.pptx` | Project pitch presentation |

---

## Web Dashboard (Access on Any Device)

Once published with **GitHub Pages**, anyone can open the dashboard URL (`https://<your-username>.github.io/<repo-name>/`) on any phone, tablet, or laptop:

- **Demo Mode**: Preloads a realistic 8-spot survey so the UI works out of the box.
- **CSV / JSON Import**: Drag-and-drop or import `.csv` or `.json` files exported from the ESP32's SoftAP dashboard (`http://192.168.4.1/`).
- **Direct USB Sync (Web Serial)**: On desktop Chrome or Edge, plug the ESP32 in via USB and click **Sync via USB** (`115200` baud, uses the `DUMP_JSON` serial command).
- **Filter, Chart & Export**: Search spots/SSIDs, inspect KPI cards and color-coded RSSI bars, and export CSVs.

### Enable GitHub Pages (2 clicks)
1. Push this repository to GitHub (public repository).
2. Open **Settings → Pages** in your GitHub repository.
3. Under **Build and deployment → Source**, select **Deploy from a branch**, choose **`main`** and **`/docs`**, then click **Save**.

---

## Hardware Quick Reference

| Component | ESP32 GPIO | Notes |
| :--- | :--- | :--- |
| **OLED SDA / SCL** | `GPIO 21` / `GPIO 22` | I2C (`0x3C` / `0x3D`) |
| **Button A** | `GPIO 4` | `INPUT_PULLUP` (Short: Next, Long ≥700ms: Cycle Mode) |
| **Button B** | `GPIO 5` | `INPUT_PULLUP` (Short: Lock/Save/Toggle View, Long ≥700ms: Clear All) |
| **Signal LED** | `GPIO 13` | PWM brightness mapped to RSSI (220Ω resistor to GND) |

For full flashing instructions, library dependencies, and testing steps, see [`wifi-signal-mapper/README.md`](wifi-signal-mapper/README.md).
