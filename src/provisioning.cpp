#include "provisioning.h"
#include "wifi_config.h"
#include <WiFi.h>

ProvisioningState provisioningState = PROVISION_IDLE;
String provisioningMessage;
String provisionedIp;
String provisionedNetwork;
unsigned long provisioningStartedAt = 0;
String pendingProvisionSsid;
String pendingProvisionPassword;
unsigned long restartAt = 0;
const unsigned long restartDelayMs = 15000;

void setupProvisioning()
{
    provisioningMessage = "Aguardando nova tentativa de conexao.";
}

const char *getProvisioningStateLabel()
{
    switch (provisioningState)
    {
    case PROVISION_CONNECTING:
        return "connecting";
    case PROVISION_SUCCESS:
        return "success";
    case PROVISION_ERROR:
        return "error";
    case PROVISION_IDLE:
    default:
        return "idle";
    }
}

void beginProvisioningConnection(const String &ssid, const String &password)
{
    provisioningState = PROVISION_CONNECTING;
    provisioningMessage = "Tentando conectar na rede informada...";
    provisionedIp = "";
    provisionedNetwork = ssid;
    pendingProvisionSsid = ssid;
    pendingProvisionPassword = password;
    provisioningStartedAt = millis();
    restartAt = 0;

    Serial.println("Starting non-blocking provisioning attempt...");
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_AP_STA);
    wl_status_t beginStatus = WiFi.begin(ssid.c_str(), password.c_str());
    if (beginStatus == WL_CONNECT_FAILED)
    {
        provisioningState = PROVISION_ERROR;
        provisioningMessage = "Falha imediata ao iniciar a conexao Wi-Fi. Confira SSID e senha.";
        pendingProvisionSsid = "";
        pendingProvisionPassword = "";
        Serial.println("WiFi.begin returned WL_CONNECT_FAILED");
    }
}

void updateProvisioningState()
{
    if (provisioningState != PROVISION_CONNECTING)
    {
        return;
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        provisionedIp = WiFi.localIP().toString();
        provisionedNetwork = WiFi.SSID();

        if (!WiFiConfig::saveCredentials(pendingProvisionSsid, pendingProvisionPassword))
        {
            provisioningState = PROVISION_ERROR;
            provisioningMessage = "Conectou na rede, mas nao foi possivel salvar as credenciais.";
            provisionedIp = "";
            return;
        }

        provisioningMessage = "Conectado com sucesso. O dispositivo vai reiniciar em 15 segundos.";
        provisioningState = PROVISION_SUCCESS;
        restartAt = millis() + restartDelayMs;

        Serial.println("Provisioning connected successfully");
        Serial.print("Provisioned SSID: ");
        Serial.println(provisionedNetwork);
        Serial.print("Provisioned IP: ");
        Serial.println(provisionedIp);
        return;
    }

    if (millis() - provisioningStartedAt < (unsigned long)WiFiConfig::CONNECT_TIMEOUT_MS)
    {
        return;
    }

    Serial.println("Provisioning failed to connect in time");
    provisioningState = PROVISION_ERROR;
    provisioningMessage = "Nao foi possivel conectar com essa rede. Confira SSID e senha.";
    provisionedIp = "";
    pendingProvisionSsid = "";
    pendingProvisionPassword = "";

    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_AP);
}
