<h1 align="center">GPU-Accelerated Game of Life</h1>

<p align="center">
  <img src="docs/images/banner.png" alt="A CUDA-Accelerated Implementation of Conway's Game of Life">
</p>

<p align="center"><b>Bit-packed Conway's Game of Life in CUDA: 32 cells per integer, one GPU thread per integer</b></p>

<p align="center">
  <img src="https://img.shields.io/badge/CUDA-13.3-3a3a3a?style=flat-square&labelColor=1c1c1c" alt="CUDA: 13.3">
  <img src="https://img.shields.io/badge/C%2B%2B-17-3a3a3a?style=flat-square&labelColor=1c1c1c" alt="C++: 17">
  <img src="https://img.shields.io/badge/Build-CMake%203.24%2B-3a3a3a?style=flat-square&labelColor=1c1c1c" alt="Build: CMake 3.24+">
  <img src="https://img.shields.io/badge/Graphics-raylib%205.5-3a3a3a?style=flat-square&labelColor=1c1c1c" alt="Graphics: raylib 5.5">
  <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-3a3a3a?style=flat-square&labelColor=1c1c1c" alt="Platform: Windows | Linux">
  <img src="https://img.shields.io/badge/License-MIT-3a3a3a?style=flat-square&labelColor=1c1c1c" alt="License: MIT">
</p>

<p align="center">
  <a href="#overview">Overview</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#performance">Performance</a> ·
  <a href="#setup">Setup</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#license">License</a>
</p>

---

## Overview

A two-minute video on the rules, how the GPU splits the work, and how it compares with a CPU:

https://github.com/user-attachments/assets/9d6d1f10-86a3-4bc0-bd7c-0a2bfbb7eb02

![The program running generation 23 of a symmetric pattern](docs/images/running.png)

