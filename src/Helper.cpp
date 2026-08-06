#include "Helper.h"


bool Helper::CheckForNightMode(const tm& currentTime, uint8_t start, uint8_t end)
{
    const uint8_t hour = static_cast<uint8_t>(currentTime.tm_hour);

    if (start < end) return hour >= start && hour < end;
    return hour >= start || hour < end;
}