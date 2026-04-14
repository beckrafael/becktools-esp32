#include "sinric_pro.h"
#include "log_serial.h"
#include "SinricPro.h"
#include "SinricProBlinds.h"
#include "roller_blind.h"

#ifndef APP_KEY
#define APP_KEY "YOUR_APP_KEY"
#endif

#ifndef APP_SECRET
#define APP_SECRET "YOUR_APP_SECRET"
#endif

#ifndef BLINDS_ID
#define BLINDS_ID "YOUR_BLINDS_ID"
#endif

// SinricPro: 0 = fechado, 100 = aberto
// RollerBlind: 0 = aberto, 100 = fechado  →  inverte ao repassar
static int toSinric(uint8_t rbPercent) { return 100 - rbPercent; }
static uint8_t toRollerBlind(int sinricPos) { return (uint8_t)(100 - constrain(sinricPos, 0, 100)); }

bool onPowerState(const String &deviceId, bool &state)
{
    logf("[SinricProBlinds] onPowerState - device: %s, state: %s\r\n",
         deviceId.c_str(), state ? "on" : "off");
    if (state)
    {
        rollerBlind.open();
    }
    else
    {
        rollerBlind.close();
    }
    return true;
}

bool onRangeValue(const String &deviceId, int &position)
{
    logf("[SinricProBlinds] onRangeValue - device: %s, position: %d\r\n",
         deviceId.c_str(), position);
    rollerBlind.setPosition(toRollerBlind(position));
    return true;
}

bool onAdjustRangeValue(const String &deviceId, int &positionDelta)
{
    // Sinric delta positivo = abrir mais → no RollerBlind é reduzir %
    int currentSinric = toSinric(rollerBlind.getPercent());
    int newSinric = constrain(currentSinric + positionDelta, 0, 100);
    positionDelta = newSinric - currentSinric; // reporta delta real aplicado
    logf("[SinricProBlinds] onAdjustRangeValue - device: %s, delta: %d, newPos: %d\r\n",
         deviceId.c_str(), positionDelta, newSinric);
    rollerBlind.setPosition(toRollerBlind(newSinric));
    return true;
}

void setupSinricPro()
{
    SinricProBlinds &myBlinds = SinricPro[BLINDS_ID];
    myBlinds.onPowerState(onPowerState);
    myBlinds.onRangeValue(onRangeValue);
    myBlinds.onAdjustRangeValue(onAdjustRangeValue);

    SinricPro.begin(APP_KEY, APP_SECRET);
}

void loopSinricPro()
{
    SinricPro.handle();
}
