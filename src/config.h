#pragma once

#include <Arduino.h>

namespace Config
{
    namespace Display
    {
        constexpr int8_t PinMosi = 6;
        constexpr int8_t PinMiso = 2;
        constexpr int8_t PinClk  = 4;
        constexpr int8_t PinCs   = 7;
        constexpr int8_t PinDc   = 3;
        constexpr int8_t PinRst  = 1;
        constexpr int8_t PinBusy = 0;
        constexpr int8_t PinPwr  = 5;
    }

    // wifi settings
    constexpr const char* WifiSSID          = "DzikWiFi";
    constexpr const char* WifiPassword      = "Kaszanka";
    constexpr uint32_t WiFiTimeoutMs        = 15000;
    constexpr uint32_t WiFiRetryDelayMs     = 5000;
    constexpr uint32_t DNSCheckIntervalMs   = 5000;

    // i2c settings
    constexpr uint8_t PIN_I2C_SDA   = 8;
    constexpr uint8_t PIN_I2C_SCL   = 9;
    constexpr uint8_t AHT20_I2CADDR = 0x38;


    // NTP settings
    constexpr const char* TimeZone              = "CET-1CEST,M3.5.0/2,M10.5.0/3";
    constexpr const char* NtpServerPrimary      = "pool.ntp.org";
    constexpr const char* NtpServerSecondary    = "time.google.com";
    constexpr const char* NtpServerFallback     = "time.cloudflare.com";
    constexpr uint32_t NtpSyncTimeoutMs         = 15000;
    constexpr uint32_t NtpSyncCheckIntervalMs   = 500;
    constexpr uint32_t RetryDelayMs             = 5000;
    constexpr int MinimumValidYear              = 2025;


    // Home Assistant settings
    constexpr const char* CaddyRootCA = R"PEM(
-----BEGIN CERTIFICATE-----
MIIBozCCAUqgAwIBAgIRAO1JjNqXQSL9WVNGOzmXKBgwCgYIKoZIzj0EAwIwMDEu
MCwGA1UEAxMlQ2FkZHkgTG9jYWwgQXV0aG9yaXR5IC0gMjAyNiBFQ0MgUm9vdDAe
Fw0yNjA0MDQxMjU3MjdaFw0zNjAyMTExMjU3MjdaMDAxLjAsBgNVBAMTJUNhZGR5
IExvY2FsIEF1dGhvcml0eSAtIDIwMjYgRUNDIFJvb3QwWTATBgcqhkjOPQIBBggq
hkjOPQMBBwNCAATuihyCVZzDsvzxl6tF+dJ8tXm0mNFsXaXvByVUY+HczGHZ0NUp
6GbD1bQUeBb62xd9aBkFlzrSQifLoIMPLsOYo0UwQzAOBgNVHQ8BAf8EBAMCAQYw
EgYDVR0TAQH/BAgwBgEB/wIBATAdBgNVHQ4EFgQUDmMDGVyeIcWUQGdk/+IyGxPU
8i4wCgYIKoZIzj0EAwIDRwAwRAIgep6I1rr+F8NI4kY/JsZv9BJV7al1PXo0t7Cm
jPXrOBYCIHSTI0rgyNlIheHfu7tvlZRUDPMwRLz1clWjW/8yJngk
-----END CERTIFICATE-----
)PEM";

    constexpr const char* DashboardJsonUrl     = "https://dashboard.rpi/dashboard.json";
    constexpr const char* DashboardBinUrl      = "https://dashboard.rpi/dashboard.bin";
    constexpr const char* NightModeBinUrl      = "https://dashboard.rpi/nightmode.bin";
    constexpr const char* DashboardSettingsUrl = "https://dashboard.rpi/settings.json";


    constexpr const uint8_t DnsIP_0   = 192;
    constexpr const uint8_t DnsIP_1   = 168;
    constexpr const uint8_t DnsIP_2   = 1;
    constexpr const uint8_t DnsIP_3   = 120;
    

    constexpr uint32_t HttpConnectionTimeoutMs  = 5000;
    constexpr uint32_t HttpReadTimeoutMs        = 15000;
    constexpr size_t DashboardBinarySize        = 48000;
    constexpr size_t DashboardJsonMaximumSize   = 2048;
    constexpr size_t ReadBufferSize             = 1024;

    constexpr size_t NightModeBinarySize        = 48000;
    constexpr size_t NightModeJsonMaximumSize   = 2048;


    // time interval settings
    constexpr uint32_t intervalCheckDashboard   = 600;                          // 10 minutes
    constexpr uint32_t intervalCheckNtp         = 24UL * 60UL * 60UL * 1000UL;  // 24 hours
    constexpr uint32_t intervalDisplayRefreshMs = 3 * 60 * 1000;                // 3 minutes
    constexpr uint32_t intervalSettingsRefresh  = 30 * 60;                      // 30 minutes
    constexpr uint32_t ErrorRetryIntervalMs     = 30000;                        // 30 seconds

    // diagnostics:
    constexpr uint32_t DiagnosticsSampleIntervalMs = 5000;
    constexpr uint32_t DiagnosticsLogIntervalMs    = 60000;
    constexpr uint32_t DiagnosticsFaultDelayMs     = 15000;
}