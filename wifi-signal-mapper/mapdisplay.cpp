#include "mapdisplay.h"
#include "mapstorage.h"

DisplayManager oledDisplay;

DisplayManager::DisplayManager()
    : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET),
      i2cAddress(DEFAULT_I2C_ADDR),
      isReady(false),
      overlayExpireTime(0) {
    memset(overlayMessage, 0, sizeof(overlayMessage));
}

bool DisplayManager::begin() {
    Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);

#if USE_SH1106
    // SH1106 I2C address initialization (0x3C default, 0x3D alternate)
    if (display.begin(0x3C, true)) {
        i2cAddress = 0x3C;
        isReady = true;
    } else if (display.begin(0x3D, true)) {
        i2cAddress = 0x3D;
        isReady = true;
    } else {
        Serial.println("[OLED] Warning: SH1106 display not detected on 0x3C or 0x3D!");
        isReady = false;
        return false;
    }
    Serial.printf("[OLED] Initialized SH1106 (1.3\") successfully on I2C address 0x%02X.\n", i2cAddress);
#else
    // SSD1306 initialization
    if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        i2cAddress = 0x3C;
        isReady = true;
    } else if (display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
        i2cAddress = 0x3D;
        isReady = true;
    } else {
        Serial.println("[OLED] Warning: SSD1306 display not detected on 0x3C or 0x3D!");
        isReady = false;
        return false;
    }
    Serial.printf("[OLED] Initialized SSD1306 (0.96\") successfully on I2C address 0x%02X.\n", i2cAddress);
#endif

    display.clearDisplay();
    display.setTextColor(OLED_COLOR_WHITE);
    display.setTextWrap(false);
    display.display();
    return true;
}

void DisplayManager::showSplash() {
    if (!isReady) return;

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // Border
    display.drawRoundRect(2, 2, 124, 60, 4, SSD1306_WHITE);

    display.setCursor(18, 12);
    display.setTextSize(1);
    display.println("WIFI MAPPER v1.0");

    display.drawLine(10, 24, 118, 24, SSD1306_WHITE);

    display.setCursor(22, 32);
    display.println("Handheld Survey");
    display.setCursor(24, 46);
    display.println("Ready to scan...");

    display.display();
}

void DisplayManager::showOverlay(const char* msg, unsigned long durationMs) {
    if (!msg) return;
    strncpy(overlayMessage, msg, sizeof(overlayMessage) - 1);
    overlayMessage[sizeof(overlayMessage) - 1] = '\0';
    overlayExpireTime = millis() + durationMs;
}

void DisplayManager::drawSignalBar(int16_t x, int16_t y, int16_t width, int16_t height, int8_t rssi) {
    // 5-segment stepped bar indicator
    uint8_t segments = 0;
    if (rssi >= -50) segments = 5;
    else if (rssi >= -60) segments = 4;
    else if (rssi >= -70) segments = 3;
    else if (rssi >= -80) segments = 2;
    else if (rssi > -90) segments = 1;
    else segments = 0;

    int16_t segWidth = (width - 8) / 5;
    for (int i = 0; i < 5; i++) {
        int16_t segHeight = ((i + 1) * height) / 5;
        int16_t segX = x + i * (segWidth + 2);
        int16_t segY = y + (height - segHeight);

        if (i < segments) {
            display.fillRect(segX, segY, segWidth, segHeight, SSD1306_WHITE);
        } else {
            display.drawRect(segX, segY, segWidth, segHeight, SSD1306_WHITE);
        }
    }
}

void DisplayManager::renderScanMode(int16_t index, int16_t total, const char* ssid, int8_t rssi, uint8_t channel, bool isScanning) {
    if (!isReady) return;
    display.clearDisplay();

    // Check overlay
    if (millis() < overlayExpireTime) {
        display.drawRoundRect(4, 10, 120, 44, 4, SSD1306_WHITE);
        display.setCursor(14, 26);
        display.setTextSize(1);
        display.println(overlayMessage);
        display.display();
        return;
    }

    // Header bar
    display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    display.setCursor(2, 2);
    display.setTextSize(1);
    if (total > 0) {
        display.printf("SCAN [%d/%d]", index + 1, total);
    } else {
        display.print("SCANNING...");
    }

    if (isScanning) {
        display.setCursor(110, 2);
        display.print("*");
    }

    display.setTextColor(SSD1306_WHITE);

    if (total == 0) {
        display.setCursor(10, 28);
        display.print("Searching WiFi...");
        display.setCursor(10, 44);
        display.print("Hold tight");
    } else {
        // SSID
        display.setCursor(2, 16);
        display.setTextSize(1);
        char truncatedSSID[18];
        if (ssid && strlen(ssid) > 0) {
            strncpy(truncatedSSID, ssid, 17);
            truncatedSSID[17] = '\0';
        } else {
            strcpy(truncatedSSID, "<Hidden SSID>");
        }
        display.printf("%s", truncatedSSID);

        // RSSI & Channel
        display.setCursor(2, 30);
        display.setTextSize(2);
        display.printf("%d", rssi);
        display.setTextSize(1);
        display.setCursor(44, 34);
        display.print("dBm");

        // Small channel indicator
        display.setCursor(80, 34);
        display.printf("Ch %d", channel);

        // Mini signal icon
        drawSignalBar(90, 16, 32, 12, rssi);

        // Footer cue
        display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
        display.setCursor(2, 55);
        display.print("[A]Next  [B]Hunt");
    }

    display.display();
}

