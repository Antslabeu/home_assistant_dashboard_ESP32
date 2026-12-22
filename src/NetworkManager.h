#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <esp_netif.h>
#include <esp_err.h>

#include "config.h"

enum class NetworkState
{
    Disconnected,
    Connecting,
    Connected
};

class NetworkManager
{
public:
    void Begin();
    void Handle();

    bool IsConnected();
    bool IsDNSConfigured();

    IPAddress GetIP();
    int32_t GetRSSI()
    {
        return IsConnected() ? WiFi.RSSI() : 0;
    }

    IPAddress GetDNS()
    {
        return WiFi.dnsIP();
    }

private:
    NetworkState state = NetworkState::Disconnected;

    uint32_t stateStartTime = 0;
    uint32_t connectionAttempts = 0;
    uint32_t lastDNSCheck = 0;

    void StartConnectionAttempt();
    void HandleDNS(bool force = false);

    bool SetDNS();
    IPAddress GetConfiguredDNS();
};