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
}


bool DisplayManager::DisplayBinary(const std::vector<uint8_t>& framebuffer, DeviceContext& deviceContext)
{
    if (framebuffer.size() != ExpectedImageSize) return false;
    if (!CanRefresh()) return false;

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
    display.refresh();
    display.hibernate();
    PowerOff();
    lastRefreshEndMs = millis();
    deviceContext.lastDisplayUpdate = ClockManager::GetCurrentTimeEpoch();

    return true;
}

bool DisplayManager::CanRefresh() const
{
    return millis() - lastRefreshEndMs >= Config::intervalDisplayRefreshMs;
}

bool DisplayManager::DisplayError(const char* error, const char* troubleshooting, const String& ip, time_t lastCheck)
{
    if (!CanRefresh()) return false;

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

    lastRefreshEndMs = millis();

    return true;
}
