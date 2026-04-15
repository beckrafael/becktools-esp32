#include "main.h"
#include <WiFi.h>
#include "wifi_config.h"
#include "web_server.h"
// Descomente a linha abaixo para ativar o SinricPro
// #include "sinric_pro.h"
#include "provisioning.h"
#include "ota_mdns.h"
// Descomente a linha abaixo para ativar o Roller Blind
// #include "roller_blind.h"

#define BAUD_RATE 115200 // Change baudrate to your need

bool isStaConnected()
{
    wifi_mode_t mode = WiFi.getMode();
    bool staEnabled = mode == WIFI_STA || mode == WIFI_AP_STA;
    return staEnabled && WiFi.status() == WL_CONNECTED;
}

bool isApEnabled()
{
    wifi_mode_t mode = WiFi.getMode();
    return mode == WIFI_AP || mode == WIFI_AP_STA;
}

void setup()
{
    Serial.begin(115200);
    delay(100);

    // Descomente a linha abaixo para ativar o Roller Blind
    // rollerBlind.begin();

    // Initialize filesystem
    if (!WiFiConfig::initFS())
    {
        Serial.println("FS init failed");
    }

    // Try STA
    bool connected = false;
    if (WiFiConfig::hasCredentials())
    {
        Serial.println("Has credentials, trying STA...");
        connected = WiFiConfig::connectToWiFi();
    }
    else
    {
        Serial.println("No credentials");
    }

    // Fallback to AP
    if (!connected)
    {
        Serial.println("Starting AP");
        WiFiConfig::startAPMode();
    }
    else
    {
        // Descomente a linha abaixo para ativar o SinricPro
        // setupSinricPro();
        setupMdnsOTA();
    }

    setupProvisioning();

    setupWebServer();

    delay(1000); // Add a delay to allow network tasks to stabilize
}

void loop()
{
    handleOTA();
    loopWebServer();
    // Descomente a linha abaixo para ativar o Roller Blind
    // rollerBlind.loop(); // auto-disables driver after motor stops to eliminate idle noise
    // Descomente a linha abaixo para ativar o SinricPro
    // loopSinricPro();
    updateProvisioningState();

    if (restartAt != 0 && millis() >= restartAt)
    {
        Serial.println("Restarting after provisioning feedback...");
        ESP.restart();
    }

    delay(1);
}