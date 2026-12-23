#include "DisplayManager.h"
#include "ClockManager.h"

void DisplayManager::PowerOn()
{
    pinMode(Config::Display::PinPwr, OUTPUT);
    digitalWrite(Config::Display::PinPwr, HIGH);
    delay(20);
}

void DisplayManager::PowerOff()
{
    digitalWrite(Config::Display::PinPwr, LOW);
}

void DisplayManager::Begin()
{
    SPI.begin(
        Config::Display::PinClk,
        Config::Display::PinMiso,
        Config::Display::PinMosi,
        Config::Display::PinCs
    );

    lastRefreshEndMs = millis();

    lastRefreshEndMs = millis();

    storageReady = preferences.begin("display", false);

    if (storageReady)
    {
        savedRefreshEpoch = preferences.getULong64("lastRefresh", 0);

        Serial.printf("[Display] Saved refresh epoch: %llu\n", (unsigned long long)savedRefreshEpoch);
    }
    else
    {
        Serial.println("[Display] NVS initialization failed");
    }
}


bool DisplayManager::DisplayBinary(const std::vector<uint8_t>& framebuffer, DeviceContext& deviceContext, const DiagnosticSnapshot* status)
{
    if (framebuffer.size() != expectedImageSize) return false;
    if (!PrepareRefresh()) return false;

    deviceContext.lastDisplayUpdate = ClockManager::GetCurrentTimeEpoch();

    PowerOn();
    display.init(); 
    display.setRotation(0);
    display.writeImage(
        framebuffer.data(),
        0,
        0,
        800,
        480,
        false,
        false,
        false
    );
    // Local diagnostic overlay
    if (status != nullptr && !deviceContext.nightModeActive)
    {
        if (statusBarRenderer.Render(*status))
        {
            display.writeImage(
                statusBarRenderer.GetBuffer(),
                StatusBarRenderer::X,
                StatusBarRenderer::Y,
                StatusBarRenderer::Width,
                StatusBarRenderer::Height,
                false,
                false,
                false
            );
        }
        else
        {
            Serial.println("[Display] Status bar rendering failed");
        }
    }
    display.refresh();
    display.hibernate();
    PowerOff();
    FinishRefresh();
    deviceContext.lastDisplayUpdate = ClockManager::GetCurrentTimeEpoch();

    return true;
}

bool DisplayManager::CanRefresh() const
{
    return millis() - lastRefreshEndMs >= Config::intervalDisplayRefreshMs;
}

bool DisplayManager::DisplayError(const char* error, const char* troubleshooting, const String& ip, time_t lastCheck)
{
    if (!PrepareRefresh()) return false;

    char lastCheckText[32] = "Never";

    if (lastCheck > 0)
    {
        tm localTime = {};
        if (localtime_r(&lastCheck, &localTime)) strftime(lastCheckText, sizeof(lastCheckText), "%Y-%m-%d %H:%M", &localTime);
        
    }

    PowerOn();

    display.init();
    display.setRotation(0);
    display.setFullWindow();

    display.firstPage();

    do
    {
        display.fillScreen(GxEPD_WHITE);
        display.setTextColor(GxEPD_BLACK);
        display.setFont(nullptr);

        display.setTextSize(4);
        display.setCursor(30, 30);
        display.print("SYSTEM ERROR");

        display.drawFastHLine(30, 80, 740, GxEPD_BLACK);

        display.setTextSize(3);
        display.setCursor(30, 110);
        display.print(error);

        display.setTextSize(2);

        display.setCursor(30, 180);
        display.print("IP address: ");
        display.print(ip);

        display.setCursor(30, 220);
        display.print("Last JSON check: ");
        display.print(lastCheckText);

        display.setCursor(30, 260);
        display.print("Uptime [s]: ");
        display.print(millis() / 1000UL);

        display.drawFastHLine(30, 310, 740, GxEPD_BLACK);

        display.setTextSize(3);
        display.setCursor(30, 330);
        display.print("TROUBLESHOOTING");

        display.setTextSize(2);
        display.setCursor(30, 390);
        display.print(troubleshooting);

    } while (display.nextPage());

    display.hibernate();
    PowerOff();
    FinishRefresh();

    lastRefreshEndMs = millis();

    return true;
}

void DisplayManager::RestoreRefreshTimer()
{
    if (refreshTimerRestored) return;

    refreshTimerRestored = true;

    const uint64_t nowEpoch = ClockManager::GetCurrentTimeEpoch();

    if (savedRefreshEpoch == 0 || savedRefreshEpoch > nowEpoch)
    {
        Serial.println("[Display] Using startup cooldown");
        return;
    }

    const uint64_t elapsedSeconds = nowEpoch - savedRefreshEpoch;
    const uint64_t elapsedMs = (elapsedSeconds > 0 ? elapsedSeconds - 1 : 0) * 1000ULL;
    const uint32_t creditedTime = elapsedMs >= Config::intervalDisplayRefreshMs ? Config::intervalDisplayRefreshMs : static_cast<uint32_t>(elapsedMs);
    lastRefreshEndMs = millis() - creditedTime;

    Serial.printf("[Display] Restored elapsed time: %lu ms\n", (unsigned long)creditedTime);
}

bool DisplayManager::PrepareRefresh()
{
    if (!CanRefresh()) return false;
    if (!storageReady) return false;

    if (preferences.putULong64("lastRefresh", 0) != sizeof(uint64_t))
    {
        Serial.println("[Display] NVS write failed");
        return false;
    }

    refreshTimerRestored = true;
    return true;
}

void DisplayManager::FinishRefresh()
{
    lastRefreshEndMs = millis();

    if (!ClockManager::IsTimeValid())
    {
        Serial.println("[Display] Time invalid, timestamp not saved");
        return;
    }

    const uint64_t epoch = ClockManager::GetCurrentTimeEpoch();

    if (preferences.putULong64("lastRefresh", epoch) == sizeof(uint64_t)) {
        savedRefreshEpoch = epoch;
        Serial.println("[Display] Refresh timestamp saved");
    } 
    else Serial.println("[Display] Timestamp save failed");
}