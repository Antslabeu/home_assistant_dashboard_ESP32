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
    constexpr const char* WifiSSID          = "Dzik WiFi";
    constexpr const char* WifiPassword      = "Kaszanka";
    constexpr uint32_t WiFiTimeoutMs        = 5000;
    constexpr uint32_t WiFiRetryDelayMs     = 1000;
    constexpr uint32_t WiFiStatusIntervalMs = 500;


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
    constexpr const char* DashboardJsonUrl      = "http://192.168.100.121:8088/dashboard.json";
    constexpr const char* DashboardBinUrl       = "http://192.168.100.121:8088/dashboard.bin";
    constexpr const char* NightModeBinUrl       = "http://192.168.100.121:8088/nightmode.bin";
    constexpr const char* DashboardSettingsUrl  = "http://192.168.100.121:8088/settings.json";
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
    constexpr uint32_t intervalDisplayRefresh   = 3 * 60;                       // 3 minutes
    constexpr uint32_t intervalSettingsRefresh  = 30 * 60;                      // 30 minutes
}