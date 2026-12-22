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


// function defines:
void HandleCheckingDashboard();
void HandleDownloadingDashboard();
void HandlDownloadNightmode();
void HandleUpdatingDisplay();
void HandleCheckingTime();
void HandleError();
void HandleDownloadingNighmodeBin();
void HandleDownloadingSettings();

void ReportError(PanelError error);
void SetOperationError(PanelError error);
void ClearOperationError();

DeviceContext deviceContext;

NetworkManager networkManager;
TemperatureManager temperatureManager;
ClockManager clockManager;
DashboardDownloader dashboardDownloader;
DisplayManager displayManager;
OTAManager otaManager;


PanelError activeError = PanelError::None;
PanelError displayedError = PanelError::None;
PanelError operationError = PanelError::None;

uint32_t lastOperationErrorTime = 0;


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
}

void loop()
{
    static bool otaStarted = false;
    static bool ntpStarted = false;

    // network handling
    networkManager.Handle();
    if (!networkManager.IsConnected())
    {
        ReportError(PanelError::WiFi);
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
        ReportError(PanelError::DNS);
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
        ReportError(PanelError::NTP);
        delay(100);
        return;
    }
    displayManager.RestoreRefreshTimer();

    if (activeError != PanelError::None && deviceContext.state != DeviceState::Error)
    {
        activeError = PanelError::None;

        if (displayedError != PanelError::None) deviceContext.state = deviceContext.nightModeActive ? DeviceState::DownloadingNighmodeBin : DeviceState::CheckingDashboard;
    }

    switch (deviceContext.state)
    {
        case DeviceState::CheckingDashboard:      HandleCheckingDashboard();      break;
        case DeviceState::DownloadingDashboard:   HandleDownloadingDashboard();   break;
        case DeviceState::DownloadingNighmodeBin: HandleDownloadingNighmodeBin(); break;
        case DeviceState::DownloadingSettings:    HandleDownloadingSettings();    break;
        case DeviceState::UpdatingDisplay:        HandleUpdatingDisplay();        break;
        case DeviceState::CheckingTime:           HandleCheckingTime();           break;
        case DeviceState::Error:                  HandleError();                  break;
        default: deviceContext.state = DeviceState::Error;                        break;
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
        if (operationError != PanelError::BinaryFile) ClearOperationError();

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

        if (operationError == PanelError::BinaryFile)
        {
            // Pobierz również aktualne metadane.
            deviceContext.state = DeviceState::CheckingDashboard;
        }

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

    if (!displayManager.DisplayBinary( framebuffer, deviceContext))
    {
        // Oczekiwanie na możliwość odświeżenia.
        return;
    }
    displayedError = PanelError::None;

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
    if (displayedError != PanelError::None)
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

void HandleError() {
    Serial.println("==== HandleError() ====");
    ReportError(PanelError::Internal);
}

void ReportError(PanelError error)
{
    if (activeError != error)
    {
        activeError = error;

        if (error == PanelError::None) Serial.println("[SYSTEM] Error cleared");
        else Serial.printf("[ERROR] E%02u\n", static_cast<unsigned>(error));
    }

    if (error == PanelError::None) return;
    if (displayedError == error) return;
    if (!displayManager.CanRefresh()) return;

    const char* message;
    const char* troubleshooting;

    switch (error)
    {
        case PanelError::WiFi:
            message = "E01 WIFI DISCONNECTED";
            troubleshooting = "Check router. Auto reconnect active.";
            break;

        case PanelError::DNS:
            message = "E02 DNS NOT CONFIGURED";
            troubleshooting = "Check AdGuard Home configuration.";
            break;

        case PanelError::NTP:
            message = "E03 TIME NOT SYNCHRONIZED";
            troubleshooting = "Check NTP server availability.";
            break;

        case PanelError::HTTP:
            message = "E04 HTTP SERVER UNAVAILABLE";
            troubleshooting = "Check dashboard.rpi and web server.";
            break;

        case PanelError::JSON:
            message = "E05 INVALID JSON";
            troubleshooting = "Check dashboard.json or settings.json.";
            break;

        case PanelError::BinaryFile:
            message = "E06 INVALID BINARY FILE";
            troubleshooting = "Check framebuffer size and checksum.";
            break;

        default:
            message = "E99 INTERNAL ERROR";
            troubleshooting = "Check Serial logs or use OTA.";
            break;
    }

    const String ip = networkManager.IsConnected() ? networkManager.GetIP().toString() : "Unavailable";

    if (displayManager.DisplayError(message, troubleshooting, ip, deviceContext.lastDashboardCheck))
    {
        displayedError = error;
        deviceContext.displayedSha = "";
    }
}

void SetOperationError(PanelError error)
{
    if (error == PanelError::None) error = PanelError::Internal;
    
    operationError = error;
    lastOperationErrorTime = millis();

    if (error == PanelError::Internal) deviceContext.state = DeviceState::Error;
}

void ClearOperationError()
{
    operationError = PanelError::None;
}