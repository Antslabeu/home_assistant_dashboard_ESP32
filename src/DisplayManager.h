#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <vector>
#include "config.h"
#include "DeviceContext.h"
#include <Preferences.h>
#include "StatusBarRenderer.h"


class DisplayManager
{
    public:
        void Begin();
        bool DisplayBinary(const std::vector<uint8_t>& framebuffer, DeviceContext& deviceContext, const DiagnosticSnapshot* status = nullptr);
        bool CanRefresh() const;

        bool DisplayError(const char* error, const char* troubleshooting, const String& ip, time_t lastCheck);
        void RestoreRefreshTimer();

        uint64_t GetLastRefreshEpoch() const
        {
            return savedRefreshEpoch;
        }

    private:
        static constexpr uint16_t DisplayWidth  = 800;
        static constexpr uint16_t DisplayHeight = 480;

        uint32_t lastRefreshEndMs = 0;

        static constexpr size_t expectedImageSize = (DisplayWidth * DisplayHeight) / 8;

        StatusBarRenderer statusBarRenderer;

        GxEPD2_BW<GxEPD2_750_T7, GxEPD2_750_T7::HEIGHT> display =
            GxEPD2_BW<GxEPD2_750_T7, GxEPD2_750_T7::HEIGHT>(
                GxEPD2_750_T7(
                    Config::Display::PinCs,
                    Config::Display::PinDc,
                    Config::Display::PinRst,
                    Config::Display::PinBusy
                )
            );

        void PowerOn();
        void PowerOff();

        Preferences preferences;
        bool storageReady = false;
        bool refreshTimerRestored = false;
        uint64_t savedRefreshEpoch = 0;
        bool PrepareRefresh();
        void FinishRefresh();
};