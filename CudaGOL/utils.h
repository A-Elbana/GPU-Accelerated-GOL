#pragma once
#include "raylib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <utility>
#include <unordered_set>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>

struct pair_hash {
    inline size_t operator()(const std::pair<int, int>& v) const {
        // Pack both coordinates into one key so that no two cells share it
        uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(v.first)) << 32)
            | static_cast<uint32_t>(v.second);
        return std::hash<uint64_t>{}(key);
    }
};

// All times are in microseconds
struct cpu_metrics {
    double compute_time; // counting neighbours and applying the rules
    double memory_time;  // copying and freeing the set of live cells
};

struct gpu_metrics {
    double upload_time;   // host -> GPU copy
    double kernel_time;
    double download_time; // GPU -> host copy
    double total_time;    // whole step, including launch and wait overhead
};

enum State
{
	PAUSED, RUNNING
};

void drawSquare(float x, float y, float width, Color color, bool centered);

void DrawGridLines(float spacing, float width, float height, Color color);


void DrawFadedText(float alpha);

void SavePairsToCSV(const std::unordered_set<std::pair<int, int>, pair_hash>& data, const std::string& filename);

std::unordered_set<std::pair<int, int>, pair_hash> LoadPairsFromCSV(const std::string& filename);