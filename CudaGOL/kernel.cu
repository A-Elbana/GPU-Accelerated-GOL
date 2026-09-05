#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include "GOL.cuh"
#include <iostream>
#include <cmath>
#include <cstdlib>

#define gpuErrchk(ans) { gpuAssert((ans), __FILE__, __LINE__); }
inline void gpuAssert(cudaError_t code, const char* file, int line, bool abort = true)
{
    if (code != cudaSuccess)
    {
        fprintf(stderr, "GPUassert: %s %s %d\n", cudaGetErrorString(code), file, line);
        if (abort) exit(code);
    }
}

__global__ void updateGrid(const bool* d_grid, bool* d_new_grid, size_t rows, size_t cols) {
    int r = blockIdx.y * blockDim.y + threadIdx.y;
    int c = blockIdx.x * blockDim.x + threadIdx.x;

    if (r >= rows || c >= cols) return;

    const int dr[8] = { -1, -1, -1,  0, 0,  1, 1, 1 };
    const int dc[8] = { -1,  0,  1, -1, 1, -1, 0, 1 };

    int liveNeighbors = 0;

#pragma unroll
    for (int i = 0; i < 8; ++i) {
        int nr = r + dr[i];
        int nc = c + dc[i];

        bool valid = (nr >= 0) & (nr < static_cast<int>(rows)) & (nc >= 0) & (nc < static_cast<int>(cols));

        int safe_nr = valid ? nr : 0;
        int safe_nc = valid ? nc : 0;

        liveNeighbors += (d_grid[safe_nr * cols + safe_nc] & valid);
    }

    int idx = r * cols + c;
    bool isAlive = d_grid[idx];

    int score = liveNeighbors * (2 * (int)isAlive - 1);

    d_new_grid[idx] = (::abs(score) == 3) | (score == 2);
}

double runUpdateKernel(bool* h_grid, size_t rows_, size_t cols_, dim3 threadsPerBlock) {
    size_t totalElements = rows_ * cols_;
    bool* d_grid = nullptr;
    bool* d_new_grid = nullptr;

    gpuErrchk(cudaMalloc(&d_grid, totalElements * sizeof(bool)));
    gpuErrchk(cudaMalloc(&d_new_grid, totalElements * sizeof(bool)));

    gpuErrchk(cudaMemcpy(d_grid, h_grid, totalElements * sizeof(bool), cudaMemcpyHostToDevice));

    dim3 blocksPerGrid(
        (cols_ + threadsPerBlock.x - 1) / threadsPerBlock.x,
        (rows_ + threadsPerBlock.y - 1) / threadsPerBlock.y
    );

    cudaEvent_t start, end;
    cudaEventCreate(&start);
    cudaEventCreate(&end);

    // Fixed spacing in <<< >>> launch syntax
    cudaEventRecord(start);
    updateGrid<<<blocksPerGrid, threadsPerBlock>>>(d_grid, d_new_grid, rows_, cols_);
    cudaEventRecord(end);
    gpuErrchk(cudaDeviceSynchronize());

    cudaEventSynchronize(end);
    float elapsed_gpu_time;
    cudaEventElapsedTime(&elapsed_gpu_time, start, end);
    elapsed_gpu_time = elapsed_gpu_time * 1000; // in us

    gpuErrchk(cudaMemcpy(h_grid, d_new_grid, totalElements * sizeof(bool), cudaMemcpyDeviceToHost));

    gpuErrchk(cudaFree(d_grid));
    gpuErrchk(cudaFree(d_new_grid));
    cudaEventDestroy(start);
    cudaEventDestroy(end);
    return elapsed_gpu_time;
}

double GOL::advanceGenerationCUDA() {

    // Experimenting with the Block Dimensions yields different 
    // results.

    dim3 threadsPerBlock(
        32,
        32,
        1
    );
    
    return runUpdateKernel(&grid[0][0], GRIDSIZE, GRIDSIZE, threadsPerBlock);
}