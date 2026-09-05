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

struct pair_hash {
    inline size_t operator()(const std::pair<int, int>& v) const {
        return v.first * 31 + v.second; // Simple hash combining formula
    }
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