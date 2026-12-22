# Conway's Game of Life on CUDA

A bit-packed Game of Life that runs on the GPU, with a home page showing your hardware and a panel comparing CPU and GPU step times.

This branch builds with **CMake** on Windows and Linux. The [`visual-studio-version`](../../tree/visual-studio-version) branch has a Visual Studio solution instead.

## What you need

| | Version |
|---|---|
| GPU | NVIDIA RTX 20 series, GTX 16 series, or newer ([older cards](#other-gpus)) |
| NVIDIA driver | 610 or newer |
| CUDA Toolkit | 13.3 ([download](https://developer.nvidia.com/cuda-toolkit-archive)) |
| CMake | 3.24 or newer |
| Compiler | Windows: Microsoft C++ (Build Tools for Visual Studio 2022). Linux: GCC |

The first configure downloads and builds raylib 5.5 (about 42 MB) from GitHub, unless it is already installed.

## Windows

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

## Linux

These steps have not been tested yet.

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

## Other GPUs

By default the program is built for the GPU in the computer that builds it (`native`).

- **To build for other cards**, list their compute capabilities, using a fresh build folder:
  `cmake -B build-other -G Ninja -DCMAKE_CUDA_ARCHITECTURES="75;86;120"`
- **GTX 10 series and earlier:** CUDA 13 cannot build for them. Install CUDA 12.9 and build as above.
- **A card newer than your toolkit** makes the configure step fail. Install a newer CUDA Toolkit.

## Debug build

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

`save.csv` is read from and written to the folder you run the program from. It is not tracked by git.
