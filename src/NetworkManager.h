#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "config.h"

class NetworkManager
{
    public:
        void Connect();
        bool IsConnected();
        IPAddress GetIP();
};