#include "mapstorage.h"

const char* StorageManager::presetLabels[PRESET_LABEL_COUNT] = {
    "Room 1",
    "Room 2",
    "Room 3",
    "Corridor",
    "Lab",
    "Canteen",
    "Library",
    "Hostel Gate"
};

StorageManager storage;

StorageManager::StorageManager() : count(0), nextPresetIndex(0) {
    memset(readings, 0, sizeof(readings));
}

void StorageManager::begin() {
    loadFromNVS();
}

bool StorageManager::isFull() const {
    return count >= MAX_SAVED_READINGS;
}

uint16_t StorageManager::getCount() const {
    return count;
}

const SavedReading* StorageManager::getReading(uint16_t index) const {
    if (index >= count) return nullptr;
    return &readings[index];
}

void StorageManager::getNextLabel(char* buffer, size_t maxLen) {
    if (nextPresetIndex < PRESET_LABEL_COUNT) {
        snprintf(buffer, maxLen, "%s", presetLabels[nextPresetIndex]);
    } else {
        snprintf(buffer, maxLen, "Spot %u", (unsigned int)(nextPresetIndex + 1));
    }
}

bool StorageManager::saveReading(const char* ssid, const char* bssid, int8_t rssi) {
    if (isFull()) {
        Serial.println("[STORAGE] Error: Storage is full! Cannot save reading.");
        return false;
    }

    SavedReading& r = readings[count];
    getNextLabel(r.label, sizeof(r.label));
    
    if (ssid) {
        strncpy(r.ssid, ssid, sizeof(r.ssid) - 1);
        r.ssid[sizeof(r.ssid) - 1] = '\0';
    } else {
        strcpy(r.ssid, "Unknown");
    }

    if (bssid) {
        strncpy(r.bssid, bssid, sizeof(r.bssid) - 1);
        r.bssid[sizeof(r.bssid) - 1] = '\0';
    } else {
        strcpy(r.bssid, "--:--:--:--:--:--");
    }

    r.rssi = rssi;
    r.timestamp = millis();

    Serial.printf("[STORAGE] Saved: Label='%s', SSID='%s', BSSID='%s', RSSI=%d dBm, Time=%u ms\n",
                  r.label, r.ssid, r.bssid, r.rssi, r.timestamp);

    count++;
    nextPresetIndex++;

    commitToNVS();
    return true;
}

void StorageManager::clearAll() {
    count = 0;
    nextPresetIndex = 0;
    memset(readings, 0, sizeof(readings));

    if (prefs.begin(STORAGE_NAMESPACE, false)) {
        prefs.clear();
        prefs.end();
        Serial.println("[STORAGE] All readings cleared from NVS.");
    } else {
        Serial.println("[STORAGE] Failed to open Preferences to clear.");
    }
}

void StorageManager::commitToNVS() {
    if (!prefs.begin(STORAGE_NAMESPACE, false)) {
        Serial.println("[STORAGE] Failed to open Preferences for writing.");
        return;
    }

    prefs.putUInt("count", count);
    prefs.putUInt("presetIdx", nextPresetIndex);
    if (count > 0) {
        prefs.putBytes("data", readings, count * sizeof(SavedReading));
    }
    prefs.end();
    Serial.printf("[STORAGE] Committed %u reading(s) to NVS.\n", count);
}

void StorageManager::loadFromNVS() {
    if (!prefs.begin(STORAGE_NAMESPACE, true)) {
        Serial.println("[STORAGE] No existing NVS namespace found (clean start).");
        count = 0;
        nextPresetIndex = 0;
        return;
    }

    count = prefs.getUInt("count", 0);
    nextPresetIndex = prefs.getUInt("presetIdx", 0);

    if (count > MAX_SAVED_READINGS) {
        count = MAX_SAVED_READINGS;
    }

    if (count > 0) {
        size_t expectedBytes = count * sizeof(SavedReading);
        size_t readBytes = prefs.getBytes("data", readings, expectedBytes);
        if (readBytes != expectedBytes) {
            Serial.printf("[STORAGE] Warning: expected %u bytes but read %u bytes from NVS.\n",
                          expectedBytes, readBytes);
        }
    }
    prefs.end();
    Serial.printf("[STORAGE] Loaded %u saved reading(s) from NVS.\n", count);
}
