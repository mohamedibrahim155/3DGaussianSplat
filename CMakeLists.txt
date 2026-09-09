cmake_minimum_required(VERSION 3.20)

project(3DGaussianSplat
    VERSION 0.1.0
    DESCRIPTION "Prototype 3D Gaussian Splat viewer"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to x64 on Windows when using Visual Studio generators.
if(WIN32 AND CMAKE_GENERATOR MATCHES "Visual Studio")
    if(NOT CMAKE_GENERATOR_PLATFORM)
        set(CMAKE_GENERATOR_PLATFORM x64 CACHE STRING "Visual Studio target platform" FORCE)
    endif()
endif()

# Dependencies live under thirdparty/ (populated on first configure via FetchContent).
add_subdirectory(thirdparty)
add_subdirectory(src)
