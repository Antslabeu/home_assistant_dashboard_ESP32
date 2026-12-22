#pragma once

enum class DeviceState
{
    CheckingDashboard,
    DownloadingDashboard,
    DownloadingNighmodeBin,
    UpdatingDisplay,
    CheckingTime,
    DownloadingSettings,
    Error
};

enum class DisplayUpdateMode
{
    Dashboard,
    NightMode
};

enum class PanelError : uint8_t
{
    None       = 0,
    WiFi       = 1,
    DNS        = 2,
    NTP        = 3,
    HTTP       = 4,
    JSON       = 5,
    BinaryFile = 6,
    Internal   = 99
};