#include "mapscan.h"

WiFiScanManager wifiScanner;

WiFiScanManager::WiFiScanManager()
    : networkCount(0),
      selectedIndex(0),
      scanInProgress(false),
      lastScanStartTime(0),
      huntLocked(false),
      huntChannel(1),
      rawRSSI(-95),
      smoothedRSSI(-95),
      rssiHistoryCount(0),
      rssiHistoryIndex(0),
      lastHuntFoundTime(0) {
    memset(networks, 0, sizeof(networks));
    memset(huntSSID, 0, sizeof(huntSSID));
    memset(huntBSSID, 0, sizeof(huntBSSID));
    memset(rssiHistory, -95, sizeof(rssiHistory));
}

void WiFiScanManager::begin() {
    startScan();
}

void WiFiScanManager::startScan() {
    if (scanInProgress) return;

    scanInProgress = true;
    lastScanStartTime = millis();
    // Async scan
    WiFi.scanNetworks(true, false);
}

void WiFiScanManager::updateScanLoop() {
    int16_t scanResult = WiFi.scanComplete();

    if (scanResult >= 0) {
        // Scan completed
        networkCount = (scanResult > MAX_SCANNED_NETWORKS) ? MAX_SCANNED_NETWORKS : scanResult;

        for (int i = 0; i < networkCount; i++) {
            strncpy(networks[i].ssid, WiFi.SSID(i).c_str(), sizeof(networks[i].ssid) - 1);
            networks[i].ssid[sizeof(networks[i].ssid) - 1] = '\0';

            strncpy(networks[i].bssid, WiFi.BSSIDstr(i).c_str(), sizeof(networks[i].bssid) - 1);
            networks[i].bssid[sizeof(networks[i].bssid) - 1] = '\0';

            networks[i].rssi = WiFi.RSSI(i);
            networks[i].channel = WiFi.channel(i);
            networks[i].authMode = WiFi.encryptionType(i);
        }

        // Sort descending by RSSI
        for (int i = 0; i < networkCount - 1; i++) {
            for (int j = 0; j < networkCount - i - 1; j++) {
                if (networks[j].rssi < networks[j + 1].rssi) {
                    ScannedNetwork temp = networks[j];
                    networks[j] = networks[j + 1];
                    networks[j + 1] = temp;
                }
            }
        }

        if (selectedIndex >= networkCount) {
            selectedIndex = (networkCount > 0) ? 0 : 0;
        }

        WiFi.scanDelete();
        scanInProgress = false;
        Serial.printf("[SCAN] Found %d networks. Top: %s (%d dBm)\n",
                      networkCount, (networkCount > 0 ? networks[0].ssid : "None"),
                      (networkCount > 0 ? networks[0].rssi : 0));
    } else if (scanResult == WIFI_SCAN_FAILED) {
        scanInProgress = false;
        WiFi.scanDelete();
    }

    // Trigger next periodic scan if not running
    if (!scanInProgress && (millis() - lastScanStartTime >= SCAN_INTERVAL_MS)) {
        startScan();
    }
}

int16_t WiFiScanManager::getNetworkCount() const {
    return networkCount;
}

int16_t WiFiScanManager::getSelectedIndex() const {
    return selectedIndex;
}

void WiFiScanManager::selectNext() {
    if (networkCount > 0) {
        selectedIndex = (selectedIndex + 1) % networkCount;
        Serial.printf("[SCAN] Selected [%d/%d]: %s (%d dBm)\n",
                      selectedIndex + 1, networkCount, networks[selectedIndex].ssid, networks[selectedIndex].rssi);
    }
}

void WiFiScanManager::selectPrevious() {
    if (networkCount > 0) {
        selectedIndex = (selectedIndex - 1 + networkCount) % networkCount;
    }
}

const ScannedNetwork* WiFiScanManager::getSelectedNetwork() const {
    if (networkCount <= 0 || selectedIndex < 0 || selectedIndex >= networkCount) {
        return nullptr;
    }
    return &networks[selectedIndex];
}

const ScannedNetwork* WiFiScanManager::getNetwork(int16_t index) const {
    if (index < 0 || index >= networkCount) return nullptr;
    return &networks[index];
}

