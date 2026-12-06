#ifndef MAPSTORAGE_H
#define MAPSTORAGE_H

#pragma once

#include <Arduino.h>
#include <Preferences.h>

#define MAX_SAVED_READINGS  100
#define PRESET_LABEL_COUNT  8
#define STORAGE_NAMESPACE   "wifimap"

struct SavedReading {
    char label[24];
    char ssid[33];
    char bssid[18];
    int8_t rssi;
    uint32_t timestamp;
};

class StorageManager {
private:
    Preferences prefs;
    SavedReading readings[MAX_SAVED_READINGS];
    uint16_t count;
    uint16_t nextPresetIndex;

    static const char* presetLabels[PRESET_LABEL_COUNT];

public:
    StorageManager();
    void begin();
    
    bool isFull() const;
    uint16_t getCount() const;
    const SavedReading* getReading(uint16_t index) const;
    
    void getNextLabel(char* buffer, size_t maxLen);
    bool saveReading(const char* ssid, const char* bssid, int8_t rssi);
    void clearAll();
    
    void commitToNVS();
    void loadFromNVS();
};

extern StorageManager storage;

#endif // MAPSTORAGE_H
