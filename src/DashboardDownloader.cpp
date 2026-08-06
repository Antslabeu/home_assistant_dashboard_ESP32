#include "DashboardDownloader.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include "config.h"

bool DashboardDownloader::DownloadJson(String& json)
{
    std::vector<uint8_t> downloadedData;

    const bool success = DownloadFile(
        Config::DashboardJsonUrl,
        "application/json",
        0,
        Config::DashboardJsonMaximumSize,
        downloadedData
    );

    if (!success)
    {
        json = "";
        return false;
    }

    json = "";

    if (!downloadedData.empty())
    {
        json.reserve(downloadedData.size() + 1);
        for (const uint8_t byte : downloadedData) json += static_cast<char>(byte);
    }

    return true;
}

bool DashboardDownloader::DownloadSettings(String& json)
{
    std::vector<uint8_t> downloadedData;

    const bool success = DownloadFile(
        Config::DashboardSettingsUrl,
        "application/json",
        0,
        Config::DashboardJsonMaximumSize,
        downloadedData
    );

    if (!success)
    {
        json = "";
        return false;
    }

    json = "";

    if (!downloadedData.empty())
    {
        json.reserve(downloadedData.size() + 1);
        for (const uint8_t byte : downloadedData) json += static_cast<char>(byte);
    }

    return true;
}

bool DashboardDownloader::DownloadBin(std::vector<uint8_t>& binaryData)
{
    const bool success = DownloadFile(
        Config::DashboardBinUrl,
        "application/octet-stream",
        Config::DashboardBinarySize,
        Config::DashboardBinarySize,
        binaryData
    );

    if (!success)
    {
        binaryData.clear();
        return false;
    }

    return true;
}

bool DashboardDownloader::DownloadNighthBin(std::vector<uint8_t>& binaryData)
{
    const bool success = DownloadFile(
        Config::NightModeBinUrl,
        "application/octet-stream",
        Config::NightModeBinarySize,
        Config::NightModeBinarySize,
        binaryData
    );

    if (!success)
    {
        binaryData.clear();
        return false;
    }

    return true;
}

bool DashboardDownloader::DownloadFile(
    const char* url,
    const char* expectedContentType,
    const size_t expectedSize,
    const size_t maximumSize,
    std::vector<uint8_t>& output
)
{
    output.clear();

    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("Download failed: Wi-Fi is not connected.");
        return false;
    }

    WiFiClient client;
    HTTPClient http;

    http.setConnectTimeout(Config::HttpConnectionTimeoutMs);
    http.setTimeout(Config::HttpReadTimeoutMs);

    if (!http.begin(client, url))
    {
        Serial.println("Download failed: HTTP client initialization failed.");
        return false;
    }

    const char* headerKeys[] = { "Content-Type" };
    http.collectHeaders(headerKeys, sizeof(headerKeys) / sizeof(headerKeys[0]));

    const int httpStatusCode = http.GET();

    if (httpStatusCode != HTTP_CODE_OK)
    {
        Serial.print("Download failed. HTTP status: ");
        Serial.println(httpStatusCode);

        http.end();
        return false;
    }

    const String contentType = http.header("Content-Type");

    if (!contentType.startsWith(expectedContentType))
    {
        Serial.print("Download failed: expected Content-Type ");
        Serial.print(expectedContentType);
        Serial.print(", received ");
        Serial.println(contentType);

        http.end();
        return false;
    }

    const int contentLength = http.getSize();

    if (contentLength <= 0)
    {
        Serial.println(
            "Download failed: missing or invalid Content-Length."
        );

        http.end();
        return false;
    }

    const size_t fileSize = static_cast<size_t>(contentLength);

    if (expectedSize > 0 && fileSize != expectedSize)
    {
        Serial.print("Download failed: expected ");
        Serial.print(expectedSize);
        Serial.print(" bytes, received ");
        Serial.print(fileSize);
        Serial.println(" bytes.");

        http.end();
        return false;
    }

    if (maximumSize > 0 && fileSize > maximumSize)
    {
        Serial.print("Download failed: file exceeds maximum size of ");
        Serial.print(maximumSize);
        Serial.println(" bytes.");

        http.end();
        return false;
    }

    try
    {
        output.resize(fileSize);
    }
    catch (...)
    {
        Serial.println(
            "Download failed: could not allocate memory."
        );

        output.clear();
        http.end();
        return false;
    }

    WiFiClient* stream = http.getStreamPtr();

    if (stream == nullptr)
    {
        Serial.println("Download failed: response stream is unavailable.");

        output.clear();
        http.end();
        return false;
    }

    size_t totalBytesRead = 0;
    uint32_t lastDataTime = millis();

    while (totalBytesRead < fileSize)
    {
        const size_t availableBytes = stream->available();

        if (availableBytes > 0)
        {
            const size_t remainingBytes = fileSize - totalBytesRead;

            const size_t bytesToRead = min(
                min(availableBytes, remainingBytes),
                Config::ReadBufferSize
            );

            const size_t bytesRead = stream->readBytes(
                output.data() + totalBytesRead,
                bytesToRead
            );

            if (bytesRead == 0)
            {
                Serial.println(
                    "Download failed: stream returned no data."
                );

                output.clear();
                http.end();
                return false;
            }

            totalBytesRead += bytesRead;
            lastDataTime = millis();
        }
        else
        {
            if (millis() - lastDataTime >= Config::HttpReadTimeoutMs)
            {
                Serial.println(
                    "Download failed: response read timeout."
                );

                output.clear();
                http.end();
                return false;
            }

            delay(1);
        }
    }

    http.end();

    if (totalBytesRead != fileSize)
    {
        Serial.print("Download failed: read ");
        Serial.print(totalBytesRead);
        Serial.print(" of ");
        Serial.print(fileSize);
        Serial.println(" bytes.");

        output.clear();
        return false;
    }

    return true;
}

bool DashboardDownloader::ParseDashboardJson(const String& json, String& sha256, size_t& size) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, json);
    if (error)
    {
        Serial.print("JSON parse failed: ");
        Serial.println(error.c_str());
        return false;
    }

    sha256 = doc["sha256"].as<String>();
    size = doc["size"].as<size_t>();
    return true;
}

bool DashboardDownloader::ParseDashboardSettings(const String& json, uint8_t& nightmodeStart, uint8_t& nightmodeEnd)
{
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, json);
    if (error)
    {
        Serial.print("JSON parse failed: ");
        Serial.println(error.c_str());
        return false;
    }
    nightmodeStart = doc["nightModeStart"].as<uint8_t>();
    nightmodeEnd = doc["nightModeEnd"].as<uint8_t>();
    return true;
}