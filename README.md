# Course Work Documentation: C++ System Monitor

**GUI Library**: Dear ImGui + GLFW + OpenGL3  
**Target Platform**: Windows  
**Language Standard**: C++17

---

## 1. Description of the Program

### General Description

The **C++ System Monitor** is a desktop application that displays real-time hardware and performance information about your Windows computer. It uses an interactive graphical user interface built with **Dear ImGui**, **GLFW**, and **OpenGL3**.

The application reads live data directly from Windows system APIs to show:

- Hardware specs (CPU core count, processor architecture, and system uptime).
- Animated progress bars showing current CPU and RAM memory usage percentages.
- Scrolling history line graphs that show CPU and RAM trends over time.
- Settings sliders to adjust font scale (1.0x - 3.0x), refresh speed (0.2s - 5.0s), and history graph length (5 - 50 samples).
- A checkbox to open the official Dear ImGui demo window.

![C++ System Monitor Application](images/app.png)

### Project Structure

```text
cpp_system_monitor/
├── CMakeLists.txt           # Build configuration file for CMake
├── README.md                # Documentation
├── images/
├── include/
│   └── SystemMonitor.h      # Header file declaring SystemMonitor class and MemoryInfo struct
└── src/
    ├── SystemMonitor.cpp    # Windows API data reading implementation
    └── main.cpp             # Main program loop, window creation, and UI drawing
```

---

### Description of Function Blocks

The backend system logic is organized inside the `SystemMonitor` class (`SystemMonitor.h` and `SystemMonitor.cpp`). Here is how its function blocks work:

#### 1. `SystemMonitor::SystemMonitor()` (Constructor)

- Initializes member variables (`m_coreCount`, `m_architecture`, `m_cpuUsage`, `m_uptimeSeconds`, `m_cpuHistoryCount`, `m_memoryHistoryCount`).
- Calls `readHardwareInfo()` once on startup to read static hardware specs.
- Calls `update()` once on startup to capture initial baseline readings for frame 1.

#### 2. `readHardwareInfo()`

- Calls `GetSystemInfo()` from the Windows Win32 API.
- Reads processor core count (`sysInfo.dwNumberOfProcessors`) and processor architecture (`x86_64`, `x86`, or `ARM64`).

#### 3. `calculateCpuUsage()` — Step-by-Step CPU Load Calculation

##### Step A: Windows measures time, not percentages

Windows provides three cumulative time counters through `GetSystemTimes()`:

- `idleTime` — time the CPU spent doing nothing.
- `kernelTime` — time spent running Windows system tasks.
- `userTime` — time spent running user programs.

These counters grow continuously over time. For example, imagine Windows reports:

| Category   | First Reading | Second Reading |
| :--------- | :------------ | :------------- |
| **Idle**   | 100 ticks     | 160 ticks      |
| **Kernel** | 200 ticks     | 260 ticks      |
| **User**   | 100 ticks     | 180 ticks      |

Instead of looking at total lifetime numbers, we look at the difference (delta) between two consecutive readings.

##### Step B: Calculate the difference (delta)

In the code:

```cpp
int idleDiff = idle - m_prevIdleTicks;
int totalDiff = total - m_prevTotalTicks;
```

Using the example values:

- **Idle difference**: $160 - 100 = 60$
- **Kernel difference**: $260 - 200 = 60$
- **User difference**: $180 - 100 = 80$
- **Total CPU time difference**: $(260 + 180) - (200 + 100) = 140$
- **Idle time difference**: $60$

During that interval, the CPU accumulated 140 total units of time, of which 60 were idle.

##### Step C: Calculate CPU usage percentage

In the code:

```cpp
m_cpuUsage = (1.0 - (double)idleDiff / (double)totalDiff) * 100.0;
```

Substituting the numbers:
$$\left(1 - \frac{60}{140}\right) \times 100 = (1 - 0.4286) \times 100 = 57.14\%$$

The CPU was busy approximately **57.14%** of the measured time interval. `m_cpuUsage` is then saved into `m_cpuHistory` (shifting elements left when full).

