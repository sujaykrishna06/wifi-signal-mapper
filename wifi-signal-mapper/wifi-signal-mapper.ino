/*
 * WiFi Signal Mapper — ESP32 Firmware
 * Features:
 *  - 3 Modes: Scan, Hunt, Survey
 *  - SSD1306 128x64 OLED display
 *  - Debounced button engine (Short / Long press)
 *  - Non-blocking LED PWM & blink controller
 *  - Flash (NVS Preferences) persistence
 *  - Embedded SoftAP WebServer with live visual charts & CSV export
 */

#include <Arduino.h>
#include <WiFi.h>
#include <esp_arduino_version.h>

#include "mapbuttons.h"
#include "mapstorage.h"
#include "mapscan.h"
#include "mapdisplay.h"
#include "mapserver.h"

// Hardware Pin Configuration
#define PIN_LED_PWM       13
#define LEDC_PWM_CHANNEL  0
#define LEDC_PWM_FREQ     5000
#define LEDC_PWM_RES      8   // 8-bit resolution (0-255)

// Timing & Constants
#define HEAP_LOG_INTERVAL_MS 30000
#define UI_REFRESH_INTERVAL_MS 100

// State variables
AppMode currentMode = MODE_SCAN;
SurveyViewMode surveyView = SURVEY_VIEW_LIST;
int16_t surveyIndex = 0;

ButtonManager buttons;
unsigned long lastHeapLogTime = 0;
unsigned long lastUIRefreshTime = 0;

// LED Blink Controller (Non-blocking)
enum LedState {
    LED_MODE_PWM = 0,
    LED_BLINK_SAVE,
    LED_BLINK_CLEAR
};

struct LedController {
    LedState state;
    unsigned long timerStart;
    uint8_t blinkCount;
    bool isLedOn;

    void begin() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
        ledcAttach(PIN_LED_PWM, LEDC_PWM_FREQ, LEDC_PWM_RES);
#else
        ledcSetup(LEDC_PWM_CHANNEL, LEDC_PWM_FREQ, LEDC_PWM_RES);
        ledcAttachPin(PIN_LED_PWM, LEDC_PWM_CHANNEL);
#endif
        state = LED_MODE_PWM;
        timerStart = 0;
        blinkCount = 0;
        isLedOn = false;
        setPWM(0);
    }

    void setPWM(uint8_t val) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
        ledcWrite(PIN_LED_PWM, val);
#else
        ledcWrite(LEDC_PWM_CHANNEL, val);
#endif
    }

    void triggerSaveBlink() {
        state = LED_BLINK_SAVE;
        timerStart = millis();
        setPWM(255);
        isLedOn = true;
    }

    void triggerClearBlink() {
        state = LED_BLINK_CLEAR;
        timerStart = millis();
        blinkCount = 0;
        setPWM(255);
        isLedOn = true;
    }

    void update(uint8_t liveHuntPWM) {
        unsigned long now = millis();

        if (state == LED_BLINK_SAVE) {
            // 1 pulse of 200ms ON
            if (now - timerStart >= 200) {
                state = LED_MODE_PWM;
                setPWM(0);
            }
        } else if (state == LED_BLINK_CLEAR) {
            // 3 fast blinks: 100ms ON, 100ms OFF
            unsigned long elapsed = now - timerStart;
            if (elapsed >= 100) {
                timerStart = now;
                isLedOn = !isLedOn;
                setPWM(isLedOn ? 255 : 0);
                if (!isLedOn) {
                    blinkCount++;
                    if (blinkCount >= 3) {
                        state = LED_MODE_PWM;
                        setPWM(0);
                    }
                }
            }
        } else {
            // Normal operation
            if (currentMode == MODE_HUNT) {
                setPWM(liveHuntPWM);
            } else {
                setPWM(0);
            }
        }
    }
} ledCtrl;

