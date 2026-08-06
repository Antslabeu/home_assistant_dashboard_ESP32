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