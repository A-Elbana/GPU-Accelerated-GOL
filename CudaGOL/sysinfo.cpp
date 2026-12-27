#include "sysinfo.h"

#include <cuda_runtime.h>
#include <thread>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fstream>
#include <set>
#include <unistd.h>
#include <utility>
#endif

namespace {

// CUDA packs versions as 1000 * major + 10 * minor
std::string formatCudaVersion(int version)
{
    return std::to_string(version / 1000) + "." + std::to_string((version % 1000) / 10);
}

void queryGpu(SystemInfo& info)
{
    int version = 0;
    if (cudaRuntimeGetVersion(&version) == cudaSuccess) info.cudaToolkit = formatCudaVersion(version);
    if (cudaDriverGetVersion(&version) == cudaSuccess) info.cudaDriver = formatCudaVersion(version);

    int device = 0;
    cudaDeviceProp props{};
    if (cudaGetDeviceCount(&info.gpuCount) != cudaSuccess || info.gpuCount == 0) return;
    if (cudaGetDevice(&device) != cudaSuccess) return;
    if (cudaGetDeviceProperties(&props, device) != cudaSuccess) return;

    info.hasGpu = true;
    info.gpuName = props.name;
    info.computeMajor = props.major;
    info.computeMinor = props.minor;
    info.multiprocessors = props.multiProcessorCount;
    // Asked as an attribute: CUDA 13 no longer has props.clockRate
    int clockKHz = 0;
    if (cudaDeviceGetAttribute(&clockKHz, cudaDevAttrClockRate, device) == cudaSuccess) info.gpuClockMHz = clockKHz / 1000;
    info.memoryBusBits = props.memoryBusWidth;
    info.gpuL2CacheKB = props.l2CacheSize / 1024;
    info.gpuMemoryBytes = props.totalGlobalMem;

    size_t freeBytes = 0, totalBytes = 0;
    if (cudaMemGetInfo(&freeBytes, &totalBytes) == cudaSuccess) info.gpuFreeBytes = freeBytes;
}

#ifdef _WIN32

void queryCpu(SystemInfo& info)
{
    info.osName = "Windows";
    info.cpuClockLabel = "Base clock";

    const char* key = "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";

    char name[256] = {};
    DWORD size = sizeof(name);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, key, "ProcessorNameString", RRF_RT_REG_SZ, nullptr, name, &size) == ERROR_SUCCESS)
        info.cpuName = name;
    info.cpuName.erase(info.cpuName.find_last_not_of(' ') + 1); // Windows pads the name with spaces

    DWORD mhz = 0;
    size = sizeof(mhz);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, key, "~MHz", RRF_RT_REG_DWORD, nullptr, &mhz, &size) == ERROR_SUCCESS)
        info.cpuClockMHz = static_cast<int>(mhz);

    // Physical cores and L3 cache
    DWORD length = 0;
    GetLogicalProcessorInformationEx(RelationAll, nullptr, &length);
    std::vector<char> buffer(length);
    auto* first = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data());
    if (length > 0 && GetLogicalProcessorInformationEx(RelationAll, first, &length)) {
        for (DWORD offset = 0; offset < length;) {
            auto* entry = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(buffer.data() + offset);
            if (entry->Relationship == RelationProcessorCore) info.cpuCores++;
            if (entry->Relationship == RelationCache && entry->Cache.Level == 3) info.l3CacheBytes += entry->Cache.CacheSize;
            offset += entry->Size;
        }
    }

    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory)) {
        info.ramTotalBytes = memory.ullTotalPhys;
        info.ramFreeBytes = memory.ullAvailPhys;
    }
}

#else

// "key   : value" -> value
std::string afterColon(const std::string& line)
{
    const size_t colon = line.find(':');
    if (colon == std::string::npos) return "";
    const size_t start = line.find_first_not_of(" \t", colon + 1);
    return start == std::string::npos ? "" : line.substr(start);
}

void queryCpu(SystemInfo& info)
{
    info.osName = "Linux";
    info.cpuClockLabel = "Max clock";

    std::ifstream cpuinfo("/proc/cpuinfo");
    std::set<std::pair<std::string, std::string>> cores;
    std::string line, package;
    while (std::getline(cpuinfo, line)) {
        if (line.rfind("model name", 0) == 0 && info.cpuName.empty()) info.cpuName = afterColon(line);
        else if (line.rfind("physical id", 0) == 0) package = afterColon(line);
        else if (line.rfind("core id", 0) == 0) cores.insert({ package, afterColon(line) });
    }
    info.cpuCores = static_cast<unsigned>(cores.size());

    long kHz = 0;
    std::ifstream frequency("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq");
    if (frequency >> kHz) info.cpuClockMHz = static_cast<int>(kHz / 1000);

    uint64_t kilobytes = 0;
    // A processor can have several L3 caches, each shared by some of its cores.
    // Every core lists the cache it uses, so count each group of cores once.
    std::set<std::string> l3Groups;
    const long cpuCount = sysconf(_SC_NPROCESSORS_CONF);
    for (long cpu = 0; cpu < cpuCount; ++cpu) {
        const std::string cache = "/sys/devices/system/cpu/cpu" + std::to_string(cpu) + "/cache/index3/";
        std::ifstream size(cache + "size"); // e.g. "30720K"
        std::ifstream sharedBy(cache + "shared_cpu_list"); // e.g. "0-2,6-8"
        std::string group;
        if (size >> kilobytes && sharedBy >> group && l3Groups.insert(group).second)
            info.l3CacheBytes += kilobytes * 1024;
    }

    std::ifstream meminfo("/proc/meminfo");
    std::string key, unit;
    while (meminfo >> key >> kilobytes) {
        std::getline(meminfo, unit);
        if (key == "MemTotal:") info.ramTotalBytes = kilobytes * 1024;
        if (key == "MemAvailable:") info.ramFreeBytes = kilobytes * 1024;
    }
}

#endif

} // namespace

SystemInfo QuerySystemInfo()
{
    SystemInfo info;
    queryGpu(info);
    queryCpu(info);
    info.cpuThreads = std::thread::hardware_concurrency();
    return info;
}
