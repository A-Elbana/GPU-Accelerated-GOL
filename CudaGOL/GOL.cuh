#pragma once
#include "utils.h"
#include <chrono>
using namespace std;
constexpr int GRIDSIZE = 512;


class GOL {
private:
    bool grid[GRIDSIZE][GRIDSIZE]{ false };
    bool newGrid[GRIDSIZE][GRIDSIZE]{ false };
    unordered_set <pair<int, int>, pair_hash> livingCells;
    int generation;
    float cellSize;
    int gridSize;

    void updateCell(int row, int col, bool newGrid[GRIDSIZE][GRIDSIZE], unordered_set< pair<int, int>, pair_hash>& newLivingCells, bool neighborCheck) {
        if (neighborCheck && grid[row][col])
        {
            return;
        }
        constexpr pair<int, int> neighbors[] = { {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {-1, 1},
                {0, 1}, {1, 1}, {1, 0} };
        int countLiving = 0;
        for (pair<int, int> neighborOffset : neighbors)
        {
            int neighborRow = row + neighborOffset.second;
            int neighborCol = col + neighborOffset.first;

            if (neighborCol < 0 || neighborCol >= gridSize ||
                neighborRow < 0 || neighborRow >= gridSize) {
                continue;
            }
            if (!neighborCheck) {
                updateCell(neighborRow, neighborCol, newGrid, newLivingCells, true);
            }
            if (grid[neighborRow][neighborCol])
            {
                countLiving++;
            }
        }
        if (countLiving < 2) {
            newGrid[row][col] = false;
            newLivingCells.erase({ row,col });
        }
        else if (countLiving == 3) {
            newGrid[row][col] = true;
            newLivingCells.insert({ row,col });
        }
        else if (countLiving > 3) {
            newGrid[row][col] = false;
            newLivingCells.erase({ row,col });
        }
    }

public:
    GOL(int gridSize, float cellSize) {
        this->gridSize = gridSize;
        generation = 0;
        this->cellSize = cellSize;
    }

    int getGeneration() const {
        return generation;
    }
    // Return a pointer to the grid for read-only access
    const bool(&getGrid() const)[GRIDSIZE][GRIDSIZE]{
        return grid;
    }
    void resetGrid() {
        for (int i = 0; i < gridSize; ++i)
            for (int j = 0; j < gridSize; ++j)
                grid[i][j] = false;
        livingCells.clear();
        generation = 0;
    }
    unordered_set<pair<int, int>, pair_hash> getLivingCells() const {
        return livingCells;
    }
    void setLivingCells(const unordered_set<pair<int, int>, pair_hash>& newLivingCells) {
        livingCells = newLivingCells;
        for (int i = 0; i < gridSize; ++i)
            for (int j = 0; j < gridSize; ++j)
                if (livingCells.find({ i, j }) != livingCells.end()) {
                    grid[i][j] = true;
                }
    }
    void toggleCell(int row, int col) {
        if (row < 0 || row >= gridSize || col < 0 || col >= gridSize)
        {
            return;
        }
        grid[row][col] = !grid[row][col];
        if (grid[row][col])
        {
            livingCells.insert({ row,col });
        }
        else {
            livingCells.erase({ row,col });
        }
    }

    double advanceGeneration(bool updateGrid = true) {
        auto start_cpu = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < gridSize; ++i)
            for (int j = 0; j < gridSize; ++j)
                newGrid[i][j] = grid[i][j];
        unordered_set< pair<int, int>, pair_hash> newLivingCells(livingCells);

        for (const pair<int, int>& livingCell : livingCells)
        {
            updateCell(livingCell.first, livingCell.second, newGrid, newLivingCells, 0);
        }

        generation++;
        for (const pair<int, int>& livingCell : livingCells)
        {   
            if (updateGrid)
                grid[livingCell.first][livingCell.second] = newGrid[livingCell.first][livingCell.second];
            else
                newGrid[0][0] = newGrid[livingCell.first][livingCell.second]; // data copying overhead simulation
            constexpr pair<int, int> neighbors[] = { {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {-1, 1},
                    {0, 1}, {1, 1}, {1, 0} };
            for (const auto& offset : neighbors)
            {
                int neighborRow = livingCell.first + offset.second;
                int neighborCol = livingCell.second + offset.first;
                if (neighborRow >= 0 && neighborRow < gridSize && neighborCol >= 0 && neighborCol < gridSize)
                {
                    if (updateGrid)
                        grid[neighborRow][neighborCol] = newGrid[neighborRow][neighborCol];
                    else
                        newGrid[0][0] = newGrid[neighborRow][neighborCol]; // data copying overhead simulation
                }
            }
        }
        livingCells = newLivingCells;
        auto end_cpu = std::chrono::high_resolution_clock::now();
        double cpu_time = std::chrono::duration<double, std::micro>(end_cpu - start_cpu).count();
        return cpu_time;

    }

    double advanceGenerationCUDA();

    void drawGrid(Color livingColor = WHITE) {
        for (const pair<int, int>& livingCell : livingCells)
        {
            drawSquare(livingCell.second * cellSize, livingCell.first * cellSize, cellSize, WHITE, false);
        }
    }
    
    void drawGridGPU(Color livingColor = WHITE) {
        for (int i = 0; i < GRIDSIZE * GRIDSIZE; i++)
        {
            if (grid[i/GRIDSIZE][i % GRIDSIZE])
            {
                drawSquare((i % GRIDSIZE) * cellSize, (i / GRIDSIZE) * cellSize, cellSize, WHITE, false);
            }
        }
    }
};
