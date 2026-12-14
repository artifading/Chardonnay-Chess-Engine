cmake_minimum_required(VERSION 3.20)

project(Chardonnay
  VERSION 0.1.0
  DESCRIPTION "A UCI chess engine written in modern C++"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(CHARDONNAY_SANITIZE "Build with AddressSanitizer + UndefinedBehaviorSanitizer" OFF)

# ---------------------------------------------------------------------------
# Shared compile settings
# ---------------------------------------------------------------------------
add_library(chardonnay_options INTERFACE)
target_compile_options(chardonnay_options INTERFACE
  -Wall -Wextra -Wpedantic -Wshadow
  $<$<CONFIG:Release>:-O3>)

if(CHARDONNAY_SANITIZE)
  target_compile_options(chardonnay_options INTERFACE
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  target_link_options(chardonnay_options INTERFACE -fsanitize=address,undefined)
endif()

# ---------------------------------------------------------------------------
# Engine core (everything except main), linked by the engine and the tests
# ---------------------------------------------------------------------------
add_library(chardonnay_core STATIC
  src/attacks.cpp
  src/bitboard.cpp
  src/position.cpp
  src/movegen.cpp
  src/perft.cpp
  src/uci.cpp)
target_include_directories(chardonnay_core PUBLIC src)
target_link_libraries(chardonnay_core PUBLIC chardonnay_options)
target_compile_definitions(chardonnay_core PUBLIC
  CHARDONNAY_VERSION="${PROJECT_VERSION}")

add_executable(chardonnay src/main.cpp)
target_link_libraries(chardonnay PRIVATE chardonnay_core)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
