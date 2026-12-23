#include "StatusBarRenderer.h"
#include <time.h>

bool StatusBarRenderer::Render(const DiagnosticSnapshot& status)
{
    if (canvas.getBuffer() == nullptr) return false;
    
    // Black background
    canvas.fillScreen(0);

    // White text
    canvas.setTextColor(1);
    canvas.setFont(nullptr);
    canvas.setTextSize(2);
    canvas.setTextWrap(false);

    DrawSignal(status);

    // Last successful dashboard JSON check
    char lastCheck[6] = "--:--";

    if (status.lastDashboardCheck > 0)
    {
        tm timeInfo = {};

        if (localtime_r(&status.lastDashboardCheck, &timeInfo))
        {
            strftime(lastCheck, sizeof(lastCheck), "%H:%M", &timeInfo);
        }
    }

    canvas.setCursor(28, 4);
    canvas.print(lastCheck);

    return true;
}

void StatusBarRenderer::DrawSignal(const DiagnosticSnapshot& status)
{
    if (!status.wifiConnected)
    {
        canvas.drawLine(3, 5, 19, 19, 1);
        canvas.drawLine(19, 5, 3, 19, 1);
        return;
    }

    uint8_t bars = 1;

    if (status.rssi >= -85) bars = 2;
    if (status.rssi >= -75) bars = 3;
    if (status.rssi >= -65) bars = 4;

    for (uint8_t i = 0; i < 4; i++)
    {
        const int16_t height = 4 + i * 4;
        const int16_t x = 2 + i * 5;
        const int16_t y = 20 - height;

        if (i < bars) canvas.fillRect(x, y, 4, height, 1);
        else canvas.drawRect(x, y, 4, height, 1);
    }
}