#pragma once

#include <time.h>


class ClockManager
{

    public:
        void StartSynchronization();
        static bool IsTimeValid();

        static bool HasElapsed(const time_t since, uint32_t seconds);
        static void GetCurrentTime(tm* output);
        static time_t GetCurrentTimeEpoch();
        static void PrintTime(tm localTime);

};