#include "ui.h"

#include <cstdio>

namespace {

constexpr Color CARD = { 24, 28, 36, 255 };
constexpr Color BORDER = { 52, 60, 74, 255 };
constexpr Color TEXT = { 225, 230, 238, 255 };
constexpr Color MUTED = { 130, 140, 155, 255 };
constexpr Color GPU_ACCENT = { 118, 185, 0, 255 };
constexpr Color CPU_ACCENT = { 77, 163, 255, 255 };
constexpr Color COMPUTE = { 255, 183, 77, 255 };
constexpr Color MEMORY = { 186, 120, 255, 255 };
constexpr Color OVERHEAD = { 90, 98, 112, 255 };

void text(const std::string& value, float x, float y, int size, Color color)
{
    DrawText(value.c_str(), static_cast<int>(x), static_cast<int>(y), size, color);
}

void textRight(const std::string& value, float right, float y, int size, Color color)
{
    text(value, right - MeasureText(value.c_str(), size), y, size, color);
}

void textCentered(const std::string& value, float center, float y, int size, Color color)
{
    text(value, center - MeasureText(value.c_str(), size) / 2.0f, y, size, color);
}

std::string format(const char* pattern, double value)
{
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), pattern, value);
    return buffer;
}

std::string gigabytes(uint64_t bytes)
{
    return bytes ? format("%.1f GB", bytes / 1073741824.0) : "unknown";
}

// Shrinks long hardware names until they fit
void fittedText(const std::string& value, float x, float y, float width, Color color)
{
    int size = 20;
    while (size > 10 && MeasureText(value.c_str(), size) > width) size -= 2;
    text(value, x, y, size, color);
}

void card(Rectangle bounds, Color accent)
{
    DrawRectangleRec(bounds, CARD);
    DrawRectangleLinesEx(bounds, 1, BORDER);
    DrawRectangle(static_cast<int>(bounds.x), static_cast<int>(bounds.y), static_cast<int>(bounds.width), 4, accent);
}

void row(const std::string& label, const std::string& value, Rectangle bounds, float y)
{
    text(label, bounds.x + 20, y, 20, MUTED);
    textRight(value, bounds.x + bounds.width - 20, y, 20, TEXT);
}

void gpuCard(const SystemInfo& info, Rectangle bounds)
{
    card(bounds, GPU_ACCENT);
    text("GPU", bounds.x + 20, bounds.y + 20, 20, GPU_ACCENT);

    if (!info.hasGpu) {
        text("No CUDA capable GPU found", bounds.x + 20, bounds.y + 56, 20, TEXT);
        text("The game will run on the CPU", bounds.x + 20, bounds.y + 86, 20, MUTED);
        return;
    }
    if (info.gpuCount > 1)
        textRight("device 1 of " + std::to_string(info.gpuCount), bounds.x + bounds.width - 20, bounds.y + 20, 20, MUTED);

    fittedText(info.gpuName, bounds.x + 20, bounds.y + 52, bounds.width - 40, TEXT);

    float y = bounds.y + 94;
    const float step = 30;
    row("Compute capability", std::to_string(info.computeMajor) + "." + std::to_string(info.computeMinor), bounds, y);
    row("Multiprocessors", std::to_string(info.multiprocessors), bounds, y += step);
    row("Peak clock", format("%.2f GHz", info.gpuClockMHz / 1000.0), bounds, y += step);
    row("Memory", gigabytes(info.gpuMemoryBytes), bounds, y += step);
    row("Free memory", gigabytes(info.gpuFreeBytes), bounds, y += step);
    row("Memory bus", std::to_string(info.memoryBusBits) + "-bit", bounds, y += step);
    row("L2 cache", format("%.0f MB", info.gpuL2CacheKB / 1024.0), bounds, y += step);
}

void cpuCard(const SystemInfo& info, Rectangle bounds)
{
    card(bounds, CPU_ACCENT);
    text("CPU", bounds.x + 20, bounds.y + 20, 20, CPU_ACCENT);
    textRight(info.osName, bounds.x + bounds.width - 20, bounds.y + 20, 20, MUTED);
    fittedText(info.cpuName.empty() ? "Unknown processor" : info.cpuName, bounds.x + 20, bounds.y + 52, bounds.width - 40, TEXT);

    float y = bounds.y + 94;
    const float step = 30;
    row("Cores / threads", (info.cpuCores ? std::to_string(info.cpuCores) : std::string("?")) + " / " + std::to_string(info.cpuThreads), bounds, y);
    row(info.cpuClockLabel, info.cpuClockMHz ? format("%.2f GHz", info.cpuClockMHz / 1000.0) : "unknown", bounds, y += step);
    row("L3 cache", info.l3CacheBytes ? format("%.0f MB", info.l3CacheBytes / 1048576.0) : "unknown", bounds, y += step);
    row("RAM", gigabytes(info.ramTotalBytes), bounds, y += step);
    row("Free RAM", gigabytes(info.ramFreeBytes), bounds, y += step);
}

