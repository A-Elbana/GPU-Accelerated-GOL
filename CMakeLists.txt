cmake_minimum_required(VERSION 3.24)

# Default to an optimised build. This must come before project(), which would
# otherwise pick Debug for MSVC. Ignored by Visual Studio generators.
if(NOT DEFINED CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type for single-configuration generators")
endif()

project(CudaGOL LANGUAGES CXX)

# Build for the GPU in this computer unless told otherwise. To build for other
# cards, list their compute capabilities: -DCMAKE_CUDA_ARCHITECTURES="75;86;120"
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES AND NOT DEFINED ENV{CUDAARCHS})
    set(CMAKE_CUDA_ARCHITECTURES native)
endif()
enable_language(CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

find_package(CUDAToolkit REQUIRED)

# raylib: use an installed copy if there is one, otherwise download and build it
find_package(raylib 5.5 QUIET)
if(NOT raylib_FOUND)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
        URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(CudaGOL
    CudaGOL/main.cpp
    CudaGOL/utils.cpp
    CudaGOL/sysinfo.cpp
    CudaGOL/ui.cpp
    CudaGOL/kernel.cu
)
target_link_libraries(CudaGOL PRIVATE raylib CUDA::cudart_static)

# GPU debug information in Debug builds, for Nsight and cuda-gdb
target_compile_options(CudaGOL PRIVATE "$<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:CUDA>>:-G>")

if(MSVC)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT CudaGOL)
endif()
