#include "DiagnosticsManager.h"

#include "NetworkManager.h"
#include "DisplayManager.h"
#include "DeviceContext.h"
#include "ClockManager.h"
#include "config.h"

#include <esp_system.h>
#include <esp_timer.h>

void DiagnosticsManager::Begin()
{
    snapshot.resetReason = static_cast<int>(esp_reset_reason());

    snapshot.freeHeap = ESP.getFreeHeap();
    snapshot.minFreeHeap = ESP.getMinFreeHeap();

    Serial.println("[DIAG] Diagnostics initialized");

    Serial.printf("[DIAG] Reset reason: %d\n", snapshot.resetReason);
}

void DiagnosticsManager::Update(NetworkManager& network, const DisplayManager& display, const DeviceContext& context)
{
    const uint32_t now = millis();

    const bool connected = network.IsConnected();
    const bool connectionChanged = snapshot.wifiConnected != connected;

    if (snapshot.wifiConnected && !connected) snapshot.wifiDisconnects++;
    

    snapshot.wifiConnected = connected;
    snapshot.dnsConfigured = connected && network.IsDNSConfigured();

    snapshot.clockValid = ClockManager::IsTimeValid();
    snapshot.refreshAllowed = display.CanRefresh();
    snapshot.uptimeSeconds = esp_timer_get_time() / 1000000ULL;

    snapshot.lastDashboardCheck = context.lastDashboardCheck;
    snapshot.lastSettingsCheck = context.lastSettingsCheck;
    snapshot.lastRefreshEpoch = display.GetLastRefreshEpoch();

    if (snapshot.state != context.state)
    {
        Serial.printf("[STATE] %u -> %u\n", static_cast<unsigned>(snapshot.state), static_cast<unsigned>(context.state));
        snapshot.state = context.state;
    }

    if (connectionChanged || now - lastSampleTime >= Config::DiagnosticsSampleIntervalMs)
    {
        lastSampleTime = now;

        snapshot.ip = connected ? network.GetIP() : IPAddress(0, 0, 0, 0);

        snapshot.dns = connected ? network.GetDNS() : IPAddress(0, 0, 0, 0);

        snapshot.rssi = connected ? network.GetRSSI() : 0;

        snapshot.freeHeap = ESP.getFreeHeap();
        snapshot.minFreeHeap = ESP.getMinFreeHeap();
    }

    PanelError candidate = PanelError::None;

    if (!snapshot.wifiConnected)
    {
        candidate = PanelError::WiFi;
    }
    else if (!snapshot.dnsConfigured)
    {
        candidate = PanelError::DNS;
    }
    else if (!snapshot.clockValid)
    {
        candidate = PanelError::NTP;
    }

    if (candidate != infrastructureCandidate)
    {
        infrastructureCandidate = candidate;
        infrastructureCandidateSince = now;

        infrastructureError = PanelError::None;
    }

    if (candidate != PanelError::None && now - infrastructureCandidateSince >= Config::DiagnosticsFaultDelayMs)
    {
        infrastructureError = candidate;
    }

    UpdateActiveError();

    if (now - lastLogTime >= Config::DiagnosticsLogIntervalMs)
    {
        lastLogTime = now;
        PrintStatus();
    }
}

void DiagnosticsManager::UpdateActiveError()
{
    const PanelError error =
        infrastructureCandidate != PanelError::None
        ? infrastructureError
        : snapshot.operationError;

    if (snapshot.activeError == error) return;

    snapshot.activeError = error;

    if (error == PanelError::None)
    {
        Serial.println("[DIAG] No confirmed active error");
    }
    else
    {
        Serial.printf(
            "[DIAG] Active error: E%02u\n",
            static_cast<unsigned>(error)
        );
    }
}

void DiagnosticsManager::RecordOperationFailure(PanelError error)
{
    if (error == PanelError::None)
    {
        error = PanelError::Internal;
    }

    snapshot.failedOperations++;
    snapshot.operationError = error;

    lastOperationErrorTime = millis();

    UpdateActiveError();
}