// Proportions of one total; parts are drawn left to right
void shareBar(float x, float y, float width, const double* parts, const Color* colors, int partCount)
{
    double total = 0;
    for (int i = 0; i < partCount; ++i) total += parts[i];
    DrawRectangle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(width), 10, BORDER);
    if (total <= 0) return;

    float offset = 0;
    for (int i = 0; i < partCount; ++i) {
        const float part = static_cast<float>(width * parts[i] / total);
        DrawRectangleRec(Rectangle{ x + offset, y, part, 10 }, colors[i]);
        offset += part;
    }
}

void timeRow(const std::string& label, double microseconds, Color key, float x, float y)
{
    DrawRectangle(static_cast<int>(x), static_cast<int>(y) + 4, 10, 10, key);
    text(label, x + 18, y, 20, TEXT);
    textRight(format("%.0f us", microseconds), x + ui::PANEL_WIDTH - 36, y, 20, TEXT);
}

// Small speedometer used as the panel button's logo
void gaugeLogo(Vector2 center, Color color)
{
    DrawRing(center, 9, 12, 180, 360, 24, color);
    DrawLineEx(center, Vector2{ center.x + 6, center.y - 7 }, 2.5f, color);
    DrawCircleV(center, 3, color);
    DrawRectangle(static_cast<int>(center.x) - 12, static_cast<int>(center.y) + 5, 24, 2, color);
}

} // namespace

