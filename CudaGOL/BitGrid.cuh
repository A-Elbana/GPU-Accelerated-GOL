#pragma once
#include <cstdint>
#include <cuda_runtime.h>
#include <device_atomic_functions.h>
#include <memory>




struct GOLGridView {
    uint32_t* __restrict__ d_data;
    uint32_t* __restrict__ d_new_data;
    size_t width;
    size_t height;

    __host__ __device__ GOLGridView(uint32_t* data, uint32_t* d_new_data, size_t width, size_t height) : d_data(data), d_new_data(d_new_data), width(width), height(height) {
    }

    __host__ __device__ bool get(size_t r, size_t c) const {
        return (d_data[(r * width + c) / 32U] >> (31U - ((r * width + c) % 32U))) & 1U;
    }

    __device__ void update(size_t r, size_t c, bool value) {
        uint32_t mask = 1U << (31U - ((r * width + c) % 32U));

        uint32_t set = d_new_data[(r * width + c) / 32U] | mask;
        uint32_t reset = d_new_data[(r * width + c) / 32U] & ~mask;

        d_new_data[(r * width + c) / 32U] = (value) ? set : reset;

    }

    
};


class GOLGrid {
private:
    uint32_t* h_data = nullptr;
    uint32_t* d_grid = nullptr;
    uint32_t* d_new_grid = nullptr;
    size_t width;
    size_t height;
public:
    GOLGrid(size_t width, size_t height)
        : width(width), height(height) {
        size_t count = ((width * height) + 31) / 32;
        size_t size = count * sizeof(uint32_t);

        h_data = new uint32_t[count];
        
        cudaMalloc(&d_grid, size);
        cudaMalloc(&d_new_grid, size);
        
        memset(h_data, 0, size);
    }

    GOLGrid(GOLGrid&& other) noexcept
        : h_data(other.h_data), d_grid(other.d_grid),
        d_new_grid(other.d_new_grid), width(other.width), height(other.height) {
        other.h_data = nullptr;
        other.d_grid = nullptr;
        other.d_new_grid = nullptr;
    }
    GOLGrid& operator=(const GOLGrid&) = delete;


    bool get(size_t r, size_t c) const {
        return (h_data[(r * width + c) / 32U] >> (31U - ((r * width + c) % 32U))) & 1U;
    }

    void toggle(size_t r, size_t c) {
        h_data[(r * width + c) / 32U] ^= 1U << (31U - ((r * width + c) % 32U));
    }
    
    void set(size_t r, size_t c) {
        h_data[(r * width + c) / 32U] |= 1U << (31U - ((r * width + c) % 32U));
    }

    void reset(size_t r, size_t c) {
        h_data[(r * width + c) / 32U] &= ~(1U << (31U - ((r * width + c) % 32U)));
    }

    void copyGridToDevice(){
        cudaMemcpy(d_grid, h_data, (((width * height) + 31) / 32) * sizeof(uint32_t), cudaMemcpyHostToDevice);
    }

    void copyGridToHost() {
        cudaMemcpy(h_data, d_new_grid, (((width * height) + 31) / 32) * sizeof(uint32_t), cudaMemcpyDeviceToHost);
    }

    GOLGridView view() const {
        return GOLGridView{ d_grid, d_new_grid, width, height };
    }

    ~GOLGrid() {
        delete[] h_data;
        cudaFree(d_grid);
        cudaFree(d_new_grid);
    }

    
};
