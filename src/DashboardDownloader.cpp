#include "DashboardDownloader.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include <WiFiClientSecure.h>

#include <mbedtls/md.h>
#include <ctype.h>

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

bool DashboardDownloader::DownloadBin(std::vector<uint8_t>& binaryData, const String& expectedSha)
{
    if (!DownloadFile(
        Config::DashboardBinUrl,
        "application/octet-stream",
        Config::DashboardBinarySize,
        Config::DashboardBinarySize,
        binaryData))
    {
        return false;
    }

    const mbedtls_md_info_t* mdInfo = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);

    unsigned char hash[32];

    if (mdInfo == nullptr || mbedtls_md(mdInfo, binaryData.data(), binaryData.size(), hash) != 0)
    {
        binaryData.clear();
        return Fail(PanelError::Internal, "SHA256 calculation failed");
    }

    char calculatedSha[65] = {};

    for (size_t i = 0; i < 32; i++) snprintf(calculatedSha + i * 2, 3, "%02x", static_cast<unsigned>(hash[i]));
    

    if (expectedSha != calculatedSha)
    {
        binaryData.clear();

        return Fail(PanelError::BinaryFile, "SHA256 mismatch");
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

bool DashboardDownloader::Fail(PanelError error, const char* reason)
{
    lastError = error;
    Serial.printf("[Downloader] E%02u: %s\n", static_cast<unsigned>(error), reason);
    return false;
}

bool DashboardDownloader::DownloadFile(
    const char* url,
    const char* expectedContentType,
    const size_t expectedSize,
    const size_t maximumSize,
    std::vector<uint8_t>& output)
{
    lastError = PanelError::None;
    output.clear();

    const PanelError fileError = expectedSize > 0 ? PanelError::BinaryFile : PanelError::JSON;

    if (WiFi.status() != WL_CONNECTED) return Fail(PanelError::HTTP, "WiFi disconnected");

    WiFiClientSecure client;
    client.setCACert(Config::CaddyRootCA);
    HTTPClient http;

    auto fail = [&](PanelError error, const char* reason)
    {
        output.clear();
        http.end();

        return Fail(error, reason);
    };

    http.setConnectTimeout(Config::HttpConnectionTimeoutMs);
    http.setTimeout(Config::HttpReadTimeoutMs);

    if (!http.begin(client, url))
    {
        return fail(PanelError::HTTP, "HTTP initialization failed");
    }

    const char* headers[] = {"Content-Type"};

    http.collectHeaders(headers, 1);

    const int status = http.GET();

    if (status != HTTP_CODE_OK)
    {
        Serial.printf("[HTTP] Status: %d\n", status);
        return fail(PanelError::HTTP, "Invalid HTTP response");
    }

    if (!http.header("Content-Type").startsWith(expectedContentType)) return fail(fileError, "Invalid Content-Type");
    

    const int contentLength = http.getSize();

    if (contentLength <= 0) return fail(fileError, "Invalid Content-Length");
    

    const size_t fileSize = static_cast<size_t>(contentLength);

    if (expectedSize > 0 && fileSize != expectedSize) return fail(fileError, "Unexpected file size");
    if (maximumSize > 0 && fileSize > maximumSize) return fail(fileError, "Maximum file size exceeded");
    

    try
    {
        output.resize(fileSize);
    }
    catch (...)
    {
        return fail(PanelError::Internal, "Memory allocation failed");
    }

    auto* stream = http.getStreamPtr();

    if (stream == nullptr) return fail(PanelError::HTTP, "Response stream unavailable");
    

    size_t totalBytesRead = 0;
    uint32_t lastDataTime = millis();

    while (totalBytesRead < fileSize)
    {
        int available = stream->available();

        if (available > 0)
        {
            const size_t remaining = fileSize - totalBytesRead;

            const size_t bytesToRead = min(
                min(static_cast<size_t>(available), remaining),
                Config::ReadBufferSize
            );

            const size_t bytesRead = stream->readBytes(output.data() + totalBytesRead, bytesToRead);

            if (bytesRead == 0) return fail(PanelError::HTTP, "Stream read failed");

            totalBytesRead += bytesRead;
            lastDataTime = millis();
        }
        else
        {
            if (!http.connected() || millis() - lastDataTime >= Config::HttpReadTimeoutMs) return fail(PanelError::HTTP, "Incomplete response or timeout");
            delay(1);
        }
    }

    http.end();

    return true;
}

bool DashboardDownloader::ParseDashboardJson(const String& json, String& sha256, size_t& size)
{
    lastError = PanelError::None;
    JsonDocument doc;

    if (deserializeJson(doc, json)) return Fail(PanelError::JSON, "Dashboard JSON parsing failed");

    if (!doc["sha256"].is<const char*>() || !doc["size"].is<size_t>()) return Fail(PanelError::JSON, "Missing or invalid required fields");

    String parsedSha = doc["sha256"].as<String>();

    if (parsedSha.length() != 64) return Fail(PanelError::JSON, "Invalid SHA256 length");
    

    for (size_t i = 0; i < parsedSha.length(); i++)
    {
        if (!isxdigit(static_cast<unsigned char>(parsedSha[i]))) return Fail(PanelError::JSON, "Invalid SHA256 characters");
    }

    size_t parsedSize = doc["size"].as<size_t>();

    if (parsedSize != Config::DashboardBinarySize) return Fail(PanelError::JSON, "Invalid framebuffer size in metadata");
    
    parsedSha.toLowerCase();

    sha256 = parsedSha;
    size = parsedSize;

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