void DisplayManager::renderHuntMode(const char* ssid, const char* bssid, int8_t rawRssi, int8_t smoothedRssi, const char* qualityStr) {
    if (!isReady) return;
    display.clearDisplay();

    // Check overlay
    if (millis() < overlayExpireTime) {
        display.drawRoundRect(4, 10, 120, 44, 4, SSD1306_WHITE);
        display.setCursor(14, 26);
        display.setTextSize(1);
        display.println(overlayMessage);
        display.display();
        return;
    }

    // Header bar
    display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    display.setCursor(2, 2);
    display.setTextSize(1);
    display.print("HUNT MODE");

    display.setCursor(80, 2);
    display.printf("%s", qualityStr);

    display.setTextColor(SSD1306_WHITE);

    // Target SSID
    display.setCursor(2, 15);
    char trunc[18];
    strncpy(trunc, (ssid ? ssid : "Unknown"), 17);
    trunc[17] = '\0';
    display.print(trunc);

    // Large RSSI Number
    display.setCursor(2, 26);
    display.setTextSize(2);
    display.printf("%d", smoothedRssi);
    display.setTextSize(1);
    display.setCursor(44, 30);
    display.print("dBm");

    // Live raw badge
    display.setCursor(44, 40);
    display.printf("Raw:%d", rawRssi);

    // 5-segment graphic bar
    drawSignalBar(84, 25, 40, 22, smoothedRssi);

    // Footer cue
    display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
    display.setCursor(2, 55);
    display.print("[B] Save Spot");

    display.display();
}

void DisplayManager::renderSurveyList(int16_t index, int16_t total, const char* label, const char* ssid, int8_t rssi, uint32_t timestamp) {
    if (!isReady) return;
    display.clearDisplay();

    // Check overlay
    if (millis() < overlayExpireTime) {
        display.drawRoundRect(4, 10, 120, 44, 4, SSD1306_WHITE);
        display.setCursor(14, 26);
        display.setTextSize(1);
        display.println(overlayMessage);
        display.display();
        return;
    }

    // Header bar
    display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    display.setCursor(2, 2);
    display.setTextSize(1);
    if (total > 0) {
        display.printf("SURVEY [%d/%d]", index + 1, total);
    } else {
        display.print("SURVEY (Empty)");
    }

    display.setTextColor(SSD1306_WHITE);

    if (total == 0) {
        display.setCursor(10, 26);
        display.print("No spots saved yet.");
        display.setCursor(10, 38);
        display.print("Use Hunt -> [B]");
    } else {
        // Spot Label
        display.setCursor(2, 16);
        display.setTextSize(1);
        display.printf("Spot: %s", (label ? label : ""));

        // SSID
        display.setCursor(2, 28);
        char trunc[18];
        strncpy(trunc, (ssid ? ssid : "Unknown"), 17);
        trunc[17] = '\0';
        display.printf("Net: %s", trunc);

        // RSSI & Signal bar
        display.setCursor(2, 40);
        display.printf("RSSI: %d dBm", rssi);
        drawSignalBar(92, 38, 32, 11, rssi);

        // Footer cue
        display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
        display.setCursor(2, 55);
        display.print("[A]Next [B]Graph");
    }

    display.display();
}

void DisplayManager::renderSurveyChart(int16_t count) {
    if (!isReady) return;
    display.clearDisplay();

    // Header bar
    display.fillRect(0, 0, 128, 12, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    display.setCursor(2, 2);
    display.setTextSize(1);
    display.printf("SURVEY CHART (%d)", count);

    display.setTextColor(SSD1306_WHITE);

    if (count == 0) {
        display.setCursor(10, 30);
        display.print("No data to graph");
    } else {
        // Render up to 10 most recent readings as vertical columns
        int16_t displayCount = (count > 10) ? 10 : count;
        int16_t startIdx = (count > 10) ? (count - 10) : 0;

        int16_t chartBaseY = 50;
        int16_t maxBarHeight = 34;
        int16_t colWidth = (120 / displayCount) - 2;
        if (colWidth < 3) colWidth = 3;

        // Baseline
        display.drawLine(4, chartBaseY, 124, chartBaseY, SSD1306_WHITE);

        for (int16_t i = 0; i < displayCount; i++) {
            const SavedReading* r = storage.getReading(startIdx + i);
            if (!r) continue;

            int8_t clampedRSSI = r->rssi;
            if (clampedRSSI < -95) clampedRSSI = -95;
            if (clampedRSSI > -30) clampedRSSI = -30;

            int16_t barH = map(clampedRSSI, -95, -30, 2, maxBarHeight);
            int16_t barX = 6 + i * (colWidth + 2);
            int16_t barY = chartBaseY - barH;

            display.fillRect(barX, barY, colWidth, barH, SSD1306_WHITE);
        }

        // Footer cue
        display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
        display.setCursor(2, 55);
        display.print("[B] List View");
    }

    display.display();
}

void DisplayManager::renderStorageFull() {
    if (!isReady) return;
    display.clearDisplay();
    display.drawRoundRect(4, 8, 120, 48, 4, SSD1306_WHITE);
    display.setCursor(20, 20);
    display.setTextSize(1);
    display.print("STORAGE FULL!");
    display.setCursor(12, 34);
    display.print("Cap of 100 reached");
    display.display();
}
