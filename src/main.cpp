#include <Arduino.h>
#include "DisplayManager.h"
#include "NetworkManager.h"
#include "TemperatureManager.h"
#include "ClockManager.h"
#include "OTAManager.h"
#include "DashboardDownloader.h"
#include "DeviceContext.h"
#include "states.h"
#include "config.h"
#include "Helper.h"
#include "DiagnosticsManager.h"


// function defines:
void HandleCheckingDashboard();
void HandleDownloadingDashboard();
void HandlDownloadNightmode();
void HandleUpdatingDisplay();
void HandleCheckingTime();
void HandleError();
void HandleDownloadingNighmodeBin();
void HandleDownloadingSettings();

void SetOperationError(PanelError error);
void ClearOperationError();

void RenderDiagnosticError();


DeviceContext deviceContext;

NetworkManager networkManager;
TemperatureManager temperatureManager;
ClockManager clockManager;
DashboardDownloader dashboardDownloader;
DisplayManager displayManager;
OTAManager otaManager;

DiagnosticsManager diagnosticsManager;



void setup()
{
    Serial.begin(115200);
    delay(2000);

    Serial.println();
    Serial.println("================================");
    Serial.println("ESP_E-Ink_Panel booting...");
    Serial.println(" ESP32-C3 Startup OK");

    displayManager.Begin();
    networkManager.Begin();
    diagnosticsManager.Begin();

    Serial.println(" App init OK");
}

void loop()
{
    static bool otaStarted = false;
    static bool ntpStarted = false;

    // network handling
    networkManager.Handle();

    diagnosticsManager.Update(
        networkManager,
        displayManager,
        deviceContext
    );

    if (!networkManager.IsConnected())
    {
        RenderDiagnosticError();
        delay(100);
        return;
    }

    // OTA handling
    if(!otaStarted)
    {
        otaManager.Begin();
        otaStarted = true;
    }
    otaManager.Handle();

    // DNS handling
    if (!networkManager.IsDNSConfigured())
    {
        RenderDiagnosticError();
        delay(100);
        return;
    }

    // NTP handling
    if(!ntpStarted)
    {
        clockManager.StartSynchronization();
        ntpStarted = true;
    }

    // internal clock handling
    if (!clockManager.IsTimeValid())
    {
        RenderDiagnosticError();
        delay(100);
        return;
    }
    displayManager.RestoreRefreshTimer();

    // Operation retry
    if (!diagnosticsManager.CanRetryOperation())
    {
        RenderDiagnosticError();
        delay(100);
        return;
    }

    switch (deviceContext.state)
    {
        case DeviceState::CheckingDashboard:      HandleCheckingDashboard();      break;
        case DeviceState::DownloadingDashboard:   HandleDownloadingDashboard();   break;
        case DeviceState::DownloadingNighmodeBin: HandleDownloadingNighmodeBin(); break;
        case DeviceState::DownloadingSettings:    HandleDownloadingSettings();    break;
        case DeviceState::UpdatingDisplay:        HandleUpdatingDisplay();        break;
        case DeviceState::CheckingTime:           HandleCheckingTime();           break;
        default: HandleError();                                                   break;

        RenderDiagnosticError();
    }

    delay(100);
}

