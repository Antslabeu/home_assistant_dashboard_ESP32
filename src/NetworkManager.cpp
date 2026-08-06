#include "NetworkManager.h"

void NetworkManager::Connect()
{
    if (IsConnected()) return;

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.persistent(false);

    delay(1000); // wait for radio

    uint attempt = 0;

    while (!IsConnected())
    {
        attempt++;


        // connection attempt:
        WiFi.begin(Config::WifiSSID, Config::WifiPassword);
        const uint32_t attemptStartTime = millis();
        while (!IsConnected())
        {
            if (millis() - attemptStartTime >= Config::WiFiTimeoutMs) break;
            delay(Config::WiFiStatusIntervalMs);
        }
        if (IsConnected()) return;

        delay(Config::WiFiRetryDelayMs);
    }
}

bool NetworkManager::IsConnected()
{
    return WiFi.status() == WL_CONNECTED;
}

IPAddress NetworkManager::GetIP()
{
    return WiFi.localIP();
}