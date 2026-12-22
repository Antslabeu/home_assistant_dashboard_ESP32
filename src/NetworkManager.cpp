#include "NetworkManager.h"

void NetworkManager::Begin()
{
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);

    StartConnectionAttempt();
}

void NetworkManager::StartConnectionAttempt()
{
    connectionAttempts++;

    Serial.printf(
        "[WiFi] Connection attempt: %lu\n",
        (unsigned long)connectionAttempts
    );

    WiFi.begin(
        Config::WifiSSID,
        Config::WifiPassword
    );

    state = NetworkState::Connecting;
    stateStartTime = millis();
}

void NetworkManager::Handle()
{
    const uint32_t now = millis();

    if (IsConnected())
    {
        if (state != NetworkState::Connected)
        {
            state = NetworkState::Connected;
            connectionAttempts = 0;

            Serial.println("[WiFi] Connected");

            Serial.print("[WiFi] IP: ");
            Serial.println(GetIP());

            Serial.print("[WiFi] RSSI: ");
            Serial.println(WiFi.RSSI());

            HandleDNS(true);
        }
        else
        {
            HandleDNS();
        }

        return;
    }

    switch (state)
    {
        case NetworkState::Connected:

            Serial.println("[WiFi] Connection lost");

            StartConnectionAttempt();
            break;

        case NetworkState::Connecting:

            if (now - stateStartTime >= Config::WiFiTimeoutMs)
            {
                Serial.println("[WiFi] Connection timeout");

                WiFi.disconnect(false, false);

                state = NetworkState::Disconnected;
                stateStartTime = now;
            }

            break;

        case NetworkState::Disconnected:

            if (now - stateStartTime >= Config::WiFiRetryDelayMs)
            {
                StartConnectionAttempt();
            }

            break;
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

IPAddress NetworkManager::GetConfiguredDNS()
{
    return IPAddress(
        Config::DnsIP_0,
        Config::DnsIP_1,
        Config::DnsIP_2,
        Config::DnsIP_3
    );
}

bool NetworkManager::IsDNSConfigured()
{
    return IsConnected() &&
           WiFi.dnsIP() == GetConfiguredDNS();
}

void NetworkManager::HandleDNS(bool force)
{
    const uint32_t now = millis();

    if (!force &&
        now - lastDNSCheck < Config::DNSCheckIntervalMs)
    {
        return;
    }

    lastDNSCheck = now;

    if (force || !IsDNSConfigured())
    {
        if (SetDNS())
        {
            Serial.println("[DNS] Configuration OK");
        }
        else
        {
            Serial.println("[DNS] Configuration failed");
        }
    }
}

bool NetworkManager::SetDNS()
{
    if (!IsConnected()) return false;

    IPAddress dns = GetConfiguredDNS();

    esp_netif_t* netif =
        esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");

    if (netif == nullptr)
    {
        Serial.println("[DNS] WiFi interface not found");
        return false;
    }

    esp_netif_dns_info_t dnsInfo = {};

    dnsInfo.ip.type = ESP_IPADDR_TYPE_V4;
    dnsInfo.ip.u_addr.ip4.addr =
        static_cast<uint32_t>(dns);

    esp_err_t result = esp_netif_set_dns_info(
        netif,
        ESP_NETIF_DNS_MAIN,
        &dnsInfo
    );

    if (result != ESP_OK)
    {
        Serial.printf(
            "[DNS] Error: %s\n",
            esp_err_to_name(result)
        );

        return false;
    }

    Serial.print("[DNS] Current server: ");
    Serial.println(WiFi.dnsIP());

    return WiFi.dnsIP() == dns;
}