cmake_minimum_required(VERSION 3.14)
project(NanoMatch CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-O3 -march=native -g -Wall -Wextra)

find_package(Threads REQUIRED)

# Fetch Google Benchmark automatically
include(FetchContent)
FetchContent_Declare(
  googlebenchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG        v1.8.3
)

# Disable building benchmark tests to save time
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_EXCEPTIONS ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googlebenchmark)

# Target 1: The Main Replay Engine
add_executable(nanomatch 
  src/main.cpp 
  src/Parser.cpp 
  src/MatchingEngine.cpp 
  src/OrderBook.cpp
)

# Tell CMake where to look for the .hpp files
target_include_directories(nanomatch PRIVATE include)

# Link threading to the nanomatch executable
target_link_libraries(nanomatch PRIVATE Threads::Threads)

# Target 2: The Benchmark Engine
add_executable(nanomatch_bench 
  src/benchmark_main.cpp 
  src/MatchingEngine.cpp 
  src/OrderBook.cpp
)

# Tell CMake where to look for the .hpp files
target_include_directories(nanomatch_bench PRIVATE include)

# Link threading and Google Benchmark to the benchmark executable
target_link_libraries(nanomatch_bench PRIVATE Threads::Threads benchmark::benchmark)
