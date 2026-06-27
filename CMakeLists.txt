cmake_minimum_required(VERSION 3.14)
project(nebul_dsp VERSION 1.0 LANGUAGES CXX)

# Require C++17 at least
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include directories
include_directories(include include/effects include/FileHandlers include/FileHandlers/wave include/utils include/TimeSeriesDenoising)

# Executable output
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}")

add_executable(nebul_dsp
    src/main.cpp
    src/AudioPipeline.cpp
)
