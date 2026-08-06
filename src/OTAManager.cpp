#include "OTAManager.h"
#include <ArduinoOTA.h>

void OTAManager::Begin()
{
    ArduinoOTA.setHostname("dashboard");
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.begin();
}

void OTAManager::Handle()
{
    ArduinoOTA.handle();
}