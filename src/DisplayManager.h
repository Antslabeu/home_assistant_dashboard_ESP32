#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <vector>
#include "config.h"
#include "DeviceContext.h"


class DisplayManager
{
    public:
        void Begin();
        bool DisplayBinary(const std::vector<uint8_t>& framebuffer, DeviceContext& deviceContext);
        bool CanRefresh() const;

        bool DisplayError(const char* error, const char* troubleshooting, const String& ip, time_t lastCheck);

    private:
        static constexpr uint16_t DisplayWidth  = 800;
        static constexpr uint16_t DisplayHeight = 480;

        uint32_t lastRefreshEndMs = 0;

        static constexpr size_t ExpectedImageSize = (DisplayWidth * DisplayHeight) / 8;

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
};