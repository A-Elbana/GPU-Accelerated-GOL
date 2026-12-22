#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include "BitGrid.cuh"
#include "GOL.h"
#define BLOCK_X 1
#define BLOCK_Y 32

#define gpuErrchk(ans) { gpuAssert((ans), __FILE__, __LINE__); }
inline void gpuAssert(cudaError_t code, const char* file, int line, bool abort = true)
{
    if (code != cudaSuccess)
    {
        fprintf(stderr, "GPUassert: %s %s %d\n", cudaGetErrorString(code), file, line);
        if (abort) exit(code);
    }
}

__device__ bool get_cell(uint32_t sharedTile[][BLOCK_X + 2], int r, int c) {
    return (sharedTile[r][c / 32U] >> (31U - (c % 32U))) & 1U;
}

__device__ void set_cell(int idx, uint32_t& word, bool value) {
    uint32_t mask = 1U << (31U - idx);

    uint32_t set = word | mask;
    uint32_t reset = word & ~mask;

    word = (value) ? set : reset;

}

__device__ uint32_t updateGrid(uint32_t sharedTile[][BLOCK_X + 2], int tileIdx_x, int tileIdx_y) {
    
    const int dr[8] = { -1, -1, -1,  0, 0,  1, 1, 1 };
    const int dc[8] = { -1,  0,  1, -1, 1, -1, 0, 1 };
    
    uint32_t new_word = 0U;

    int liveNeighbors = 0;
#pragma unroll
	for (int k = 0; k < 32; k++)
	{
        liveNeighbors = 0;
#pragma unroll
		for (int i = 0; i < 8; ++i) {
            int nr = tileIdx_y + dr[i];
            int nc = (tileIdx_x * 32) + dc[i] + k;

			liveNeighbors += get_cell(sharedTile, nr, nc);
		}

        bool isAlive = get_cell(sharedTile, tileIdx_y, (tileIdx_x * 32) + k);

        int score = liveNeighbors * (2 * (int)isAlive - 1);

        set_cell(k, new_word, (::abs(score) == 3) || (score == 2));
	}

    return new_word;
}

__global__ void tile_setup(GOLGridView gridKernelView) {
    unsigned int r = blockIdx.y * blockDim.y + threadIdx.y;
    unsigned int c = blockIdx.x * blockDim.x + threadIdx.x;

    // Threads outside the grid still load their words (they read as dead) so
    // that the shared tile is fully initialised. They only skip the write.

    int tx = threadIdx.x;
    int ty = threadIdx.y;

    __shared__ uint32_t sharedTile[BLOCK_Y + 2][BLOCK_X + 2];

    sharedTile[ty + 1][tx + 1] = gridKernelView.get_word(r, c);

    if (tx == 0)
        sharedTile[ty + 1][0] = gridKernelView.get_word(r, c - 1);
    if (tx == blockDim.x - 1)
        sharedTile[ty + 1][tx + 2] = gridKernelView.get_word(r, c + 1);
    if (ty == 0)
        sharedTile[0][tx + 1] = gridKernelView.get_word(r - 1, c);
    if (ty == blockDim.y - 1)
        sharedTile[ty + 2][tx + 1] = gridKernelView.get_word(r + 1, c);

    if (tx == 0 && ty == 0)
        sharedTile[0][0] = gridKernelView.get_word(r - 1, c - 1);
    if (tx == blockDim.x - 1 && ty == 0)
        sharedTile[0][tx + 2] = gridKernelView.get_word(r - 1, c + 1);
    if (tx == 0 && ty == blockDim.y - 1)
        sharedTile[ty + 2][0] = gridKernelView.get_word(r + 1, c - 1);
    if (tx == blockDim.x - 1 && ty == blockDim.y - 1)
        sharedTile[ty + 2][tx + 2] = gridKernelView.get_word(r + 1, c + 1);

    __syncthreads();

    if (r < gridKernelView.height && c < gridKernelView.words_per_row)
        gridKernelView.set_word(r, c, updateGrid(sharedTile, tx + 1, ty + 1));
}

gpu_metrics runUpdateKernel(GOLGrid* golGrid, size_t rows_, size_t cols_, dim3 threadsPerBlock) {
    using Clock = std::chrono::steady_clock;
    const auto microseconds = [](Clock::duration d) { return std::chrono::duration<double, std::micro>(d).count(); };

    dim3 blocksPerGrid(
        ((cols_ + 31) / 32 + threadsPerBlock.x - 1) / threadsPerBlock.x,
        (rows_ + threadsPerBlock.y - 1) / threadsPerBlock.y
    );

    cudaEvent_t start, end;
    cudaEventCreate(&start);
    cudaEventCreate(&end);

    const auto stepStart = Clock::now();
    golGrid->copyGridToDevice();
    cudaDeviceSynchronize(); // the copy call can return before the transfer is done
    const auto uploaded = Clock::now();

    cudaEventRecord(start);
    GOLGridView gridView = golGrid->view();
    tile_setup << <blocksPerGrid, threadsPerBlock >> > (gridView);
    cudaEventRecord(end);

    cudaEventSynchronize(end);
    float elapsed_gpu_time;
    cudaEventElapsedTime(&elapsed_gpu_time, start, end); // milliseconds

    const auto downloadStart = Clock::now();
    golGrid->copyGridToHost();
    const auto downloaded = Clock::now();

    gpuErrchk(cudaDeviceSynchronize());
    const auto stepEnd = Clock::now();

    cudaEventDestroy(start);
    cudaEventDestroy(end);

    gpu_metrics metrics{};
    metrics.upload_time = microseconds(uploaded - stepStart);
    metrics.kernel_time = elapsed_gpu_time * 1000.0;
    metrics.download_time = microseconds(downloaded - downloadStart);
    metrics.total_time = microseconds(stepEnd - stepStart);
    return metrics;
}



gpu_metrics GOL::advanceGenerationCUDA() {

    // Experimenting with the Block Dimensions yields different 
    // results.

    // BLOCK_X x BLOCK_Y = 1 x 32 threads per block (one warp).
    // Each thread updates one 32-cell word.
    dim3 threadsPerBlock(
        BLOCK_X,
        BLOCK_Y,
        1
    );

    //cout << "Is GOLGridView trivially copyable? " << is_trivially_copyable<GOLGridView>() << endl;
    //cout << "Is GOLGridView trivially destructible? " << is_trivially_destructible<GOLGridView>() << endl;
    generation++;
    return runUpdateKernel(&golGrid, GRIDSIZE, GRIDSIZE, threadsPerBlock);
}