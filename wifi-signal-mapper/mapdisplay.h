#ifndef MAPDISPLAY_H
#define MAPDISPLAY_H

#pragma once

#include <Arduino.h>
#include <Wire.h>
// Set to 1 for 1.3" I2C OLED (SH1106 controller - marked "1-13")
// Set to 0 for 0.96" I2C OLED (SSD1306 controller)
#define USE_SH1106 1

#if USE_SH1106
  #include <Adafruit_SH110X.h>
  #define OLED_DISPLAY_CLASS Adafruit_SH1106G
  #define OLED_COLOR_WHITE   SH110X_WHITE
  #define OLED_COLOR_BLACK   SH110X_BLACK
  #define OLED_COLOR_INVERSE SH110X_INVERSE
  #ifndef SSD1306_WHITE
    #define SSD1306_WHITE    SH110X_WHITE
    #define SSD1306_BLACK    SH110X_BLACK
    #define SSD1306_INVERSE  SH110X_INVERSE
  #endif
#else
  #include <Adafruit_SSD1306.h>
  #define OLED_DISPLAY_CLASS Adafruit_SSD1306
  #define OLED_COLOR_WHITE   SSD1306_WHITE
  #define OLED_COLOR_BLACK   SSD1306_BLACK
  #define OLED_COLOR_INVERSE SSD1306_INVERSE
#endif

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define DEFAULT_I2C_ADDR 0x3C

#define OLED_SDA_PIN  21
#define OLED_SCL_PIN  22

enum AppMode {
    MODE_SCAN = 0,
    MODE_HUNT,
    MODE_SURVEY
};

enum SurveyViewMode {
    SURVEY_VIEW_LIST = 0,
    SURVEY_VIEW_CHART
};

class DisplayManager {
private:
    OLED_DISPLAY_CLASS display;
    uint8_t i2cAddress;
    bool isReady;

    // Ephemeral overlay messages
    char overlayMessage[32];
    unsigned long overlayExpireTime;

public:
    DisplayManager();
    bool begin();
    void showSplash();
    void showOverlay(const char* msg, unsigned long durationMs = 1500);

    void renderScanMode(int16_t index, int16_t total, const char* ssid, int8_t rssi, uint8_t channel, bool isScanning);
    void renderHuntMode(const char* ssid, const char* bssid, int8_t rawRssi, int8_t smoothedRssi, const char* qualityStr);
    void renderSurveyList(int16_t index, int16_t total, const char* label, const char* ssid, int8_t rssi, uint32_t timestamp);
    void renderSurveyChart(int16_t count);
    void renderStorageFull();

    void drawSignalBar(int16_t x, int16_t y, int16_t width, int16_t height, int8_t rssi);
};

extern DisplayManager oledDisplay;

#endif // MAPDISPLAY_H
