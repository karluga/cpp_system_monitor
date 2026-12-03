#include <string>

using namespace std;

struct MemoryInfo {
    double totalGB = 0.0;
    double usedGB = 0.0;
    double freeGB = 0.0;
    double usagePercent = 0.0;
};

class SystemMonitor {
public:
    static const int MAX_CAPACITY = 50; // Compile-time constant required for member array sizing
    int historySize = 30;               // Public instance variable (modifiable via ImGui slider)

    SystemMonitor();

    // Updates system metrics (CPU load, RAM usage, Uptime)
    void update();

    // Getters for metrics
    double getCpuUsage();
    MemoryInfo getMemoryInfo();
    int getCoreCount();
    string getCpuArchitecture();
    int getUptimeSeconds();
    string getFormattedUptime();

    // History arrays
    float* getCpuHistory();
    float* getMemoryHistory();
    int getCpuHistoryCount();
    int getMemoryHistoryCount();

private:
    int m_coreCount;
    string m_architecture;
    double m_cpuUsage;
    MemoryInfo m_memoryInfo;
    int m_uptimeSeconds;

    // Previous tick counts for CPU percentage calculation
    int m_prevIdleTicks;
    int m_prevTotalTicks;

    // Fixed-capacity float history arrays (zero-initialized)
    float m_cpuHistory[MAX_CAPACITY] = { 0.0f };
    float m_memoryHistory[MAX_CAPACITY] = { 0.0f };
    // DEMO
    // float m_cpuHistory[MAX_CAPACITY];
    // float m_memoryHistory[MAX_CAPACITY];

    int m_cpuHistoryCount;
    int m_memoryHistoryCount;

    void readHardwareInfo();
    void calculateCpuUsage();
    void readMemoryInfo();
    void calculateUptime();
};