// Mode transition helper
void setMode(AppMode newMode) {
    currentMode = newMode;
    switch (currentMode) {
        case MODE_SCAN:
            Serial.println("[MODE] Switched to SCAN mode");
            oledDisplay.showOverlay("Mode: SCAN", 800);
            wifiScanner.startScan();
            break;
        case MODE_HUNT:
            Serial.println("[MODE] Switched to HUNT mode");
            oledDisplay.showOverlay("Mode: HUNT", 800);
            break;
        case MODE_SURVEY:
            Serial.println("[MODE] Switched to SURVEY mode");
            oledDisplay.showOverlay("Mode: SURVEY", 800);
            surveyIndex = 0;
            break;
    }
}

void handleButtonEvents() {
    ButtonEvent evt = buttons.checkEvents();
    if (evt == BTN_EVENT_NONE) return;

    switch (evt) {
        case BTN_A_SHORT:
            Serial.println("[BTN] Button A Short Press");
            if (currentMode == MODE_SCAN) {
                wifiScanner.selectNext();
            } else if (currentMode == MODE_SURVEY) {
                uint16_t total = storage.getCount();
                if (total > 0) {
                    surveyIndex = (surveyIndex + 1) % total;
                }
            }
            break;

        case BTN_A_LONG:
            Serial.println("[BTN] Button A Long Press -> Cycle Mode");
            if (currentMode == MODE_SCAN) {
                setMode(MODE_HUNT);
            } else if (currentMode == MODE_HUNT) {
                setMode(MODE_SURVEY);
            } else {
                setMode(MODE_SCAN);
            }
            break;

        case BTN_B_SHORT:
            Serial.println("[BTN] Button B Short Press");
            if (currentMode == MODE_SCAN) {
                const ScannedNetwork* selectedNet = wifiScanner.getSelectedNetwork();
                if (selectedNet) {
                    wifiScanner.lockNetwork(selectedNet);
                    setMode(MODE_HUNT);
                } else {
                    Serial.println("[SCAN] No network selected to hunt!");
                }
            } else if (currentMode == MODE_HUNT) {
                if (storage.isFull()) {
                    Serial.println("[HUNT] Storage full! Cannot save.");
                    oledDisplay.showOverlay("Storage Full!", 2000);
                } else {
                    bool saved = storage.saveReading(
                        wifiScanner.getHuntSSID(),
                        wifiScanner.getHuntBSSID(),
                        wifiScanner.getSmoothedRSSI()
                    );
                    if (saved) {
                        ledCtrl.triggerSaveBlink();
                        char saveMsg[32];
                        char nextLbl[24];
                        storage.getNextLabel(nextLbl, sizeof(nextLbl));
                        snprintf(saveMsg, sizeof(saveMsg), "Saved! Next:%s", nextLbl);
                        oledDisplay.showOverlay("Saved Reading!", 1200);
                    }
                }
            } else if (currentMode == MODE_SURVEY) {
                // Toggle list vs chart view
                surveyView = (surveyView == SURVEY_VIEW_LIST) ? SURVEY_VIEW_CHART : SURVEY_VIEW_LIST;
                Serial.printf("[SURVEY] View toggled to: %s\n", (surveyView == SURVEY_VIEW_LIST ? "LIST" : "CHART"));
            }
            break;

        case BTN_B_LONG:
            Serial.println("[BTN] Button B Long Press -> CLEAR ALL DATA");
            storage.clearAll();
            surveyIndex = 0;
            ledCtrl.triggerClearBlink();
            oledDisplay.showOverlay("Storage Cleared!", 2000);
            break;
    }
}

