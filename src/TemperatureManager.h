#pragma once

#include <Adafruit_AHTX0.h>


class TemperatureManager
{
    public:
        void Connect();
        float Read();
        bool isConnected();

    private:
        Adafruit_AHTX0 sensor;
        bool connected = false;
};