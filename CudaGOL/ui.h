#pragma once
#include <array>
#include "utils.h"
#include "sysinfo.h"

namespace ui {
    constexpr int SCREEN_WIDTH = 1100;
    constexpr int SCREEN_HEIGHT = 660; // fits a 768 px tall display
    constexpr int TOP_BAR_HEIGHT = 44;
    constexpr int PANEL_WIDTH = 300;
    constexpr Color BACKGROUND = { 12, 14, 18, 255 };
}

// Draws the start screen. Returns true when the Start button is clicked.
bool DrawHomePage(const SystemInfo& info, int gridSize);

void DrawTopBar(int generation, bool running, int hoverX, int hoverY);

// Collapsible side panel with the CPU and GPU step times.
class PerformancePanel {
public:
    explicit PerformancePanel(bool hasGpu) : hasGpu(hasGpu) {}

    void add(const cpu_metrics& cpu, const gpu_metrics& gpu);
    void reset();
    void toggle() { open = !open; }
    void update(float frameTime); // slide animation

    Rectangle buttonBounds() const;
    bool contains(Vector2 point) const;
    void draw() const; // the panel and its button

private:
    static constexpr int HISTORY = 20; // steps averaged, to stop the numbers flickering

    std::array<cpu_metrics, HISTORY> cpuSamples{};
    std::array<gpu_metrics, HISTORY> gpuSamples{};
    bool hasGpu; // without one, only the CPU times are shown
    int count = 0;
    int next = 0;
    bool open = false;
    float slide = 0.0f; // 0 = hidden, 1 = fully open

    float left() const { return ui::SCREEN_WIDTH - ui::PANEL_WIDTH * slide; }
};