void DiagnosticsManager::RecordOperationSuccess(bool clearError)
{
    snapshot.successfulOperations++;

    if (snapshot.clockValid) snapshot.lastSuccessfulOperation = ClockManager::GetCurrentTimeEpoch();
    
    if (clearError) snapshot.operationError = PanelError::None;
    
    UpdateActiveError();
}

bool DiagnosticsManager::CanRetryOperation() const
{
    if (snapshot.operationError == PanelError::None) return true;
    if (snapshot.operationError == PanelError::Internal) return false;
    return millis() - lastOperationErrorTime >= Config::ErrorRetryIntervalMs;
}

PanelError DiagnosticsManager::GetActiveError() const
{
    return snapshot.activeError;
}

PanelError DiagnosticsManager::GetOperationError() const
{
    return snapshot.operationError;
}

PanelError DiagnosticsManager::GetDisplayedError() const
{
    return snapshot.displayedError;
}

void DiagnosticsManager::MarkErrorDisplayed(PanelError error)
{
    snapshot.displayedError = error;
}

void DiagnosticsManager::MarkNormalDisplay()
{
    snapshot.displayedError = PanelError::None;
}

const DiagnosticSnapshot& DiagnosticsManager::GetSnapshot() const
{
    return snapshot;
}

DiagnosticErrorInfo DiagnosticsManager::DescribeError(
    PanelError error)
{
    switch (error)
    {
        case PanelError::None:
            return {"SYSTEM OK", ""};

        case PanelError::WiFi:
            return {
                "E01 WIFI DISCONNECTED",
                "Check router. Auto reconnect active."
            };

        case PanelError::DNS:
            return {
                "E02 DNS NOT CONFIGURED",
                "Check AdGuard Home configuration."
            };

        case PanelError::NTP:
            return {
                "E03 TIME NOT SYNCHRONIZED",
                "Check NTP server availability."
            };

        case PanelError::HTTP:
            return {
                "E04 HTTP SERVER UNAVAILABLE",
                "Check dashboard.rpi and web server."
            };

        case PanelError::JSON:
            return {
                "E05 INVALID JSON",
                "Check dashboard.json or settings.json."
            };

        case PanelError::BinaryFile:
            return {
                "E06 INVALID BINARY FILE",
                "Check framebuffer size and checksum."
            };

        default:
            return {
                "E99 INTERNAL ERROR",
                "Check Serial logs or use OTA."
            };
    }
}

void DiagnosticsManager::PrintStatus() const
{
    Serial.println("\n===== DIAGNOSTICS =====");

    Serial.printf("Uptime: %llu s\n", (unsigned long long)snapshot.uptimeSeconds);

    Serial.printf("WiFi: %s\n", snapshot.wifiConnected ? "OK" : "OFFLINE");

    Serial.print("IP: ");
    Serial.println(snapshot.ip);

    Serial.print("DNS: ");
    Serial.println(snapshot.dns);

    if (snapshot.wifiConnected) Serial.printf("RSSI: %ld dBm\n", (long)snapshot.rssi);

    Serial.printf("WiFi disconnects: %lu\n", (unsigned long)snapshot.wifiDisconnects);
    Serial.printf("Free heap: %lu B\n", (unsigned long)snapshot.freeHeap);
    Serial.printf("Minimum heap: %lu B\n",(unsigned long)snapshot.minFreeHeap);
    Serial.printf("Operations OK: %lu\n", (unsigned long)snapshot.successfulOperations);
    Serial.printf("Operations failed: %lu\n", (unsigned long)snapshot.failedOperations);
    Serial.printf("Active error: E%02u\n", static_cast<unsigned>(snapshot.activeError));
    Serial.printf("Display refresh allowed: %s\n", snapshot.refreshAllowed ? "YES" : "NO");
    Serial.println("=======================\n");
}