bool DrawHomePage(const SystemInfo& info, int gridSize)
{
    const float center = ui::SCREEN_WIDTH / 2.0f;

    textCentered("Conway's Game of Life", center, 30, 40, TEXT);
    textCentered("CUDA accelerated  -  " + std::to_string(gridSize) + " x " + std::to_string(gridSize) + " grid", center, 80, 20, MUTED);

    gpuCard(info, Rectangle{ 40, 118, 500, 320 });
    cpuCard(info, Rectangle{ 560, 118, 500, 320 });

    const Rectangle cuda{ 40, 458, 1020, 70 };
    card(cuda, GPU_ACCENT);
    text("CUDA", 60, 484, 20, GPU_ACCENT);
    text("Toolkit", 180, 484, 20, MUTED);
    text(info.cudaToolkit.empty() ? "unknown" : info.cudaToolkit, 270, 484, 20, TEXT);
    text("Driver supports up to", 580, 484, 20, MUTED);
    textRight(info.cudaDriver.empty() ? "unknown" : info.cudaDriver, 1040, 484, 20, TEXT);

    const Rectangle button{ center - 110, 562, 220, 48 };
    const bool hover = CheckCollisionPointRec(GetMousePosition(), button);
    DrawRectangleRounded(button, 0.3f, 8, hover ? Color{ 140, 215, 10, 255 } : GPU_ACCENT);
    textCentered("START", center, 576, 20, ui::BACKGROUND);
    textCentered("or press ENTER", center, 624, 20, MUTED);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void DrawTopBar(int generation, bool running, int hoverX, int hoverY)
{
    DrawRectangle(0, 0, ui::SCREEN_WIDTH, ui::TOP_BAR_HEIGHT, CARD);
    DrawRectangle(0, ui::TOP_BAR_HEIGHT - 1, ui::SCREEN_WIDTH, 1, BORDER);

    text("Game of Life", 14, 12, 20, TEXT);
    text("Gen " + std::to_string(generation), 170, 12, 20, MUTED);
    text(running ? "RUNNING" : "PAUSED", 300, 12, 20, running ? GPU_ACCENT : COMPUTE);
    text(running ? "SPACE pause   P performance" : "SPACE run   S save   R reset   P performance", 420, 14, 16, MUTED);
    textRight("(" + std::to_string(hoverX) + ", " + std::to_string(hoverY) + ")", ui::SCREEN_WIDTH - 64, 14, 16, MUTED);
}

void PerformancePanel::add(const cpu_metrics& cpu, const gpu_metrics& gpu)
{
    cpuSamples[next] = cpu;
    gpuSamples[next] = gpu;
    next = (next + 1) % HISTORY;
    if (count < HISTORY) count++;
}

void PerformancePanel::reset()
{
    count = 0;
    next = 0;
}

void PerformancePanel::update(float frameTime)
{
    const float target = open ? 1.0f : 0.0f;
    const float step = frameTime * 8.0f;
    if (slide < target) slide = std::min(target, slide + step);
    else slide = std::max(target, slide - step);
}

Rectangle PerformancePanel::buttonBounds() const
{
    return Rectangle{ ui::SCREEN_WIDTH - 48.0f, 5.0f, 40.0f, 34.0f };
}

bool PerformancePanel::contains(Vector2 point) const
{
    return point.y >= ui::TOP_BAR_HEIGHT && point.x >= left();
}

void PerformancePanel::draw() const
{
    const Rectangle button = buttonBounds();
    const bool hover = CheckCollisionPointRec(GetMousePosition(), button);
    DrawRectangleRounded(button, 0.25f, 6, open ? BORDER : (hover ? Color{ 40, 46, 58, 255 } : ui::BACKGROUND));
    gaugeLogo(Vector2{ button.x + 20, button.y + 20 }, open || hover ? GPU_ACCENT : TEXT);

    if (slide <= 0.0f) return;

    const float panel = left();
    const float x = panel + 18;
    const float width = ui::PANEL_WIDTH - 36.0f;
    DrawRectangleRec(Rectangle{ panel, ui::TOP_BAR_HEIGHT, ui::PANEL_WIDTH, ui::SCREEN_HEIGHT - ui::TOP_BAR_HEIGHT }, CARD);
    DrawRectangle(static_cast<int>(panel), ui::TOP_BAR_HEIGHT, 1, ui::SCREEN_HEIGHT - ui::TOP_BAR_HEIGHT, BORDER);

    text("Performance", x, 62, 20, TEXT);
    if (count == 0) {
        text("Press SPACE to start", x, 100, 20, MUTED);
        text("measuring.", x, 124, 20, MUTED);
        return;
    }
    text("per step, average of last " + std::to_string(count), x, 88, 16, MUTED);

    cpu_metrics cpu{};
    gpu_metrics gpu{};
    for (int i = 0; i < count; ++i) {
        cpu.compute_time += cpuSamples[i].compute_time / count;
        cpu.memory_time += cpuSamples[i].memory_time / count;
        gpu.upload_time += gpuSamples[i].upload_time / count;
        gpu.kernel_time += gpuSamples[i].kernel_time / count;
        gpu.download_time += gpuSamples[i].download_time / count;
        gpu.total_time += gpuSamples[i].total_time / count;
    }
    const double gpuMemory = gpu.upload_time + gpu.download_time;
    const double gpuOverhead = std::max(0.0, gpu.total_time - gpu.kernel_time - gpuMemory);

    // CPU
    text("CPU", x, 124, 20, CPU_ACCENT);
    textRight(format("%.0f us", cpu.compute_time + cpu.memory_time), x + width, 124, 20, CPU_ACCENT);
    const double cpuParts[] = { cpu.compute_time, cpu.memory_time };
    const Color cpuColors[] = { COMPUTE, MEMORY };
    shareBar(x, 152, width, cpuParts, cpuColors, 2);
    timeRow("Compute", cpu.compute_time, COMPUTE, x, 174);
    timeRow("Memory", cpu.memory_time, MEMORY, x, 200);
    text("copying the live cell set", x + 18, 224, 16, MUTED);

    // GPU
    DrawRectangle(static_cast<int>(x), 258, static_cast<int>(width), 1, BORDER);
    text("GPU", x, 274, 20, GPU_ACCENT);
    if (!hasGpu) {
        text("No CUDA capable GPU", x, 302, 20, MUTED);
        return;
    }
    textRight(format("%.0f us", gpu.total_time), x + width, 274, 20, GPU_ACCENT);
    const double gpuParts[] = { gpu.kernel_time, gpuMemory, gpuOverhead };
    const Color gpuColors[] = { COMPUTE, MEMORY, OVERHEAD };
    shareBar(x, 302, width, gpuParts, gpuColors, 3);
    timeRow("Compute", gpu.kernel_time, COMPUTE, x, 324);
    timeRow("Memory", gpuMemory, MEMORY, x, 350);
    text("to GPU " + format("%.0f", gpu.upload_time) + "  /  back " + format("%.0f", gpu.download_time), x + 18, 374, 16, MUTED);
    timeRow("Overhead", gpuOverhead, OVERHEAD, x, 398);
    text("launching and waiting", x + 18, 422, 16, MUTED);
}
