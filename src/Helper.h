#pragma once

#include "config.h"
#include "time.h"

class Helper
{

    public: // static only functions!
        static bool CheckForNightMode(const tm& currentTime, uint8_t start, uint8_t end);
        
};