#pragma once
#include <cstdint>
#include <cstring>
#include <cuda_runtime.h>
#include <device_atomic_functions.h>
#include <memory>




struct GOLGridView {
    uint32_t* __restrict__ d_data;
    uint32_t* __restrict__ d_new_data;
    size_t width;
    size_t height;
    size_t words_per_row;   // each row starts on a new word
    uint32_t last_word_mask; // clears the padding bits past 'width'

    __host__ __device__ GOLGridView(uint32_t* data, uint32_t* d_new_data, size_t width, size_t height)
        : d_data(data), d_new_data(d_new_data), width(width), height(height),
          words_per_row((width + 31U) / 32U),
          last_word_mask(width % 32U ? ~0U << (32U - width % 32U) : ~0U) {
    }

    __host__ __device__ uint32_t get_word(size_t r, size_t c) const {
        return (r >= height || c >= words_per_row) ? 0 : d_data[(r * words_per_row) + c];
    }

    __host__ __device__ void set_word(size_t r, size_t c, uint32_t value) const {
        if (c == words_per_row - 1) value &= last_word_mask;
        d_new_data[(r * words_per_row) + c] = value;
    }
};


class GOLGrid {
private:
    uint32_t* h_data = nullptr;
    uint32_t* d_grid = nullptr;
    uint32_t* d_new_grid = nullptr;
    size_t width;
    size_t height;
    size_t words_per_row;

    size_t byteSize() const { return words_per_row * height * sizeof(uint32_t); }
    size_t wordIndex(size_t r, size_t c) const { return r * words_per_row + c / 32U; }
    static uint32_t bitMask(size_t c) { return 1U << (31U - c % 32U); }
public:
    GOLGrid(size_t width, size_t height)
        : width(width), height(height), words_per_row((width + 31) / 32) {
        h_data = new uint32_t[words_per_row * height];

        cudaMalloc(&d_grid, byteSize());
        cudaMalloc(&d_new_grid, byteSize());

        memset(h_data, 0, byteSize());
    }

    GOLGrid(GOLGrid&& other) noexcept
        : h_data(other.h_data), d_grid(other.d_grid),
        d_new_grid(other.d_new_grid), width(other.width), height(other.height),
        words_per_row(other.words_per_row) {
        other.h_data = nullptr;
        other.d_grid = nullptr;
        other.d_new_grid = nullptr;
    }
    GOLGrid& operator=(const GOLGrid&) = delete;


    bool get(size_t r, size_t c) const {
        return (h_data[wordIndex(r, c)] & bitMask(c)) != 0;
    }

    void toggle(size_t r, size_t c) {
        h_data[wordIndex(r, c)] ^= bitMask(c);
    }
    
    void set(size_t r, size_t c) {
        h_data[wordIndex(r, c)] |= bitMask(c);
    }

    void reset(size_t r, size_t c) {
        h_data[wordIndex(r, c)] &= ~bitMask(c);
    }

    void copyGridToDevice(){
        cudaMemcpy(d_grid, h_data, byteSize(), cudaMemcpyHostToDevice);
    }

    void copyGridToHost() {
        cudaMemcpy(h_data, d_new_grid, byteSize(), cudaMemcpyDeviceToHost);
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
