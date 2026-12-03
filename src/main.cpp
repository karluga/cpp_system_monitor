#include "SystemMonitor.h"

// Dear ImGui core and backend headers
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

// GLFW for windowing and OpenGL context creation
#include <GLFW/glfw3.h>

#include <iostream>
#include <ctime>
#include <sstream>
#include <iomanip>

using namespace std;

// Global color definitions for UI rendering
const ImVec4 BLUE = ImVec4(0.2f, 0.8f, 1.0f, 1.0f);

int main() {
    // -------------------------------------------------------------------------
    // STEP 1: Initialize GLFW and Setup OpenGL Window
    // -------------------------------------------------------------------------
    if (!glfwInit()) {
        cerr << "Failed to initialize GLFW!" << endl;
        return 1;
    }

    // Target OpenGL 3.0 with GLSL 130
    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    // Create window: 750x650 pixels
    GLFWwindow* window = glfwCreateWindow(750, 650, "C++ System Monitor (Dear ImGui)", nullptr, nullptr);
    if (window == nullptr) {
        cerr << "Failed to create GLFW window!" << endl;
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable V-Sync for your refresh rate

    // -------------------------------------------------------------------------
    // STEP 2: Initialize Dear ImGui Context & Backends
    // -------------------------------------------------------------------------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    // Bigger font
    io.FontGlobalScale = 1.5f;
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(1.3f);

    // Use default ImGui Dark style
    ImGui::StyleColorsDark();

    // Setup Platform and Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    SystemMonitor monitor;

    // Timer setup
    clock_t lastUpdateTime = clock();
    float refreshIntervalSeconds = 1.0f; // Default refresh every 1 second
    bool showDemoWindow = false;         // Toggle for ImGui demo window

    // -------------------------------------------------------------------------
    // STEP 3: Main Render Loop
    // -------------------------------------------------------------------------
    while (!glfwWindowShouldClose(window)) {
        // Poll and process window events (keypresses, mouse clicks, resize)
        glfwPollEvents();

        // Periodically update CPU/RAM data based on user-selected refresh interval
        clock_t now = clock();
        double elapsed = (double)(now - lastUpdateTime) / CLOCKS_PER_SEC;
        if (elapsed >= refreshIntervalSeconds) {
            monitor.update();
            lastUpdateTime = now;
        }

        // Start a new ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Dock the ImGui window to fill the entire application window
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(io.DisplaySize);

        // Begin main dashboard window
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize;

        ImGui::Begin("System Monitor Dashboard", nullptr, windowFlags);

        // Title
        ImGui::TextColored(BLUE, "C++ SYSTEM MONITOR DASHBOARD");
        ImGui::Separator();

        // 1. Hardware Information Section
        if (ImGui::CollapsingHeader("System Information", ImGuiTreeNodeFlags_DefaultOpen)) {
            string coresText = "CPU Cores:    " + to_string(monitor.getCoreCount()) + " cores";
            string archText = "Architecture: " + monitor.getCpuArchitecture();
            string uptimeText = "Uptime:       " + monitor.getFormattedUptime();

            ImGui::Text("%s", coresText.c_str());
            ImGui::Text("%s", archText.c_str());
            ImGui::Text("%s", uptimeText.c_str());
        }

        // 2. CPU Usage Section
        if (ImGui::CollapsingHeader("CPU Usage", ImGuiTreeNodeFlags_DefaultOpen)) {
            double cpu = monitor.getCpuUsage();

            ostringstream stream; // Needed for showing 1 decimal point
            stream << fixed << setprecision(1) << cpu << "% Load";
            string cpuText = stream.str();

            ImGui::ProgressBar((float)(cpu / 100.0), ImVec2(-1.0f, 0.0f), cpuText.c_str());

            // Graph
            float* cpuHistory = monitor.getCpuHistory();
            int cpuCount = monitor.getCpuHistoryCount();
            if (cpuCount > 0) {
                ImGui::Text("CPU History:");
                ImGui::PlotLines("##CPUHistoryGraph", cpuHistory, cpuCount,
                    0, nullptr, 0.0f, 100.0f, ImVec2(-1.0f, 70.0f));
            }
        }

        // 3. RAM / Memory Section
        if (ImGui::CollapsingHeader("RAM / Memory Usage", ImGuiTreeNodeFlags_DefaultOpen)) {
            MemoryInfo ram = monitor.getMemoryInfo();

            stringstream stream;
            stream << fixed << setprecision(1) << ram.usedGB << " GB / "
                << ram.totalGB << " GB (" << ram.usagePercent << "%)";
            string ramText = stream.str();

            ImGui::ProgressBar((float)(ram.usagePercent / 100.0), ImVec2(-1.0f, 0.0f), ramText.c_str());

            stringstream freeMemStream;
            freeMemStream << fixed << setprecision(2) << ram.freeGB << " GB";
            string freeRamText = "Free Memory: " + freeMemStream.str();
            ImGui::Text("%s", freeRamText.c_str());

            // Graph
            float* memHistory = monitor.getMemoryHistory();
            int memCount = monitor.getMemoryHistoryCount();
            if (memCount > 0) {
                ImGui::Text("RAM History:");
                ImGui::PlotLines("##RAMHistoryGraph", memHistory, memCount,
                    0, nullptr, 0.0f, 100.0f, ImVec2(-1.0f, 70.0f));
            }
        }

        // 4. Settings & Controls Section
        if (ImGui::CollapsingHeader("Settings & Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::SliderFloat("Font Scale", &io.FontGlobalScale, 1.0f, 3.0f, "%.1fx");
            ImGui::SliderFloat("Refresh Speed (Seconds)", &refreshIntervalSeconds, 0.2f, 5.0f, "%.1f s");
            ImGui::SliderInt("History Graph Size", &monitor.historySize, 5, 50);
            ImGui::Checkbox("Show ImGui Demo Window", &showDemoWindow);
            if (ImGui::Button("Manual Refresh Now")) {
                monitor.update();
                lastUpdateTime = clock();
            }
        }

        ImGui::End();

        // Render ImGui demo window if enabled
        if (showDemoWindow) {
            ImGui::ShowDemoWindow(&showDemoWindow);
        }

        // -------------------------------------------------------------------------
        // STEP 4: Render ImGui to Screen
        // -------------------------------------------------------------------------
        ImGui::Render();
        int displayW, displayH;
        glfwGetFramebufferSize(window, &displayW, &displayH);
        glViewport(0, 0, displayW, displayH);
        glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // -------------------------------------------------------------------------
    // STEP 5: Cleanup Resources
    // -------------------------------------------------------------------------
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    cout << "Application exited cleanly." << endl;
    return 0;
}
