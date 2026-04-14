#include "ota_mdns.h"
#include <Arduino.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <WiFi.h>

#ifndef OTA_HOSTNAME
#define OTA_HOSTNAME "becktools-esp32"
#endif

#ifndef OTA_PASSWORD
#define OTA_PASSWORD "esp32ota"
#endif

void setupMdnsOTA()
{
    // --- mDNS ---
    if (!MDNS.begin(OTA_HOSTNAME))
    {
        Serial.println("[mDNS] Failed to start");
    }
    else
    {
        MDNS.addService("http", "tcp", 80);
        Serial.printf("[mDNS] Hostname: %s.local  IP: %s\n",
                      OTA_HOSTNAME, WiFi.localIP().toString().c_str());
    }

    // --- OTA ---
    ArduinoOTA.setHostname(OTA_HOSTNAME);
    ArduinoOTA.setPassword(OTA_PASSWORD);

    ArduinoOTA.onStart([]()
                       {
        String type = (ArduinoOTA.getCommand() == U_FLASH) ? "firmware" : "filesystem";
        Serial.printf("[OTA] Start updating %s\n", type.c_str()); });
    ArduinoOTA.onEnd([]()
                     { Serial.println("\n[OTA] Done"); });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                          { Serial.printf("[OTA] %u%%\r", (progress * 100) / total); });
    ArduinoOTA.onError([](ota_error_t error)
                       {
        const char* msg = "Unknown";
        switch (error) {
            case OTA_AUTH_ERROR:    msg = "Auth Failed";    break;
            case OTA_BEGIN_ERROR:   msg = "Begin Failed";   break;
            case OTA_CONNECT_ERROR: msg = "Connect Failed"; break;
            case OTA_RECEIVE_ERROR: msg = "Receive Failed"; break;
            case OTA_END_ERROR:     msg = "End Failed";     break;
        }
        Serial.printf("[OTA] Error[%u]: %s\n", error, msg); });

    ArduinoOTA.begin();
    Serial.println("[OTA] Ready — use password: " OTA_PASSWORD);
}

void handleOTA()
{
    ArduinoOTA.handle();
}
