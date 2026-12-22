#pragma once

#include <Arduino.h>
#include <vector>
#include "states.h"

class DashboardDownloader
{
    public:
        bool DownloadJson(String& json);
        bool DownloadBin(std::vector<uint8_t>& binaryData, const String& expectedSha);
        bool DownloadNighthBin(std::vector<uint8_t>& binaryData);
        bool DownloadSettings(String& json);
        bool ParseDashboardJson(const String& json, String& sha256, size_t& size);
        bool ParseDashboardSettings(const String& json, uint8_t& nightmodeStart, uint8_t& nightmodeEnd);
        PanelError GetLastError() const
        {
            return lastError;
        }
        
    private:
        PanelError lastError = PanelError::None;

        bool Fail(PanelError error, const char* reason);


        bool DownloadFile(
            const char* url,
            const char* expectedContentType,
            size_t expectedSize,
            size_t maximumSize,
            std::vector<uint8_t>& output
        );
};