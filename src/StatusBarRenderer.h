#pragma once

#include <Adafruit_GFX.h>
#include "DiagnosticsManager.h"

class StatusBarRenderer
{
public:
    static constexpr uint16_t X = 272;
    static constexpr uint16_t Y = 8;

    static constexpr uint16_t Width = 224;
    static constexpr uint16_t Height = 24;

    bool Render(const DiagnosticSnapshot& status);

    const uint8_t* GetBuffer() const
    {
        return canvas.getBuffer();
    }

private:
    GFXcanvas1 canvas{Width, Height};

    void DrawSignal(const DiagnosticSnapshot& status);
};