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
}


bool DisplayManager::DisplayBinary(const std::vector<uint8_t>& framebuffer, DeviceContext& deviceContext)
{
    if (framebuffer.size() != ExpectedImageSize) return false;
    if(!ClockManager::HasElapsed(deviceContext.lastDisplayUpdate, Config::intervalDisplayRefresh)) return false;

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
    return true;
}