void renderCurrentUI() {
    switch (currentMode) {
        case MODE_SCAN: {
            int16_t total = wifiScanner.getNetworkCount();
            int16_t idx = wifiScanner.getSelectedIndex();
            const ScannedNetwork* net = wifiScanner.getSelectedNetwork();
            oledDisplay.renderScanMode(
                idx,
                total,
                (net ? net->ssid : ""),
                (net ? net->rssi : 0),
                (net ? net->channel : 0),
                false
            );
            break;
        }

        case MODE_HUNT: {
            oledDisplay.renderHuntMode(
                wifiScanner.getHuntSSID(),
                wifiScanner.getHuntBSSID(),
                wifiScanner.getRawRSSI(),
                wifiScanner.getSmoothedRSSI(),
                wifiScanner.getSignalQualityStr()
            );
            break;
        }

        case MODE_SURVEY: {
            uint16_t total = storage.getCount();
            if (surveyView == SURVEY_VIEW_LIST) {
                const SavedReading* r = storage.getReading(surveyIndex);
                oledDisplay.renderSurveyList(
                    surveyIndex,
                    total,
                    (r ? r->label : ""),
                    (r ? r->ssid : ""),
                    (r ? r->rssi : 0),
                    (r ? r->timestamp : 0)
                );
            } else {
                oledDisplay.renderSurveyChart(total);
            }
            break;
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);

    Serial.println("\n==========================================");
    Serial.println("   WiFi Signal Mapper ESP32 Initializing  ");
    Serial.println("==========================================");

    // 1. Initialize hardware subsystems
    buttons.begin();
    ledCtrl.begin();

    // 2. Initialize OLED
    if (!oledDisplay.begin()) {
        Serial.println("[SETUP] OLED init failed. Please check wiring (SDA=21, SCL=22) & I2C address.");
    }
    oledDisplay.showSplash();

    // 3. Initialize Flash Storage
    storage.begin();

    // 4. Initialize WiFi Scanner & SoftAP WebServer
    wifiScanner.begin();
    webServerMgr.begin();

    Serial.println("[SETUP] System ready! Defaulting to SCAN mode.");
    delay(1000);
}

// Non-blocking Serial command handler for Web Serial dashboard sync
void handleSerialCommands() {
    static char cmdBuf[32];
    static uint8_t cmdLen = 0;

    while (Serial.available() > 0) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            if (cmdLen > 0) {
                cmdBuf[cmdLen] = '\0';
                if (strcmp(cmdBuf, "DUMP_JSON") == 0) {
                    Serial.print("READINGS_JSON:");
                    Serial.println(webServerMgr.serializeReadingsJson());
                } else if (strcmp(cmdBuf, "CLEAR_DATA") == 0) {
                    storage.clearAll();
                    surveyIndex = 0;
                    ledCtrl.triggerClearBlink();
                    Serial.println("CLEARED_OK");
                }
                cmdLen = 0;
            }
        } else if (cmdLen < sizeof(cmdBuf) - 1) {
            cmdBuf[cmdLen++] = c;
        }
    }
}

void loop() {
    // Non-blocking button & serial command handling
    handleButtonEvents();
    handleSerialCommands();

    // Background mode task updates
    if (currentMode == MODE_SCAN) {
        wifiScanner.updateScanLoop();
    } else if (currentMode == MODE_HUNT) {
        wifiScanner.updateHuntLoop();
    }

    // Update WebServer clients
    webServerMgr.update();

    // Update LED state & PWM
    ledCtrl.update(wifiScanner.getPWMValue());

    // Non-blocking OLED screen refresh (~10 FPS is smooth and responsive)
    if (millis() - lastUIRefreshTime >= UI_REFRESH_INTERVAL_MS) {
        lastUIRefreshTime = millis();
        renderCurrentUI();
    }

    // Periodic Heap & Health Monitoring (every 30s)
    if (millis() - lastHeapLogTime >= HEAP_LOG_INTERVAL_MS) {
        lastHeapLogTime = millis();
        Serial.printf("[SYSTEM] Free Heap: %u bytes | Mode: %d | Saved Spots: %u\n",
                      ESP.getFreeHeap(), currentMode, storage.getCount());
    }
}
