#include "wifi_config.h"
#include <LittleFS.h>
#include <WiFi.h>

const char *WiFiConfig::CONFIG_FILE = "/wifi_config.json";
const int WiFiConfig::CONNECT_TIMEOUT_MS = 10000;
bool WiFiConfig::_eventHandlerRegistered = false;

void WiFiConfig::setupEventHandler()
{
    if (!_eventHandlerRegistered)
    {
        WiFi.onEvent(onWiFiEvent);
        _eventHandlerRegistered = true;
    }
}

void WiFiConfig::onWiFiEvent(arduino_event_t *event)
{
    switch (event->event_id)
    {
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
        Serial.println("[WiFi] Connected to AP");
        break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        Serial.print("[WiFi] Disconnected, reason: ");
        Serial.println(event->event_info.wifi_sta_disconnected.reason);
        break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        Serial.print("[WiFi] Got IP: ");
        Serial.println(IPAddress(event->event_info.got_ip.ip_info.ip.addr));
        break;
    case ARDUINO_EVENT_WIFI_AP_START:
        Serial.println("[WiFi] AP started");
        break;
    case ARDUINO_EVENT_WIFI_AP_STOP:
        Serial.println("[WiFi] AP stopped");
        break;
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
        Serial.println("[WiFi] Client connected to AP");
        break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
        Serial.println("[WiFi] Client disconnected from AP");
        break;
    default:
        break;
    }
}

bool WiFiConfig::initFS()
{
    if (!LittleFS.begin())
    {
        Serial.println("Failed to mount LittleFS, attempting format...");
        if (!LittleFS.format())
        {
            Serial.println("Failed to format LittleFS");
            return false;
        }
        Serial.println("LittleFS formatted, attempting mount again...");
        if (!LittleFS.begin())
        {
            Serial.println("Failed to mount LittleFS after format");
            return false;
        }
    }
    Serial.println("LittleFS mounted successfully");
    return true;
}

bool WiFiConfig::loadConfigFile(Credentials &creds)
{
    if (!LittleFS.exists(CONFIG_FILE))
    {
        Serial.println("Config file not found");
        creds.isValid = false;
        return false;
    }

    File file = LittleFS.open(CONFIG_FILE, "r");
    if (!file)
    {
        Serial.println("Failed to open config file");
        creds.isValid = false;
        return false;
    }

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, file);
    file.close();

    if (error)
    {
        Serial.print("JSON parse error: ");
        Serial.println(error.c_str());
        creds.isValid = false;
        return false;
    }

    if (!doc["ssid"].is<String>() || !doc["password"].is<String>())
    {
        Serial.println("Missing SSID or password in config");
        creds.isValid = false;
        return false;
    }

    creds.ssid = doc["ssid"].as<String>();
    creds.password = doc["password"].as<String>();
    creds.isValid = (creds.ssid.length() > 0 && creds.password.length() > 0);

    return creds.isValid;
}

bool WiFiConfig::writeConfigFile(const String &ssid, const String &password)
{
    JsonDocument doc;
    doc["ssid"] = ssid;
    doc["password"] = password;

    File file = LittleFS.open(CONFIG_FILE, "w");
    if (!file)
    {
        Serial.println("Failed to open config file for writing");
        return false;
    }

    if (serializeJson(doc, file) == 0)
    {
        Serial.println("Failed to write JSON to config file");
        file.close();
        return false;
    }

    file.close();
    Serial.println("Config saved successfully");
    return true;
}

WiFiConfig::Credentials WiFiConfig::loadCredentials()
{
    Credentials creds;
    creds.isValid = false;
    loadConfigFile(creds);
    return creds;
}

bool WiFiConfig::saveCredentials(const String &ssid, const String &password)
{
    if (ssid.length() == 0 || password.length() == 0)
    {
        Serial.println("SSID and password cannot be empty");
        return false;
    }
    return writeConfigFile(ssid, password);
}

bool WiFiConfig::clearCredentials()
{
    if (LittleFS.remove(CONFIG_FILE))
    {
        Serial.println("Credentials cleared");
        return true;
    }
    Serial.println("Failed to clear credentials");
    return false;
}

bool WiFiConfig::hasCredentials()
{
    Credentials creds = loadCredentials();
    return creds.isValid;
}

bool WiFiConfig::connectToWiFi()
{
    Credentials creds = loadCredentials();

    if (!creds.isValid)
    {
        Serial.println("No valid credentials found");
        return false;
    }

    return connectToWiFi(creds.ssid, creds.password, false);
}

bool WiFiConfig::connectToWiFi(const String &ssid, const String &password, bool keepAP)
{
    if (ssid.length() == 0 || password.length() == 0)
    {
        Serial.println("No valid credentials found");
        return false;
    }

    Serial.println(keepAP ? "Attempting to connect to WiFi in STA mode while keeping AP active..." : "Attempting to connect to WiFi in STA mode...");
    setupEventHandler();
    WiFi.mode(keepAP ? WIFI_AP_STA : WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED && (millis() - startTime) < CONNECT_TIMEOUT_MS)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("WiFi connected in STA mode!");
        Serial.print("SSID: ");
        Serial.println(WiFi.SSID());
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        return true;
    }
    else
    {
        Serial.println("Failed to connect in STA mode");
        WiFi.disconnect(true, true);
        if (keepAP)
        {
            IPAddress localIp(192, 168, 1, 1);
            IPAddress gateway(192, 168, 1, 1);
            IPAddress subnet(255, 255, 255, 0);
            WiFi.mode(WIFI_AP);
            WiFi.softAPConfig(localIp, gateway, subnet);
            WiFi.softAP("BeckTools_ESP32", "1234567890");
        }
        return false;
    }
}

void WiFiConfig::startAPMode(const char *apSsid, const char *apPassword)
{
    Serial.println("Starting AP mode for WiFi provisioning...");
    setupEventHandler();
    WiFi.mode(WIFI_AP);
    IPAddress localIp(192, 168, 1, 1);
    IPAddress gateway(192, 168, 1, 1);
    IPAddress subnet(255, 255, 255, 0);

    if (!WiFi.softAPConfig(localIp, gateway, subnet))
    {
        Serial.println("Failed to configure AP IP");
    }
    WiFi.softAP(apSsid, apPassword);

    Serial.println("AP started!");
    Serial.print("SSID: ");
    Serial.println(apSsid);
    Serial.print("IP: ");
    Serial.println(WiFi.softAPIP());
}

String WiFiConfig::getStatus()
{
    if (WiFi.getMode() == WIFI_STA && WiFi.status() == WL_CONNECTED)
    {
        return "Connected in STA mode\nSSID: " + WiFi.SSID() + "\nIP: " + WiFi.localIP().toString();
    }
    else if (WiFi.getMode() == WIFI_AP)
    {
        return "Running in AP mode\nIP: " + WiFi.softAPIP().toString();
    }
    return "WiFi not configured";
}
