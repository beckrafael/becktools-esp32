#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>

class WiFiConfig {
public:
    static const char* CONFIG_FILE;
    static const int CONNECT_TIMEOUT_MS;
    
    struct Credentials {
        String ssid;
        String password;
        bool isValid;
    };
    
    // Initialize filesystem
    static bool initFS();
    
    // Load credentials from flash
    static Credentials loadCredentials();
    
    // Save credentials to flash
    static bool saveCredentials(const String& ssid, const String& password);
    
    // Clear credentials
    static bool clearCredentials();
    
    // Check if credentials exist
    static bool hasCredentials();
    
    // Try to connect in STA mode with saved credentials
    // Returns true if connected within timeout, false otherwise
    static bool connectToWiFi();

    // Try to connect using the provided credentials.
    // When keepAP is true, AP remains active during provisioning feedback.
    static bool connectToWiFi(const String& ssid, const String& password, bool keepAP = false);
    
    // Start AP mode for provisioning
    static void startAPMode(const char* apSsid = "BeckTools_ESP32", const char* apPassword = "1234567890");
    
    // Get current WiFi status
    static String getStatus();

private:
    static bool _eventHandlerRegistered;
    static void setupEventHandler();
    static void onWiFiEvent(arduino_event_t* event);
    static bool loadConfigFile(Credentials& creds);
    static bool writeConfigFile(const String& ssid, const String& password);
};

#endif // WIFI_CONFIG_H