void HandleCheckingDashboard()
{
    static String dashboardJson;

    if (!dashboardDownloader.DownloadJson(dashboardJson) || !dashboardDownloader.ParseDashboardJson(dashboardJson, deviceContext.downloadedSha, deviceContext.jsonBinSize))
    {
        SetOperationError(dashboardDownloader.GetLastError());
        return;
    }

    deviceContext.lastDashboardCheck = ClockManager::GetCurrentTimeEpoch();

    if (deviceContext.downloadedSha != deviceContext.displayedSha)
    {
        // Błąd BIN pozostaje aktywny aż do pobrania
        // prawidłowego obrazu.
        diagnosticsManager.RecordOperationSuccess(diagnosticsManager.GetOperationError() != PanelError::BinaryFile);

        deviceContext.state = DeviceState::DownloadingDashboard;
    }
    else
    {
        ClearOperationError();
        deviceContext.state = DeviceState::CheckingTime;
    }
}
void HandleDownloadingDashboard()
{
    if (!dashboardDownloader.DownloadBin(deviceContext.dashboardBinary, deviceContext.downloadedSha))
    {
        SetOperationError(dashboardDownloader.GetLastError());

        if (diagnosticsManager.GetOperationError() == PanelError::BinaryFile) deviceContext.state = DeviceState::CheckingDashboard;
        
        return;
    }

    ClearOperationError();

    deviceContext.state = DeviceState::UpdatingDisplay;
}
void HandlDownloadNightmode()
{
  Serial.println("==== HandlDownloadNightmode() ====");
  if(dashboardDownloader.DownloadNighthBin(deviceContext.nightmodeBinary))
  {
    deviceContext.state = DeviceState::UpdatingDisplay;
    return;
  }
  deviceContext.state = DeviceState::CheckingTime;
}
void HandleUpdatingDisplay()
{
    const auto& framebuffer = deviceContext.nightModeActive ? deviceContext.nightmodeBinary : deviceContext.dashboardBinary;

    const size_t expectedSize = deviceContext.nightModeActive ? Config::NightModeBinarySize : Config::DashboardBinarySize;

    if (framebuffer.size() != expectedSize)
    {
        SetOperationError(PanelError::BinaryFile);

        deviceContext.state = deviceContext.nightModeActive ? DeviceState::DownloadingNighmodeBin : DeviceState::CheckingDashboard;
        return;
    }

    const auto& status = diagnosticsManager.GetSnapshot();
    if (!displayManager.DisplayBinary(framebuffer, deviceContext, &status))
    {
        // Oczekiwanie na możliwość odświeżenia.
        return;
    }
    diagnosticsManager.MarkNormalDisplay();

    if (!deviceContext.nightModeActive) deviceContext.displayedSha = deviceContext.downloadedSha;
    
    deviceContext.state = DeviceState::CheckingTime;
}
void HandleCheckingTime() {
    deviceContext.lastReadTemperature = temperatureManager.Read();

    tm currentTime = { 0 };
    ClockManager::GetCurrentTime(&currentTime);

    // check if its time to download new settings
    if(ClockManager::HasElapsed(deviceContext.lastSettingsCheck, Config::intervalSettingsRefresh)) deviceContext.state = DeviceState::DownloadingSettings;
    
    // check if night mode shall be activated
    if(!deviceContext.nightModeActive && Helper::CheckForNightMode(currentTime, deviceContext.nightmodeStart, deviceContext.nightmodeEnd))
    {
        deviceContext.nightModeActive = true;
        Serial.println("nigh mode activation at time:");
        ClockManager::PrintTime(currentTime);
        deviceContext.state = DeviceState::DownloadingNighmodeBin;
        return;
    }
    // check if nigh mode shall be deactivated
    if(deviceContext.nightModeActive && !Helper::CheckForNightMode(currentTime, deviceContext.nightmodeStart, deviceContext.nightmodeEnd))
    {
        deviceContext.nightModeActive = false;
        Serial.println("nigh mode stop at time:");
        ClockManager::PrintTime(currentTime);

        deviceContext.state = DeviceState::CheckingDashboard;
        return;
    }
    if (diagnosticsManager.GetDisplayedError() != PanelError::None)
    {
        deviceContext.state = deviceContext.nightModeActive ? DeviceState::DownloadingNighmodeBin : DeviceState::CheckingDashboard;
        return;
    }
    // check if display refresh needed (if in night time do not trigger)
    if(!deviceContext.nightModeActive && ClockManager::HasElapsed(deviceContext.lastDashboardCheck, Config::intervalCheckDashboard))
    {
        Serial.println();
        Serial.println("CheckingDashboard at time:");
        ClockManager::PrintTime(currentTime);

        time_t lastRefresh = displayManager.GetLastRefreshEpoch();

        if (lastRefresh > 0)
        {
            tm lastRefreshTime = {};
            localtime_r(&lastRefresh, &lastRefreshTime);
            Serial.println("Last display refresh:");
            ClockManager::PrintTime(lastRefreshTime);
        }
        else Serial.println("Last display refresh: Unknown");
        

        deviceContext.state = DeviceState::CheckingDashboard;
        return;
    }
}

void HandleDownloadingNighmodeBin()
{
    if (!dashboardDownloader.DownloadNighthBin(deviceContext.nightmodeBinary))
    {
        SetOperationError(dashboardDownloader.GetLastError());
        return;
    }

    ClearOperationError();

    deviceContext.state = DeviceState::UpdatingDisplay;
}

void HandleDownloadingSettings()
{
    static String settingsJson;

    if (!dashboardDownloader.DownloadSettings(settingsJson) || !dashboardDownloader.ParseDashboardSettings(settingsJson, deviceContext.nightmodeStart, deviceContext.nightmodeEnd))
    {
        SetOperationError(dashboardDownloader.GetLastError());
        return;
    }

    deviceContext.lastSettingsCheck = ClockManager::GetCurrentTimeEpoch();

    ClearOperationError();

    deviceContext.state = DeviceState::CheckingTime;
}

void RenderDiagnosticError()
{
    const PanelError error = diagnosticsManager.GetActiveError();

    if (error == PanelError::None) return;
    if (error == diagnosticsManager.GetDisplayedError()) return;
    if (!displayManager.CanRefresh()) return;

    const auto description = DiagnosticsManager::DescribeError(error);

    const auto& status = diagnosticsManager.GetSnapshot();

    const String ip = status.wifiConnected ? status.ip.toString() : "Unavailable";

    if (displayManager.DisplayError(description.message, description.troubleshooting, ip, deviceContext.lastDashboardCheck))
    {
        diagnosticsManager.MarkErrorDisplayed(error);
        deviceContext.displayedSha = "";
    }
}

void SetOperationError(PanelError error)
{
    diagnosticsManager.RecordOperationFailure(error);

    if (diagnosticsManager.GetOperationError() == PanelError::Internal) deviceContext.state = DeviceState::Error;
    
}

void ClearOperationError()
{
    diagnosticsManager.RecordOperationSuccess();
}

void HandleError()
{
    SetOperationError(PanelError::Internal);
}