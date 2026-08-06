# Home Assistant E-Paper Dashboard

A low-power ESP32-based e-paper dashboard for Home Assistant.

The Raspberry Pi renders the dashboard, while the ESP32 is responsible only for downloading and displaying it.

---

## Features

- 📶 Automatic Wi-Fi connection
- 🕒 NTP time synchronization
- 🖼 Download dashboard from Raspberry Pi
- 🔄 Refresh only when dashboard content changes (SHA-256)
- 🌙 Automatic night mode
- ⚡ Ultra-low power e-paper display
- 🔁 OTA firmware updates
- 🧩 Modular architecture

---

## Hardware

- ESP32-C3 Zero
- Waveshare 7.5" e-Paper Display (800×480)
- Raspberry Pi (dashboard renderer)

---

## Project Architecture

```text
                Raspberry Pi
        ┌────────────────────────┐
        │ Dashboard Generator    │
        │                        │
        │ dashboard.bin          │
        │ nightmode.bin          │
        │ dashboard.json         │
        │ settings.json          │
        └──────────┬─────────────┘
                   │ HTTP
                   ▼
        ┌────────────────────────┐
        │ ESP32-C3               │
        │                        │
        │ Wi-Fi                  │
        │ NTP                    │
        │ OTA                    │
        │ Dashboard Downloader   │
        │ Display Manager        │
        └──────────┬─────────────┘
                   │ SPI
                   ▼
        ┌────────────────────────┐
        │ Waveshare 7.5" E-Paper │
        └────────────────────────┘
```

---

## Project Structure

```text
src/
│
├── main.cpp
├── config.h
|
├── DeviceContext.h
├── states.h
│
├── NetworkManager.*
├── Helper.*
├── ClockManager.*
├── TemperatureManager.*
├── DashboardDownloader.*
├── DisplayManager.*
├── OTAManager.*
```

---

## Device States

```cpp
enum class DeviceState
{
    CheckingDashboard,
    DownloadingDashboard,
    DownloadingNighmodeBin,
    UpdatingDisplay,
    CheckingTime,
    DownloadingSettings,
    Error
};
```

---

## Dashboard Files

### dashboard.bin and nightmode.bin

Raw 1-bit framebuffer.

```
Resolution: 800 × 480

Format:
1 bit / pixel

Size:
48000 bytes
```

---

### dashboard.json

Example:

```json
{
    "generated": "2026-08-03 21:17:49",
    "sha256": "ce4948655c4a7c6fb0d09e20ad7e3593e44e98139b6fddc7decc5452a235ee87",
    "size": 48000
}
```

The ESP32 downloads a new dashboard only when the SHA-256 hash changes.

---

### settings.json

Example:

```json
{
    "nightModeStart": 23,
    "nightModeEnd": 5
}
```

This file allows changing runtime settings without rebuilding the firmware.

---

## Build

The project uses PlatformIO.

### USB

```bash
pio run -e esp32-c3-devkitm-1 -t upload
```

### OTA

```bash
pio run -e esp32-c3-devkitm-1-ota -t upload
```

---

## OTA Setup

Create an environment variable containing the OTA password.

### macOS / Linux

```bash
export ESP32_OTA_PASSWORD="your_password"
```

To make it persistent, add it to your shell configuration:

```bash
echo 'export ESP32_OTA_PASSWORD="your_password"' >> ~/.zshrc
source ~/.zshrc
```

PlatformIO reads environment variables directly from `platformio.ini`, so the password never needs to be committed to Git.  [oai_citation:0‡PlatformIO Docs](https://docs.platformio.org/en/latest/envvars.html?utm_source=chatgpt.com)

---

## Libraries

- Arduino Framework
- ArduinoJson
- GxEPD2
- Adafruit GFX Library
- Adafruit AHTX0

---

## Future Improvements

- Indoor temperature sensor
- Partial display refresh
- Battery-powered operation
- Automatic firmware updates
- Remote diagnostics

---

## License

MIT