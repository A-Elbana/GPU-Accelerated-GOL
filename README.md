# Conway's Game of Life on CUDA (Visual Studio version)

This branch builds with Visual Studio on Windows. The `main` branch builds with CMake on Windows and Linux.

## What you need

| | Version |
|---|---|
| Windows | 10 or 11, 64-bit |
| GPU | NVIDIA RTX 20 series, GTX 16 series, or newer |
| NVIDIA driver | 610 or newer |
| Visual Studio | 2022, with the **Desktop development with C++** workload |
| CUDA Toolkit | 13.3, including **Visual Studio Integration** |

## Setup

1. Install Visual Studio 2022 **first**, so the CUDA installer can find it.
2. Install [CUDA Toolkit 13.3](https://developer.nvidia.com/cuda-toolkit-archive). Keep **Development**, **Runtime** and **Visual Studio Integration** selected.
3. Restart Visual Studio (and any open terminals) so they see the new `CUDA_PATH`.
4. Open `CudaGOL.sln`.
5. raylib 5.5.0 comes from NuGet. If the build says a package is missing, right-click the solution and choose **Restore NuGet Packages**.
6. Choose **Release** and **x64**, then press **Ctrl+F5**.

## Project settings

These are already set in the project. They are listed here in case you need to change them.

| Setting | Where (project properties) | Value |
|---|---|---|
| CUDA version | Right-click the project, **Build Dependencies > Build Customizations** | CUDA 13.3 |
| GPU code | **CUDA C/C++ > Device > Code Generation** | `compute_75,compute_75;compute_120,sm_120` |
| GPU debug information | **CUDA C/C++ > Device** | On in Debug, off in Release |
| Platform | Configuration Manager | x64 only |

`compute_120,sm_120` is machine code for RTX 50 cards. `compute_75,compute_75` is portable code that the driver compiles when the program starts on other supported cards.

**For a different GPU:** to get machine code for it too, add `compute_XX,sm_XX` to Code Generation, where `XX` is its compute capability (for example `86` for most RTX 30 cards).

**For an older GPU** (GTX 10 series and earlier): CUDA 13 cannot build for it. Install CUDA 12.9, select it under Build Customizations, and set Code Generation to match your card.

## Debugging GPU code

Use the **Debug** configuration with [Nsight Visual Studio Edition](https://developer.nvidia.com/nsight-visual-studio-edition). NVIDIA lists CUDA debugging as supported on Windows 11.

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

`save.csv` is read from and written to the folder the program runs in (`CudaGOL\` when started from Visual Studio). It is not tracked by git.