##### Step D: Combining 64-bit Windows FileTime Ticks (`fileTimeToTicks()`)

```cpp
static int fileTimeToTicks(const FILETIME& ft) {
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return (int)uli.QuadPart;
}
```

Windows stores system time in a `FILETIME` structure consisting of two 32-bit parts (`dwLowDateTime` and `dwHighDateTime`). `ULARGE_INTEGER` combines these two parts into a single 64-bit integer (`uli.QuadPart`) before returning the tick count.

![FILETIME Structure](images/filetime%20structure.png)

#### 4. `readMemoryInfo()`

- Initializes `MEMORYSTATUSEX memStatus` with `dwLength = sizeof(MEMORYSTATUSEX)` (required by Windows API).
- Calls `GlobalMemoryStatusEx(&memStatus)` to get total and available RAM memory bytes.
- Converts raw bytes to Gigabytes (`bytesPerGB = 1024.0 * 1024.0 * 1024.0`) and calculates RAM load percentage.
- Saves the percentage into `m_memoryHistory` (shifting elements left when full).

![MEMORYSTATUSEX Structure](images/memory%20status%20extended%20sructure.png)

#### 5. `calculateUptime()`

- Calls `GetTickCount64()` to get total system uptime in milliseconds and converts it to seconds (`GetTickCount64() / 1000`).

#### 6. `getFormattedUptime()`

- Converts total uptime seconds into a human-readable string (`"Xh Ym Zs"`).

#### 7. `update()`

- Coordinator function executing `calculateCpuUsage()`, `readMemoryInfo()`, and `calculateUptime()` together.

---

## 2. Description of the Library Used

### 1. Dear ImGui (v1.91.8)

Dear ImGui is a lightweight user interface library for C++. It draws UI widgets (windows, buttons, progress bars, sliders, line graphs) directly inside the main program loop every frame.

### 2. GLFW (v3.4)

GLFW is an open-source library that creates the desktop application window, sets up the OpenGL graphics context, and handles user input (mouse clicks, keyboard presses, window resizing).

### 3. OpenGL3

OpenGL is the graphics rendering library that paints the visual UI geometry generated by Dear ImGui onto the application window.

### 4. Windows API (`kernel32`, `user32`)

The project calls standard Windows API functions (`GetSystemInfo`, `GetSystemTimes`, `GlobalMemoryStatusEx`, `GetTickCount64`) exported by `kernel32.lib` to read live hardware and performance numbers from the operating system.

### CMake Build Setup & VS Code Integration

```text
[ VS Code Editor ] ──> [ Extensions ] ──> [ System Compiler ]
                       • C/C++            • GCC (or Clang, MSVC)
                       • CMake Tools
```

Dependencies are automatically fetched, configured, and compiled statically via CMake's `FetchContent` module in `CMakeLists.txt`:

```cmake
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4)
FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.91.8)
FetchContent_MakeAvailable(glfw imgui)
```

---

## 3. Implementation of the Used Library in the Program

### Execution Frame Loop Diagram

