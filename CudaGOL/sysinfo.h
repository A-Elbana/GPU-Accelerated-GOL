#pragma once
// Hardware and toolkit details shown on the home page.
// Kept free of raylib and OS headers, whose names clash with each other.
#include <cstdint>
#include <string>

struct SystemInfo {
    // GPU (all zero / empty when no CUDA device is found)
    bool hasGpu = false;
    std::string gpuName;
    int gpuCount = 0;
    int computeMajor = 0;
    int computeMinor = 0;
    int multiprocessors = 0;
    int gpuClockMHz = 0;
    int memoryBusBits = 0;
    int gpuL2CacheKB = 0;
    uint64_t gpuMemoryBytes = 0;
    uint64_t gpuFreeBytes = 0;

    // CUDA
    std::string cudaToolkit;
    std::string cudaDriver;

    // CPU and system
    std::string osName;
    std::string cpuName;
    std::string cpuClockLabel; // "Base clock" or "Max clock", depending on the OS
    unsigned cpuCores = 0;
    unsigned cpuThreads = 0;
    int cpuClockMHz = 0;
    uint64_t l3CacheBytes = 0;
    uint64_t ramTotalBytes = 0;
    uint64_t ramFreeBytes = 0;
};

SystemInfo QuerySystemInfo();
