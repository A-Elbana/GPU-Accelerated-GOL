#pragma once
#include "utils.h"
#include <chrono>
#include "BitGrid.cuh"
using namespace std;
constexpr int GRIDSIZE = 256;





class GOL {
private:
	GOLGrid golGrid;
	unordered_set <pair<int, int>, pair_hash> livingCells;
	int generation;
	float cellSize;
	int gridSize;

	void updateCell(int row, int col, unordered_set< pair<int, int>, pair_hash>& newLivingCells, bool neighborCheck) {
		if (neighborCheck && golGrid.get(row, col))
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
				updateCell(neighborRow, neighborCol, newLivingCells, true);
			}
			if (golGrid.get(neighborRow, neighborCol))
			{
				countLiving++;
			}
		}
		if (countLiving < 2) {
			newLivingCells.erase({ row,col });
		}
		else if (countLiving == 3) {
			newLivingCells.insert({ row,col });
		}
		else if (countLiving > 3) {
			newLivingCells.erase({ row,col });
		}
	}

public:
	GOL(size_t gridSize, float cellSize) : golGrid(GOLGrid{ gridSize, gridSize }) {
		this->gridSize = gridSize;
		this->cellSize = cellSize;
		generation = 0;
	}

	int getGeneration() const {
		return generation;
	}


	void resetGrid() {
		for (int i = 0; i < gridSize; ++i)
			for (int j = 0; j < gridSize; ++j)
				golGrid.reset(i, j);
		livingCells.clear();
		generation = 0;
	}
	unordered_set<pair<int, int>, pair_hash> getLivingCells() const {
		return livingCells;
	}
	void setLivingCells(const unordered_set<pair<int, int>, pair_hash>& newLivingCells) {
		livingCells.clear();
		for (const pair<int, int>& livingCell : newLivingCells)
		{
			// Skip cells outside the grid (e.g. from a hand-edited save file)
			if (livingCell.first < 0 || livingCell.first >= gridSize ||
				livingCell.second < 0 || livingCell.second >= gridSize)
			{
				continue;
			}
			livingCells.insert(livingCell);
			golGrid.set(livingCell.first, livingCell.second);
		}

	}
	void toggleCell(int row, int col) {
		if (row < 0 || row >= gridSize || col < 0 || col >= gridSize)
		{
			return;
		}
		golGrid.toggle(row, col);
		if (golGrid.get(row, col))
		{
			livingCells.insert({ row,col });
		}
		else {
			livingCells.erase({ row,col });
		}
	}

	cpu_metrics advanceGeneration(bool updateGrid = true) {
		using Clock = std::chrono::steady_clock;
		Clock::time_point copied, computed;
		const auto start = Clock::now();

		{
			unordered_set< pair<int, int>, pair_hash> newLivingCells(livingCells);
			copied = Clock::now();

			for (const pair<int, int>& livingCell : livingCells)
			{
				updateCell(livingCell.first, livingCell.second, newLivingCells, 0);
			}
			computed = Clock::now();

			// With updateGrid == false this is only a CPU timing run next to the
			// CUDA step, which updates the grid and counts the generation itself.
			if (updateGrid)
			{
				generation++;
				for (const pair<int, int>& livingCell : livingCells)
				{
					const int r = livingCell.first;
					const int c = livingCell.second;
					if (newLivingCells.find({ r, c }) == newLivingCells.end()) {
						golGrid.reset(r, c);
					}
					constexpr pair<int, int> neighbors[] = { {-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {-1, 1},
							{0, 1}, {1, 1}, {1, 0} };
					for (const auto& offset : neighbors)
					{
						const int neighborRow = r + offset.second;
						const int neighborCol = c + offset.first;
						if (neighborRow >= 0 && neighborRow < gridSize && neighborCol >= 0 && neighborCol < gridSize)
						{
							if (newLivingCells.find({ neighborRow, neighborCol }) == newLivingCells.end()) {
								golGrid.reset(neighborRow, neighborCol);
							}
							else {
								golGrid.set(neighborRow, neighborCol);
							}
						}
					}
				}
			}
			livingCells = std::move(newLivingCells);
		} // the old set was freed by the move above; that counts as memory time too

		const auto end = Clock::now();
		const auto microseconds = [](Clock::duration d) { return std::chrono::duration<double, std::micro>(d).count(); };

		cpu_metrics metrics{};
		metrics.compute_time = microseconds(computed - copied);
		metrics.memory_time = microseconds((copied - start) + (end - computed));
		return metrics;
	}

	gpu_metrics advanceGenerationCUDA();

	void drawGrid(Color livingColor = WHITE) const {
		for (const pair<int, int>& livingCell : livingCells)
		{
			drawSquare(livingCell.second * cellSize, livingCell.first * cellSize, cellSize, WHITE, false);
		}
	}

	void drawGridGPU(Color livingColor = WHITE) const {
		for (int i = 0; i < GRIDSIZE * GRIDSIZE; i++)
		{
			if (golGrid.get(i / GRIDSIZE, i % GRIDSIZE))
			{
				drawSquare((i % GRIDSIZE) * cellSize, (i / GRIDSIZE) * cellSize, cellSize, WHITE, false);
			}
		}
	}
};
