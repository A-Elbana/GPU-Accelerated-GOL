#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include "GOL.h"
#include "BitGrid.cuh"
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

__global__ void updateGrid(GOLGridView gridKernelView, size_t rows, size_t cols) {
    unsigned int r = blockIdx.y * blockDim.y + threadIdx.y;
    unsigned int c = blockIdx.x * blockDim.x + threadIdx.x;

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

        liveNeighbors += (gridKernelView.get(safe_nr, safe_nc) & valid);
    }

    bool isAlive = gridKernelView.get(r, c);

    int score = liveNeighbors * (2 * (int)isAlive - 1);

    gridKernelView.update(r, c, (::abs(score) == 3) || (score == 2));
}

double runUpdateKernel(GOLGrid* golGrid, size_t rows_, size_t cols_, dim3 threadsPerBlock) {
    

    golGrid->copyGridToDevice();
    dim3 blocksPerGrid(
        (cols_ + threadsPerBlock.x - 1) / threadsPerBlock.x,
        (rows_ + threadsPerBlock.y - 1) / threadsPerBlock.y
    );

    cudaEvent_t start, end;
    cudaEventCreate(&start);
    cudaEventCreate(&end);

    cudaDeviceSynchronize();
    cudaEventRecord(start);
    GOLGridView gridView = golGrid->view();
    updateGrid << <blocksPerGrid, threadsPerBlock >> > (gridView, rows_, cols_);
    cudaEventRecord(end);

    cudaEventSynchronize(end);
    float elapsed_gpu_time;
    cudaEventElapsedTime(&elapsed_gpu_time, start, end);
    elapsed_gpu_time = elapsed_gpu_time * 1000; // in us

    golGrid->copyGridToHost();
    cudaEventDestroy(start);
    cudaEventDestroy(end);
    
    gpuErrchk(cudaDeviceSynchronize());
    return elapsed_gpu_time;
}

double GOL::advanceGenerationCUDA() {

    // Experimenting with the Block Dimensions yields different 
    // results.

    // 32 x 32 threads per block.
    // Which translates to 32 warps per block/SM.
    dim3 threadsPerBlock(
        32,
        32,
        1
    );

    cout << "Is GOLGridView trivially copyable?" << is_trivially_copyable<GOLGridView>() << endl;
    cout << "Is GOLGridView trivially destructible?" << is_trivially_destructible<GOLGridView>() << endl;
    
    return runUpdateKernel(&golGrid, GRIDSIZE, GRIDSIZE, threadsPerBlock);
}