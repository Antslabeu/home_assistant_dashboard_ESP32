#pragma once

#include <Arduino.h>
#include <vector>
#include "states.h"


struct DeviceContext
{
    DeviceState state = DeviceState::CheckingTime;
    DisplayUpdateMode displayUpdateMode = DisplayUpdateMode::Dashboard;

    bool nightModeActive = false;

    String displayedSha;
    String downloadedSha;
    size_t jsonBinSize;

    float lastReadTemperature;

    uint8_t nightmodeStart = 23;
    uint8_t nightmodeEnd   = 5;

    time_t lastDashboardCheck = {0};
    time_t lastSettingsCheck  = {0};

    std::vector<uint8_t> dashboardBinary;
    std::vector<uint8_t> nightmodeBinary;

    time_t lastDisplayUpdate = {0};

};