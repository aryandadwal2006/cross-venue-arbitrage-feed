cmake_minimum_required(VERSION 3.16)
project(ArbitrageEngine VERSION 1.0.0 LANGUAGES CXX)

# Target Windows API and C++ standard
add_compile_definitions(_WIN32_WINNT=0x0601)
cmake_policy(SET CMP0167 NEW)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


# Default build type
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler warnings & optimizations
if(MSVC)
  add_compile_options(/W4 /utf-8 /bigobj "$<$<NOT:$<CONFIG:Debug>>:/O2>")
else()
  add_compile_options(-Wall -Wextra -O3 -march=native)
  if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0)
  endif()
endif()

# vcpkg toolchain integration
if(DEFINED ENV{VCPKG_ROOT})
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

# Find dependencies
find_package(Boost REQUIRED COMPONENTS system thread lockfree)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
set(SPDLOG_FMT_EXTERNAL ON CACHE BOOL "Use external fmt library" FORCE)
find_package(spdlog CONFIG REQUIRED)
find_package(fmt REQUIRED)
find_package(GTest CONFIG REQUIRED)
find_package(benchmark REQUIRED)


# Include project headers
include_directories(${CMAKE_SOURCE_DIR}/include)

# Subdirectories
add_subdirectory(src)
enable_testing()
add_subdirectory(tests)
