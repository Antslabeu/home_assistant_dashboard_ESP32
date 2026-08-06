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


DeviceContext deviceContext;

NetworkManager networkManager;
TemperatureManager temperatureManager;
ClockManager clockManager;
DashboardDownloader dashboardDownloader;
DisplayManager displayManager;
OTAManager otaManager;


void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println();
  Serial.println("================================");
  Serial.println("ESP_E-Ink_Panel booting...");
  Serial.println(" ESP32-C3 Startup OK");
  
  // temperatureManager.Connect();
  networkManager.Connect();

  Serial.print("IP address: ");
  Serial.println(networkManager.GetIP());

  Serial.println();
  Serial.println("Hardware initialization completed.");
  Serial.println("================================");


  clockManager.Synchronize();
  Serial.println("clock synchronized");
  tm currentTime = { 0 };
  ClockManager::GetCurrentTime(&currentTime);
  ClockManager::PrintTime(currentTime);

  otaManager.Begin();
  Serial.println("OTA ready");


  dashboardDownloader.DownloadBin(deviceContext.dashboardBinary);
  dashboardDownloader.DownloadNighthBin(deviceContext.nightmodeBinary);

  displayManager.Begin();
}

void loop()
{
  switch (deviceContext.state)
  {
    case DeviceState::CheckingDashboard:      HandleCheckingDashboard();    break;
    case DeviceState::DownloadingDashboard:   HandleDownloadingDashboard(); break;
    case DeviceState::DownloadingNighmodeBin: HandlDownloadNightmode();     break;
    case DeviceState::DownloadingSettings:    HandleDownloadingSettings();  break;
    case DeviceState::UpdatingDisplay:        HandleUpdatingDisplay();      break;
    case DeviceState::CheckingTime:           HandleCheckingTime();         break;
    case DeviceState::Error:                  HandleError();                break;
    default: deviceContext.state = DeviceState::Error;                      break;
  }



  otaManager.Handle();
  delay(100);
}

void HandleCheckingDashboard() {
  static String dashboardJson;
  if (!dashboardDownloader.DownloadJson(dashboardJson))
  {
    Serial.println("error downloading JSON!");
    return;
  }
  if (!dashboardDownloader.ParseDashboardJson(dashboardJson, deviceContext.downloadedSha, deviceContext.jsonBinSize)) {
    Serial.println("error parsing JSON!");
    return;
  }

  if(deviceContext.downloadedSha != deviceContext.displayedSha) deviceContext.state = DeviceState::DownloadingDashboard;
  else deviceContext.state = DeviceState::CheckingTime;
  Serial.print("old SHA: "); Serial.println(deviceContext.displayedSha);
  Serial.print("new SHA: "); Serial.println(deviceContext.downloadedSha);
  deviceContext.lastDashboardCheck = ClockManager::GetCurrentTimeEpoch();
}
void HandleDownloadingDashboard() {
  Serial.println("==== HandleDownloadingDashboard() ====");
  if(dashboardDownloader.DownloadBin(deviceContext.dashboardBinary))
  {
    deviceContext.state = DeviceState::UpdatingDisplay;
    return;
  }
  deviceContext.state = DeviceState::CheckingTime;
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
void HandleUpdatingDisplay() {
  Serial.println("==== HandleUpdatingDisplay() ====");
  if(deviceContext.nightModeActive)
  {
    displayManager.DisplayBinary(deviceContext.nightmodeBinary, deviceContext);
  }
  else 
  {
    displayManager.DisplayBinary(deviceContext.dashboardBinary, deviceContext);
  }

  deviceContext.displayedSha = deviceContext.downloadedSha;

  deviceContext.state = DeviceState::CheckingTime;
}
void HandleCheckingTime() {
  deviceContext.lastReadTemperature = temperatureManager.Read();

  tm currentTime = { 0 };
  ClockManager::GetCurrentTime(&currentTime);

  // check if its time to download new settings
  if(ClockManager::HasElapsed(deviceContext.lastSettingsCheck, Config::intervalSettingsRefresh))
  {
    deviceContext.state = DeviceState::DownloadingSettings;
  }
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
  // check if display refresh needed (if in night time do not trigger)
  if(!deviceContext.nightModeActive && ClockManager::HasElapsed(deviceContext.lastDashboardCheck, Config::intervalCheckDashboard))
  {
    Serial.println();
    Serial.println("CheckingDashboard at time:");
    ClockManager::PrintTime(currentTime);

    deviceContext.state = DeviceState::CheckingDashboard;
    return;
  }
  
}

void HandleDownloadingNighmodeBin()
{
  if (dashboardDownloader.DownloadNighthBin(deviceContext.dashboardBinary)) deviceContext.state = DeviceState::UpdatingDisplay;
}

void HandleDownloadingSettings()
{
  Serial.println("==== HandleDownloadingSettings() ====");

  static String settingsJson;
  if (!dashboardDownloader.DownloadSettings(settingsJson))
  {
    Serial.println("error downloading JSON!");
    return;
  }
  if (!dashboardDownloader.ParseDashboardSettings(settingsJson, deviceContext.nightmodeStart, deviceContext.nightmodeEnd)) {
    Serial.println("error parsing JSON!");
    return;
  }

  Serial.print("new nightmode start: "); Serial.println(deviceContext.nightmodeStart);
  Serial.print("new nightmode eng:   "); Serial.println(deviceContext.nightmodeEnd);

  deviceContext.lastSettingsCheck = ClockManager::GetCurrentTimeEpoch();

  deviceContext.state = DeviceState::CheckingTime;
}

void HandleError() {
  Serial.println("==== HandleError() ====");
  while(true) { delay(10000); }
}