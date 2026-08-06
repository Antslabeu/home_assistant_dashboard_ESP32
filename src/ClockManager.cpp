#include "ClockManager.h"

#include <Arduino.h>
#include <time.h>
#include "config.h"
#include <esp_sntp.h>


void ClockManager::PrintTime(tm localTime)
{
    Serial.printf(
        "Local time: %04d-%02d-%02d %02d:%02d:%02d\n",
        localTime.tm_year + 1900,
        localTime.tm_mon + 1,
        localTime.tm_mday,
        localTime.tm_hour,
        localTime.tm_min,
        localTime.tm_sec
    );
}

bool ClockManager::Synchronize()
{
    while (true)
    {
        configTzTime(
            Config::TimeZone,
            Config::NtpServerPrimary,
            Config::NtpServerSecondary,
            Config::NtpServerFallback
        );

        esp_sntp_set_sync_interval(Config::intervalCheckNtp);

        const uint32_t attemptStartTime = millis();

        while (millis() - attemptStartTime < Config::NtpSyncTimeoutMs)
        {
            if (IsTimeValid()) return true;

            delay(Config::NtpSyncCheckIntervalMs);
        }

        delay(Config::RetryDelayMs);
    }
}

bool ClockManager::HasElapsed(const time_t since, const uint32_t seconds)
{
    const time_t now = time(nullptr);
    return (now - since) >= static_cast<time_t>(seconds);
}
void ClockManager::GetCurrentTime(tm* output)
{
    time_t currentTime = time(nullptr);
    localtime_r(&currentTime, output);
}
time_t ClockManager::GetCurrentTimeEpoch()
{
    return time(nullptr);
}

bool ClockManager::IsTimeValid()
{
    const time_t currentTime = time(nullptr);
    if (currentTime <= 0) return false;
    tm localTime {};

    if (localtime_r(&currentTime, &localTime) == nullptr) return false;

    const int currentYear = localTime.tm_year + 1900;

    return currentYear >= Config::MinimumValidYear;
}