#ifndef OTA_MDNS_H
#define OTA_MDNS_H

// Initialise mDNS (hostname: esp32.local) and ArduinoOTA.
// Call once after a successful STA WiFi connection.
// OTA password is defined by OTA_PASSWORD (default: "esp32ota").
void setupMdnsOTA();

// Must be called every loop iteration so ArduinoOTA can handle incoming updates.
void handleOTA();

#endif // OTA_MDNS_H
