#ifndef PROVISIONING_H
#define PROVISIONING_H

#include <Arduino.h>

enum ProvisioningState {
    PROVISION_IDLE,
    PROVISION_CONNECTING,
    PROVISION_SUCCESS,
    PROVISION_ERROR
};

extern ProvisioningState provisioningState;
extern String provisioningMessage;
extern String provisionedIp;
extern String provisionedNetwork;
extern unsigned long restartAt;

void setupProvisioning();
void updateProvisioningState();
void beginProvisioningConnection(const String& ssid, const String& password);
const char* getProvisioningStateLabel();

#endif // PROVISIONING_H
