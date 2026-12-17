cmake_minimum_required(VERSION 3.21)
project(LogForge VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Same output folder for single- and multi-config generators (Visual Studio).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin>")

option(LOGFORGE_BUILD_TESTS "Build unit tests" ON)
option(LOGFORGE_BUILD_TOOLS "Build the log generator and benchmark" ON)

if(MSVC)
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)
endif()

find_package(Threads REQUIRED)

add_library(logforge_core STATIC)
target_include_directories(logforge_core PUBLIC include)
target_link_libraries(logforge_core PUBLIC Threads::Threads)

add_executable(logforge apps/main.cpp)
target_link_libraries(logforge PRIVATE logforge_core)
target_compile_definitions(logforge PRIVATE LOGFORGE_VERSION="${PROJECT_VERSION}")

if(LOGFORGE_BUILD_TOOLS)
  add_executable(generate_logs tools/generate_logs.cpp)
  add_executable(logforge_bench bench/bench_main.cpp)
  target_link_libraries(logforge_bench PRIVATE logforge_core)
endif()

if(LOGFORGE_BUILD_TESTS AND EXISTS "${CMAKE_SOURCE_DIR}/tests/CMakeLists.txt")
  enable_testing()
  add_subdirectory(tests)
endif()

target_sources(logforge_core PRIVATE src/log_level.cpp)
target_sources(logforge_core PRIVATE src/timestamp.cpp)
target_sources(logforge_core PRIVATE src/parser.cpp)
target_sources(logforge_core PRIVATE src/line_reader.cpp)
target_sources(logforge_core PRIVATE src/filter.cpp)
target_sources(logforge_core PRIVATE src/formatter.cpp)
target_sources(logforge_core PRIVATE src/stats.cpp)
target_sources(logforge_core PRIVATE src/input.cpp)
target_sources(logforge_core PRIVATE src/options.cpp)
target_sources(logforge_core PRIVATE src/cli.cpp)
target_sources(logforge_core PRIVATE src/pipeline.cpp)
