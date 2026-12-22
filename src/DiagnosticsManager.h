#pragma once

#include <Arduino.h>
#include "states.h"

class NetworkManager;
class DisplayManager;
struct DeviceContext;

struct DiagnosticSnapshot
{
    bool wifiConnected = false;
    bool dnsConfigured = false;
    bool clockValid = false;
    bool refreshAllowed = false;

    IPAddress ip;
    IPAddress dns;

    int32_t rssi = 0;
    uint64_t uptimeSeconds = 0;

    uint32_t freeHeap = 0;
    uint32_t minFreeHeap = 0;

    uint32_t wifiDisconnects = 0;
    uint32_t successfulOperations = 0;
    uint32_t failedOperations = 0;

    int resetReason = 0;

    time_t lastDashboardCheck = 0;
    time_t lastSettingsCheck = 0;
    time_t lastSuccessfulOperation = 0;

    uint64_t lastRefreshEpoch = 0;

    DeviceState state = DeviceState::CheckingTime;

    PanelError activeError = PanelError::None;
    PanelError operationError = PanelError::None;
    PanelError displayedError = PanelError::None;
};

struct DiagnosticErrorInfo
{
    const char* message;
    const char* troubleshooting;
};

class DiagnosticsManager
{
public:
    void Begin();

    void Update(
        NetworkManager& network,
        const DisplayManager& display,
        const DeviceContext& context
    );

    void RecordOperationFailure(PanelError error);
    void RecordOperationSuccess(bool clearError = true);

    bool CanRetryOperation() const;

    PanelError GetActiveError() const;
    PanelError GetOperationError() const;
    PanelError GetDisplayedError() const;

    void MarkErrorDisplayed(PanelError error);
    void MarkNormalDisplay();

    const DiagnosticSnapshot& GetSnapshot() const;

    static DiagnosticErrorInfo DescribeError(PanelError error);

    void PrintStatus() const;

private:
    DiagnosticSnapshot snapshot;

    PanelError infrastructureCandidate = PanelError::None;
    PanelError infrastructureError = PanelError::None;

    uint32_t infrastructureCandidateSince = 0;
    uint32_t lastOperationErrorTime = 0;
    uint32_t lastSampleTime = 0;
    uint32_t lastLogTime = 0;

    void UpdateActiveError();
};