- A 256 × 256 grid that you can draw on, move around, zoom and save.
- The GPU works out every generation. The CPU does the same step alongside it, so the two can be compared live.
- A timing panel (press **P**) splits each step into compute and memory time.
- A home page shows your GPU, CPU and CUDA version.
- It is written in C++ and CUDA, and draws with [raylib](https://www.raylib.com/).

![The home page, listing the GPU, CPU and CUDA version](docs/images/home.png)

## How it works

### The rules

Every cell is alive or dead. Its eight neighbours decide what it becomes in the next generation.

![Fewer than 2 live neighbours: dies. 2 or 3: survives. More than 3: dies. A dead cell with exactly 3 is born.](docs/images/rules.png)

### Why a GPU suits it

A new cell depends only on the previous generation, never on another new cell. No cell has to wait for the one before it, so they can all be worked out at once.

![One CPU thread visits cells one after another, while many GPU threads each take a row at the same time](docs/images/threads.png)

### 32 cells in one integer

A cell needs a single bit, so 32 neighbouring cells fit in one `uint32_t`. The whole 256 × 256 grid takes 8 KB, which leaves little to copy to the GPU and back.

![32 cells become the 32 bits of one integer, which one thread updates](docs/images/bits.png)

### Threads and blocks

CUDA groups threads into blocks. Here a block is 32 threads, one per row, and each thread owns one integer. A block therefore covers 32 × 32 cells, and 64 blocks cover the grid.

![The grid is split into 64 blocks of 32 threads, 2048 threads in total](docs/images/blocks.png)

### Reaching across the border

Cells at the edge of a block have neighbours in the next block. Each block first copies its own words, plus a border one word wide, into fast shared memory. All 32 threads wait until that copy is complete, then count neighbours from it.

![A block's shared memory holds its own words surrounded by border words](docs/images/halo.png)

The code for this is in [`kernel.cu`](CudaGOL/kernel.cu), and the packed grid is in [`BitGrid.cuh`](CudaGOL/BitGrid.cuh).

## Performance

![Time per step against grid size for the two CPU versions and the GPU](docs/images/performance.png)

| Grid | CPU, hash set | CPU, plain array | GPU, with copies | GPU against hash set | GPU against array |
|---|---:|---:|---:|---:|---:|
| 256 × 256 | 3.85 ms | 0.13 ms | 0.17 ms | **23×** | 0.8× |
| 1024 × 1024 | 110 ms | 2.15 ms | 0.20 ms | **540×** | **11×** |
| 4096 × 4096 | 5354 ms | 34.2 ms | 1.04 ms | **5100×** | **33×** |

- **CPU, hash set** is the CPU version in this program. It keeps a set of live cells, which is flexible but slow on a crowded grid.
- **CPU, plain array** is a simple loop over one byte per cell. It was written only for this comparison and is not in the program. It is the fairer measure of what the GPU itself adds.
- **GPU, with copies** is the whole step: sending the grid, computing, and reading it back.

At the default 256 × 256 size the grid is so small that copying and launching cost more than the computing, and the plain array is just as fast. The GPU pulls ahead as the grid grows. At 4096 × 4096 the kernel takes only about 0.12 ms of the 1.04 ms, and most of the rest is copying.

<details>
<summary>How this was measured</summary>

- RTX 5060 and one core of a Ryzen 5 3600, on Windows 10 with CUDA 13.3, in an optimised build.
- The start is random with a third of the cells alive. Hash set times depend on how many cells are alive; the other two do not.
- Each time is a median over at least 20 steps, after a warm-up. The array and GPU grids were compared at the end of every run and matched exactly.
- Steps ran back to back. The program itself waits about 50 ms between steps, so the GPU partly idles and its panel shows a somewhat longer GPU time.
- The program runs at 256 × 256. To try another size, change `GRIDSIZE` in [`GOL.h`](CudaGOL/GOL.h).

</details>

## Setup

This branch builds with **CMake** on Windows and Linux. The [`visual-studio-version`](../../tree/visual-studio-version) branch has a Visual Studio solution instead.

| | Version |
|---|---|
| GPU | NVIDIA RTX 20 series, GTX 16 series, or newer ([older cards](#other-gpus)) |
| NVIDIA driver | 610 or newer |
| CUDA Toolkit | 13.3 ([download](https://developer.nvidia.com/cuda-toolkit-archive)) |
| CMake | 3.24 or newer |
| Compiler | Windows: Microsoft C++ (Build Tools for Visual Studio 2022). Linux: GCC |

The first configure downloads and builds raylib 5.5 (about 42 MB) from GitHub, unless it is already installed.

### Windows

You need Microsoft's C++ compiler, because CUDA supports no other on Windows. You do **not** need the Visual Studio editor.

1. Install [**Build Tools for Visual Studio 2022**](https://visualstudio.microsoft.com/downloads/) with the **Desktop development with C++** workload. It includes CMake and Ninja. (A full Visual Studio 2022 with the same workload also works.)
2. Install **CUDA 13.3**. Keep **Development** and **Runtime** selected. Visual Studio Integration is not needed.
3. Open **x64 Native Tools Command Prompt for VS 2022** from the Start menu, go to the project folder and run:

```bat
cmake -B build -G Ninja
cmake --build build
build\CudaGOL.exe
```

Any editor works, VS Code included. If `build` was made earlier with a different generator, delete it first.

### Linux

1. Install an NVIDIA driver and check that `nvidia-smi` shows your card.
2. Install **CUDA 13.3** with [NVIDIA's Linux guide](https://docs.nvidia.com/cuda/cuda-installation-guide-linux/), and add it to your path:

```bash
export PATH=/usr/local/cuda-13.3/bin:$PATH
```

3. Install the build tools and the libraries raylib needs (Ubuntu or Debian):

```bash
sudo apt install build-essential cmake libasound2-dev libx11-dev libxrandr-dev libxi-dev \
    libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
```

Check `cmake --version`. Some distributions ship one older than 3.24.

4. Build and run:

```bash
cmake -B build
cmake --build build -j
./build/CudaGOL
```

### Other GPUs

By default the program is built for the GPU in the computer that builds it (`native`).

- **To build for other cards**, list their compute capabilities, using a fresh build folder:
  `cmake -B build-other -G Ninja -DCMAKE_CUDA_ARCHITECTURES="75;86;120"`
- **GTX 10 series and earlier:** CUDA 13 cannot build for them. Install CUDA 12.9 and build as above.
- **A card newer than your toolkit** makes the configure step fail. Install a newer CUDA Toolkit.

### Debug build

A Debug build includes GPU debug information, for Nsight (Windows) or `cuda-gdb` (Linux).

```bash
cmake -B build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
```

## Controls

| Key or mouse | Action |
|---|---|
| Enter | Leave the home page |
| Space | Run or pause |
| Left click | Toggle a cell (while paused) |
| Right drag / scroll | Move / zoom |
| P, or the gauge button | Show or hide the timing panel |
| R | Clear the grid (while paused) |
| S | Save the pattern to `save.csv` (while paused) |
| Esc | Quit |

## Project layout

| Path | Contents |
|---|---|
| `CudaGOL/kernel.cu` | The GPU kernel and its timing |
| `CudaGOL/BitGrid.cuh` | The packed grid, on the CPU and the GPU |
| `CudaGOL/GOL.h` | The game state and the CPU version |
| `CudaGOL/ui.cpp`, `sysinfo.cpp` | Home page, timing panel and hardware details |

The articles that helped along the way are listed in [`References.md`](CudaGOL/References.md).

## License

[MIT](LICENSE). raylib, downloaded during the build, has its own [zlib license](https://github.com/raysan5/raylib/blob/master/LICENSE).
