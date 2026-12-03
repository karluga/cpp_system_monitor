#define WIN32_LEAN_AND_MEAN // Fix for namespace std
#include <windows.h>
#include <iostream>

#include "SystemMonitor.h"

using namespace std;

// Helper function to convert Windows FILETIME structure to a simple int tick count
static int fileTimeToTicks(const FILETIME& ft) {
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    cout << (int)uli.QuadPart << endl;
    return (int)uli.QuadPart;
}

// Helper function to shift all elements left
static void pushToHistory(float historyArray[], int& count, float newValue, int historySize) {
    if (count > historySize) {
        count = historySize;
    }

    if (count < historySize) {
        historyArray[count] = newValue;
        count++;
    }
    else {
        for (int i = 0; i < historySize - 1; i++) {
            historyArray[i] = historyArray[i + 1];
        }
        historyArray[historySize - 1] = newValue;
    }
}

SystemMonitor::SystemMonitor() {
    m_coreCount = 0;
    m_architecture = "Unknown";
    m_cpuUsage = 0.0;
    m_uptimeSeconds = 0;
    m_prevIdleTicks = 0;
    m_prevTotalTicks = 0;
    m_cpuHistoryCount = 0;
    m_memoryHistoryCount = 0;
    // FOR DEMO: Force ImGui to plot all 50 slots immediately
    m_cpuHistoryCount = MAX_CAPACITY;
    m_memoryHistoryCount = MAX_CAPACITY;
    readHardwareInfo();
    update();
}

void SystemMonitor::readHardwareInfo() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    m_coreCount = (int)sysInfo.dwNumberOfProcessors;

    switch (sysInfo.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_AMD64:
        m_architecture = "x86_64 (64-bit)";
        break;
    case PROCESSOR_ARCHITECTURE_INTEL:
        m_architecture = "x86 (32-bit)";
        break;
    case PROCESSOR_ARCHITECTURE_ARM64:
        m_architecture = "ARM64";
        break;
    default:
        m_architecture = "Standard Architecture";
        break;
    }
}

void SystemMonitor::update() {
    calculateCpuUsage();
    readMemoryInfo();
    calculateUptime();
}

void SystemMonitor::calculateCpuUsage() {
    FILETIME idleTime, kernelTime, userTime;

    if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
        int idle = fileTimeToTicks(idleTime);
        int kernel = fileTimeToTicks(kernelTime);
        int user = fileTimeToTicks(userTime);
        int total = kernel + user;

        int idleDiff = idle - m_prevIdleTicks;
        int totalDiff = total - m_prevTotalTicks;

        if (totalDiff > 0) {
            m_cpuUsage = (1.0 - (double)idleDiff / (double)totalDiff) * 100.0;
            if (m_cpuUsage < 0.0) m_cpuUsage = 0.0;
            if (m_cpuUsage > 100.0) m_cpuUsage = 100.0;
        }

        m_prevIdleTicks = idle;
        m_prevTotalTicks = total;
    }

    pushToHistory(m_cpuHistory, m_cpuHistoryCount, (float)m_cpuUsage, historySize);
}

void SystemMonitor::readMemoryInfo() {
    MEMORYSTATUSEX memStatus;

    // Set the structure size
    memStatus.dwLength = sizeof(MEMORYSTATUSEX);

    if (GlobalMemoryStatusEx(&memStatus)) {

        // 1 KB = 1024 bytes.
        double bytesPerGB = 1024.0 * 1024.0 * 1024.0;

        m_memoryInfo.totalGB = (double)memStatus.ullTotalPhys / bytesPerGB;
        m_memoryInfo.freeGB = (double)memStatus.ullAvailPhys / bytesPerGB;
        m_memoryInfo.usedGB = m_memoryInfo.totalGB - m_memoryInfo.freeGB;

        // Windows already provides memory usage as a percentage (0-100).
        m_memoryInfo.usagePercent = (double)memStatus.dwMemoryLoad;
    }
    pushToHistory(m_memoryHistory, m_memoryHistoryCount, (float)m_memoryInfo.usagePercent, historySize);
}

void SystemMonitor::calculateUptime() {
    m_uptimeSeconds = (int)(GetTickCount64() / 1000);
}

double SystemMonitor::getCpuUsage() {
    return m_cpuUsage;
}

MemoryInfo SystemMonitor::getMemoryInfo() {
    return m_memoryInfo;
}

int SystemMonitor::getCoreCount() {
    return m_coreCount;
}

string SystemMonitor::getCpuArchitecture() {
    return m_architecture;
}

int SystemMonitor::getUptimeSeconds() {
    return m_uptimeSeconds;
}

string SystemMonitor::getFormattedUptime() {
    int hours = m_uptimeSeconds / 3600;
    int minutes = (m_uptimeSeconds % 3600) / 60;
    int seconds = m_uptimeSeconds % 60;

    return to_string(hours) + "h " +
        to_string(minutes) + "m " +
        to_string(seconds) + "s";
}

float* SystemMonitor::getCpuHistory() {
    return m_cpuHistory;
}

float* SystemMonitor::getMemoryHistory() {
    return m_memoryHistory;
}

int SystemMonitor::getCpuHistoryCount() {
    return m_cpuHistoryCount;
}

int SystemMonitor::getMemoryHistoryCount() {
    return m_memoryHistoryCount;
}
