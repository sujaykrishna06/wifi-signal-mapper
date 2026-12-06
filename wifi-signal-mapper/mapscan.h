#ifndef MAPSCAN_H
#define MAPSCAN_H

#pragma once

#include <Arduino.h>
#include <WiFi.h>

#define MAX_SCANNED_NETWORKS 30
#define SCAN_INTERVAL_MS     3000
#define HUNT_SCAN_INTERVAL_MS 800
#define RSSI_SMOOTH_WINDOW   8

// RSSI Quality Thresholds
#define RSSI_EXCELLENT_THRESHOLD  -50  // >= -50 dBm: Excellent
#define RSSI_GOOD_THRESHOLD       -65  // -50 to -65 dBm: Good
#define RSSI_WEAK_THRESHOLD       -80  // -65 to -80 dBm: Weak
#define RSSI_DEAD_THRESHOLD       -90  // < -80 dBm: Dead/Unusable

enum SignalQuality {
    QUALITY_DEAD = 0,
    QUALITY_WEAK,
    QUALITY_GOOD,
    QUALITY_EXCELLENT
};

struct ScannedNetwork {
    char ssid[33];
    char bssid[18];
    int8_t rssi;
    uint8_t channel;
    wifi_auth_mode_t authMode;
};

class WiFiScanManager {
private:
    ScannedNetwork networks[MAX_SCANNED_NETWORKS];
    int16_t networkCount;
    int16_t selectedIndex;
    bool scanInProgress;
    unsigned long lastScanStartTime;

    // Hunt mode state
    bool huntLocked;
    char huntSSID[33];
    char huntBSSID[18];
    uint8_t huntChannel;
    int8_t rawRSSI;
    int8_t smoothedRSSI;
    int8_t rssiHistory[RSSI_SMOOTH_WINDOW];
    uint8_t rssiHistoryCount;
    uint8_t rssiHistoryIndex;
    unsigned long lastHuntFoundTime;

    void updateSmoothing(int8_t newRSSI);

public:
    WiFiScanManager();
    void begin();
    
    // Scan mode
    void updateScanLoop();
    void startScan();
    int16_t getNetworkCount() const;
    int16_t getSelectedIndex() const;
    void selectNext();
    void selectPrevious();
    const ScannedNetwork* getSelectedNetwork() const;
    const ScannedNetwork* getNetwork(int16_t index) const;

    // Hunt mode
    void lockNetwork(const ScannedNetwork* net);
    void updateHuntLoop();
    bool isHuntLocked() const;
    const char* getHuntSSID() const;
    const char* getHuntBSSID() const;
    int8_t getRawRSSI() const;
    int8_t getSmoothedRSSI() const;
    SignalQuality getSignalQuality() const;
    const char* getSignalQualityStr() const;
    uint8_t getPWMValue() const; // 0 to 255 based on RSSI (-90 dBm to -30 dBm)
};

extern WiFiScanManager wifiScanner;

#endif // MAPSCAN_H
