#ifndef MAPSERVER_H
#define MAPSERVER_H

#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <ArduinoJson.h>

#define SOFTAP_SSID "WiFiMapper-Setup"

class WebServerManager {
private:
    WebServer server;

    void handleRoot();
    void handleApiReadings();
    void handleApiClear();
    void handleApiStatus();
    void handleNotFound();

public:
    WebServerManager();
    void begin();
    void update();
    String serializeReadingsJson();
};

extern WebServerManager webServerMgr;

#endif // MAPSERVER_H