_(Reference: [Dear ImGui Wiki - Getting Started](https://github.com/ocornut/imgui/wiki/Getting-Started))_

```text
┌─────────────────────────────────────────────────────────┐
│ 1. glfwPollEvents() (Handle Input / OS Messages)        │
└──────────────────────────┬──────────────────────────────┘
                           │
┌──────────────────────────▼──────────────────────────────┐
│ 2. Periodic Update Check (elapsed >= refreshInterval)   │
│    monitor.update() (Poll System Metrics)               │
└──────────────────────────┬──────────────────────────────┘
                           │
┌──────────────────────────▼──────────────────────────────┐
│ 3. ImGui::NewFrame() (Start ImGui UI Frame)             │
└──────────────────────────┬──────────────────────────────┘
                           │
┌──────────────────────────▼──────────────────────────────┐
│ 4. Build Dashboard UI (ProgressBars, PlotLines, Slider) │
└──────────────────────────┬──────────────────────────────┘
                           │
┌──────────────────────────▼──────────────────────────────┐
│ 5. ImGui::Render() & OpenGL Draw Call (glClear)         │
└──────────────────────────┬──────────────────────────────┘
                           │
┌──────────────────────────▼──────────────────────────────┐
│ 6. glfwSwapBuffers(window) (Present Frame to Screen)    │
└─────────────────────────────────────────────────────────┘
```

### Code Example (`src/main.cpp`)

Below is a practical code example from `src/main.cpp` showing how GLFW, OpenGL3, and Dear ImGui are initialized, rendered inside a loop, and cleaned up:

```cpp
// 1. Initialize GLFW and create a window
glfwInit();
glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

GLFWwindow* window = glfwCreateWindow(750, 650, "C++ System Monitor (Dear ImGui)", nullptr, nullptr);
glfwMakeContextCurrent(window);
glfwSwapInterval(1); // Enable VSync for smooth 60 FPS

// 2. Initialize Dear ImGui
IMGUI_CHECKVERSION();
ImGui::CreateContext();
ImGui::StyleColorsDark();

// Adjust text size and padding
ImGuiIO& io = ImGui::GetIO();
io.FontGlobalScale = 1.5f;
ImGui::GetStyle().ScaleAllSizes(1.3f);

// Setup GLFW and OpenGL backends
ImGui_ImplGlfw_InitForOpenGL(window, true);
ImGui_ImplOpenGL3_Init("#version 130");

// 3. Main Loop
while (!glfwWindowShouldClose(window)) {
    glfwPollEvents(); // Handle input events

    // Periodically update system data based on user refresh speed setting
    clock_t now = clock();
    double elapsed = (double)(now - lastUpdateTime) / CLOCKS_PER_SEC;
    if (elapsed >= refreshIntervalSeconds) {
        monitor.update();
        lastUpdateTime = now;
    }

    // Start new ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Draw Dashboard Window
    ImGui::Begin("System Monitor Dashboard", nullptr, windowFlags);

    // Draw Progress Bar and Line Graph
    ImGui::ProgressBar((float)(cpu / 100.0), ImVec2(-1.0f, 0.0f), cpuText.c_str());
    ImGui::Text("CPU History:");
    ImGui::PlotLines("##CPUHistoryGraph", monitor.getCpuHistory(), monitor.getCpuHistoryCount(), 0, nullptr, 0.0f, 100.0f, ImVec2(-1.0f, 70.0f));

    // Draw Sliders & Controls
    ImGui::SliderFloat("Font Scale", &io.FontGlobalScale, 1.0f, 3.0f, "%.1fx");
    ImGui::SliderFloat("Refresh Speed (Seconds)", &refreshIntervalSeconds, 0.2f, 5.0f, "%.1f s");
    ImGui::SliderInt("History Graph Size", &monitor.historySize, 5, 50);
    ImGui::Checkbox("Show ImGui Demo Window", &showDemoWindow);

    ImGui::End();

    if (showDemoWindow) ImGui::ShowDemoWindow(&showDemoWindow);

    // Clear background and render ImGui on screen
    ImGui::Render();
    glViewport(0, 0, displayW, displayH);
    glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(window);
}

// 4. Cleanup on exit
ImGui_ImplOpenGL3_Shutdown();
ImGui_ImplGlfw_Shutdown();
ImGui::DestroyContext();
glfwDestroyWindow(window);
glfwTerminate();
```

---

## 4. Test Cases

#### Test 1: Opening the app and reading system info

- **Goal**: Make sure the application opens cleanly and displays CPU specs and uptime.
- **Action**: Run the executable `./SystemMonitor`.
- **Expected Result**:
  - Application window opens (750x650 pixels) with dark styling.
  - "System Information" header shows correct CPU core count (e.g. `8 cores`), architecture (`x86_64 (64-bit)`), and system uptime (`0h 0m 1s`).

#### Test 2: Live CPU and memory graph updates

- **Goal**: Make sure CPU and RAM progress bars and history graphs update smoothly.
- **Action**: Run the app and observe metrics over time under load.
- **Expected Result**:
  - CPU usage progress bar animates with live load percentage.
  - RAM section displays Used, Total, and Free GB.
  - History graphs update continuously without crashing or memory corruption.

#### Test 3: Changing settings with sliders and buttons

- **Goal**: Test Font Scale slider, Refresh Speed slider, History Size slider, and Manual Refresh button.
- **Action**:
  - Drag "Font Scale" slider to enlarge text.
  - Drag "Refresh Speed" slider to adjust update speed.
  - Drag "History Graph Size" slider from 30 to 10.
  - Click "Manual Refresh Now".
- **Expected Result**:
  - Text resizes instantly.
  - Metric refresh speed changes smoothly.
  - History graph resizes to 10 entries cleanly.
  - Manual Refresh button triggers an instant update.

#### Test 4: Opening the ImGui demo window

- **Goal**: Test the ImGui demo window checkbox.
- **Action**: Check "Show ImGui Demo Window".
- **Expected Result**: The official Dear ImGui demo window opens over the dashboard. Unchecking it closes the window.

---

### Difficulties Making the App

1. **Header Inclusion & `byte` Naming Conflict**:

   - _Problem_: Including `using namespace std;` in header files caused a naming conflict between C++'s `std::byte` and Windows API's `byte`, resulting in compilation errors.
   - _Solution_: Removed `using namespace std;` from header files, defined `WIN32_LEAN_AND_MEAN` before including `windows.h`, and included Windows headers before standard namespace imports in implementation files.

2. **Separating UI Frame Rate from Data Updates**:

   - _Problem_: Updating system information 60 times per second wastes CPU resources, especially when the displayed values do not change that quickly.
   - _Solution_: Separated the UI rendering from data collection. The UI continues running at 60 FPS, while system information is updated at a separate interval using `clock()` from `<ctime>`. A slider allows users to adjust the update interval between 0.2 and 5.0 seconds without affecting UI smoothness.

3. **Storing and Updating Graph History**:

   - _Why `float`?_: ImGui's `PlotLines` function works directly with `float` arrays. Storing graph data as `float` makes it easier to display values without additional conversions.
   - _Manual Shifting_: When the history array is full, a loop moves all values one position to the left, removing the oldest value and making room for the newest one.
   - _Why Fixed Arrays?_: Fixed arrays reserve their memory space when the application starts. Unlike dynamically growing arrays, they do not need to allocate new memory or resize when storing additional values. This makes them suitable for storing a limited amount of graph history.

4. **Why `MAX_CAPACITY` Uses `static const`**:

   - `static const int MAX_CAPACITY = 50;` defines a constant shared by the class. It tells the compiler how much space to reserve for the history arrays, ensuring their size is known before the application runs.

5. **Why Initializing Fixed Arrays Matters**:

   - Fixed arrays reserve all their memory slots immediately, even when they do not contain any real data yet. Without initialization, these slots could contain unpredictable values, causing unwanted spikes in the graphs when the application starts.
   - Initializing the arrays with `{0.0f}` ensures that all values start at zero, allowing the graphs to display a clean baseline until actual data is collected.

   ![Memory Array Zero-Initialization](images/memory.png)

6. **Formatting Decimal Numbers in ImGui Progress Bars**:

   - _Problem_: Displaying values with one decimal place in progress bars (e.g., `45.8% Load` or `8.4 GB / 16.0 GB`) was difficult using `std::to_string()`. Converting values to integers removed decimal precision, while using default floating-point formatting displayed too many decimal places.
   - _Solution_: Used `std::ostringstream` together with `std::fixed` and `std::setprecision(1)` from `<iomanip>`. This makes it possible to display numbers with exactly one decimal place before passing the text to ImGui.

---

## 5. AI Use

AI help was used in this project for:

1. **Creating the CMake Setup**: Configuring CMake's `FetchContent` module to fetch GLFW and Dear ImGui repositories, setting target options, and creating the `imgui_lib` target.
2. **Windows API Discovery**: Finding Win32 API functions (`GetSystemInfo`, `GetSystemTimes`, `GlobalMemoryStatusEx`, `GetTickCount64`), structure names (`MEMORYSTATUSEX`, `FILETIME`, `SYSTEM_INFO`), and linking system libraries (`kernel32`, `user32`).
3. **Formula for CPU usage %**
4. **UI Integration**: Setting up ImGui backends for GLFW and OpenGL3.
5. **Formatting documentation**
6. `fileTimeToTicks()` function.

---

## 6. Bibliography

1. **Dear ImGui Documentation**:  
   Cornut, Omar. _Dear ImGui: Bloat-free Immediate Mode Graphical User interface for C++_.  
   URL: [https://github.com/ocornut/imgui](https://github.com/ocornut/imgui)

2. **GLFW Library Documentation**:  
   Berglund, Camilla. _GLFW: An OpenGL application development library_.  
   URL: [https://www.glfw.org/documentation.html](https://www.glfw.org/documentation.html)

3. **Microsoft Win32 API Documentation**:  
   Microsoft Corporation. _System Information APIs (`GetSystemInfo`, `GetSystemTimes`, `GlobalMemoryStatusEx`, `GetTickCount64`)_.  
   URL: [https://learn.microsoft.com/en-us/windows/win32/api/](https://learn.microsoft.com/en-us/windows/win32/api/)  
   [FILETIME structure](https://learn.microsoft.com/en-us/windows/win32/api/minwinbase/ns-minwinbase-filetime) for `calculateCpuUsage()`
   [SYSTEM_INFO structure](https://learn.microsoft.com/en-us/windows/win32/api/sysinfoapi/ns-sysinfoapi-system_info) for `readHardwareInfo()`

---

## 7. Commented Program Code

Below are key excerpts from the project code with explanatory comments.

### Excerpt 1: `include/SystemMonitor.h` (Class Header)

```cpp
#include <string>

// Structure to hold memory stats
struct MemoryInfo {
    double totalGB = 0.0;       // Total RAM in Gigabytes
    double usedGB = 0.0;        // Used RAM in Gigabytes
    double freeGB = 0.0;        // Free RAM in Gigabytes
    double usagePercent = 0.0;  // RAM usage percentage
};

class SystemMonitor {
public:
    static const int MAX_CAPACITY = 50; // Compile-time constant required for member array sizing
    int historySize = 30;

    SystemMonitor(); // Constructor

    void update(); // Main update function

    // Getter functions
    double getCpuUsage();
    MemoryInfo getMemoryInfo();
    int getCoreCount();
    std::string getCpuArchitecture();
    int getUptimeSeconds();
    std::string getFormattedUptime();

    // Array getters for ImGui graphs
    float* getCpuHistory();
    float* getMemoryHistory();
    int getCpuHistoryCount();
    int getMemoryHistoryCount();

private:
    int m_coreCount;            // Number of CPU cores
    std::string m_architecture; // Architecture string (x86_64)
    double m_cpuUsage;          // Current CPU usage %
    MemoryInfo m_memoryInfo;    // Memory info struct
    int m_uptimeSeconds;        // System uptime in seconds

    int m_prevIdleTicks;        // Previous CPU idle ticks
    int m_prevTotalTicks;       // Previous CPU total ticks

    // Fixed float arrays zero-initialized in C++11 style
    float m_cpuHistory[MAX_CAPACITY] = {0.0f};
    float m_memoryHistory[MAX_CAPACITY] = {0.0f};
    int m_cpuHistoryCount;
    int m_memoryHistoryCount;

    void readHardwareInfo();  // Reads CPU cores and architecture
    void calculateCpuUsage(); // Calculates CPU load %
    void readMemoryInfo();    // Reads RAM stats
    void calculateUptime();   // Reads system uptime
};
```

### Excerpt 2: `src/SystemMonitor.cpp` (System Data Reading)

```cpp
#define WIN32_LEAN_AND_MEAN // Excludes extra Windows headers
#include <windows.h>
#include "SystemMonitor.h"

using namespace std;

// Helper to convert Windows FILETIME to an integer tick count
static int fileTimeToTicks(const FILETIME& ft) {
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;   // Copy low 32 bits
    uli.HighPart = ft.dwHighDateTime; // Copy high 32 bits
    return (int)uli.QuadPart;         // Return combined integer
}

// Constructor
SystemMonitor::SystemMonitor() {
    m_coreCount = 0;
    m_architecture = "Unknown";
    m_cpuUsage = 0.0;
    m_uptimeSeconds = 0;
    m_prevIdleTicks = 0;
    m_prevTotalTicks = 0;
    m_cpuHistoryCount = 0;
    m_memoryHistoryCount = 0;

    readHardwareInfo(); // Read core count and architecture on startup
    update();           // Read initial snapshot on startup
}

// Calculate CPU usage percentage
void SystemMonitor::calculateCpuUsage() {
    FILETIME idleTime, kernelTime, userTime;
    if (GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
        int idle = fileTimeToTicks(idleTime);
        int kernel = fileTimeToTicks(kernelTime);
        int user = fileTimeToTicks(userTime);
        int total = kernel + user;

        int idleDiff = idle - m_prevIdleTicks;    // Idle ticks since last update
        int totalDiff = total - m_prevTotalTicks; // Total ticks since last update

        if (totalDiff > 0) {
            // Formula: 100 * (1 - idle / total)
            m_cpuUsage = (1.0 - (double)idleDiff / (double)totalDiff) * 100.0;
            if (m_cpuUsage < 0.0) m_cpuUsage = 0.0;
            if (m_cpuUsage > 100.0) m_cpuUsage = 100.0;
        }

        m_prevIdleTicks = idle;   // Save idle ticks for next check
        m_prevTotalTicks = total; // Save total ticks for next check
    }

    pushToHistory(m_cpuHistory, m_cpuHistoryCount, (float)m_cpuUsage, historySize);
}
```

### Excerpt 3: `src/main.cpp` (Main Window & Render Loop)

```cpp
int main() {
    // Initialize GLFW
    if (!glfwInit()) return 1;

    // Create desktop window (750x650)
    GLFWwindow* window = glfwCreateWindow(750, 650, "C++ System Monitor (Dear ImGui)", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable VSync

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    // Scale font size and UI padding
    ImGuiIO& io = ImGui::GetIO();
    io.FontGlobalScale = 1.5f;
    ImGui::GetStyle().ScaleAllSizes(1.3f);

    // Setup GLFW and OpenGL backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    SystemMonitor monitor; // Create monitor object
    clock_t lastUpdateTime = clock();
    float refreshIntervalSeconds = 1.0f;
    bool showDemoWindow = false;

    // Main loop at device refresh rate
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents(); // Process input events

        // Poll Windows APIs when refresh interval elapses
        clock_t now = clock();
        double elapsed = (double)(now - lastUpdateTime) / CLOCKS_PER_SEC;
        if (elapsed >= refreshIntervalSeconds) {
            monitor.update();
            lastUpdateTime = now;
        }

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Fill window
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("System Monitor Dashboard", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);

        // Draw CPU usage progress bar and history graph
        double cpu = monitor.getCpuUsage();
        ImGui::ProgressBar((float)(cpu / 100.0), ImVec2(-1.0f, 0.0f));
        if (monitor.getCpuHistoryCount() > 0) {
            ImGui::Text("CPU History:");
            ImGui::PlotLines("##CPUHistoryGraph", monitor.getCpuHistory(), monitor.getCpuHistoryCount(), 0, nullptr, 0.0f, 100.0f, ImVec2(-1.0f, 70.0f));
        }

        // Draw sliders
        ImGui::SliderFloat("Font Scale", &io.FontGlobalScale, 1.0f, 3.0f, "%.1fx");
        ImGui::SliderFloat("Refresh Speed (Seconds)", &refreshIntervalSeconds, 0.2f, 5.0f, "%.1f s");
        ImGui::SliderInt("History Graph Size", &monitor.historySize, 5, 50);
        ImGui::Checkbox("Show ImGui Demo Window", &showDemoWindow);

        ImGui::End();

        if (showDemoWindow) ImGui::ShowDemoWindow(&showDemoWindow);

        // Clear screen and draw UI (60 FPS)
        ImGui::Render();
        glViewport(0, 0, 750, 650);
        glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
```