void WiFiScanManager::lockNetwork(const ScannedNetwork* net) {
    if (!net) return;

    huntLocked = true;
    strncpy(huntSSID, net->ssid, sizeof(huntSSID) - 1);
    huntSSID[sizeof(huntSSID) - 1] = '\0';

    strncpy(huntBSSID, net->bssid, sizeof(huntBSSID) - 1);
    huntBSSID[sizeof(huntBSSID) - 1] = '\0';

    huntChannel = net->channel;
    rawRSSI = net->rssi;
    smoothedRSSI = net->rssi;

    // Reset smoothing buffer
    for (int i = 0; i < RSSI_SMOOTH_WINDOW; i++) {
        rssiHistory[i] = net->rssi;
    }
    rssiHistoryCount = RSSI_SMOOTH_WINDOW;
    rssiHistoryIndex = 0;
    lastHuntFoundTime = millis();

    Serial.printf("[HUNT] Locked onto BSSID: %s (SSID: %s, Ch: %d, Initial RSSI: %d dBm)\n",
                  huntBSSID, huntSSID, huntChannel, rawRSSI);
}

void WiFiScanManager::updateSmoothing(int8_t newRSSI) {
    rawRSSI = newRSSI;
    rssiHistory[rssiHistoryIndex] = newRSSI;
    rssiHistoryIndex = (rssiHistoryIndex + 1) % RSSI_SMOOTH_WINDOW;
    if (rssiHistoryCount < RSSI_SMOOTH_WINDOW) {
        rssiHistoryCount++;
    }

    int32_t sum = 0;
    for (uint8_t i = 0; i < rssiHistoryCount; i++) {
        sum += rssiHistory[i];
    }
    smoothedRSSI = (int8_t)(sum / rssiHistoryCount);
}

void WiFiScanManager::updateHuntLoop() {
    if (!huntLocked) return;

    int16_t scanResult = WiFi.scanComplete();

    if (scanResult >= 0) {
        bool found = false;
        for (int i = 0; i < scanResult; i++) {
            String bssidStr = WiFi.BSSIDstr(i);
            if (bssidStr.equalsIgnoreCase(huntBSSID)) {
                int8_t readRSSI = WiFi.RSSI(i);
                huntChannel = WiFi.channel(i);
                updateSmoothing(readRSSI);
                lastHuntFoundTime = millis();
                found = true;
                break;
            }
        }

        if (!found) {
            // If target network was not seen in this sweep
            if (millis() - lastHuntFoundTime > 4000) {
                // Gradually decay smoothed RSSI towards weak/dead
                updateSmoothing(-95);
            }
        }

        WiFi.scanDelete();
        scanInProgress = false;
    } else if (scanResult == WIFI_SCAN_FAILED) {
        scanInProgress = false;
        WiFi.scanDelete();
    }

    // Trigger fast targeted channel scan if possible, or general async scan
    if (!scanInProgress && (millis() - lastScanStartTime >= HUNT_SCAN_INTERVAL_MS)) {
        scanInProgress = true;
        lastScanStartTime = millis();
        // Fast targeted scan on specific channel
        WiFi.scanNetworks(true, false, false, 150, huntChannel);
    }
}

bool WiFiScanManager::isHuntLocked() const {
    return huntLocked;
}

const char* WiFiScanManager::getHuntSSID() const {
    return huntSSID;
}

const char* WiFiScanManager::getHuntBSSID() const {
    return huntBSSID;
}

int8_t WiFiScanManager::getRawRSSI() const {
    return rawRSSI;
}

int8_t WiFiScanManager::getSmoothedRSSI() const {
    return smoothedRSSI;
}

SignalQuality WiFiScanManager::getSignalQuality() const {
    if (smoothedRSSI >= RSSI_EXCELLENT_THRESHOLD) return QUALITY_EXCELLENT;
    if (smoothedRSSI >= RSSI_GOOD_THRESHOLD) return QUALITY_GOOD;
    if (smoothedRSSI >= RSSI_WEAK_THRESHOLD) return QUALITY_WEAK;
    return QUALITY_DEAD;
}

const char* WiFiScanManager::getSignalQualityStr() const {
    switch (getSignalQuality()) {
        case QUALITY_EXCELLENT: return "Excellent";
        case QUALITY_GOOD:      return "Good";
        case QUALITY_WEAK:      return "Weak";
        default:                return "Dead";
    }
}

uint8_t WiFiScanManager::getPWMValue() const {
    // Map RSSI [-90, -30] -> [0, 255]
    if (smoothedRSSI <= -90) return 0;
    if (smoothedRSSI >= -30) return 255;
    
    // Linear interpolation
    int32_t val = ((int32_t)(smoothedRSSI + 90) * 255) / 60;
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    return (uint8_t)val;
}
