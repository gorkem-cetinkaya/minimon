# CMakeLists.txt — Top-level build configuration for the MiniMon system monitoring tool
cmake_minimum_required(VERSION 3.15)
project(minimon LANGUAGES CXX)

# Use C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include headers
include_directories(${PROJECT_SOURCE_DIR}/include)
# Optional utils headers
include_directories(${PROJECT_SOURCE_DIR}/utils)

# Core sources
file(GLOB SOURCES "${PROJECT_SOURCE_DIR}/src/*.cpp")
add_executable(minimon ${SOURCES})

# Link JSON library
find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(minimon PRIVATE nlohmann_json::nlohmann_json)

# Optional: Unit tests
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
  enable_testing()
  # Test executable combines test code with collector implementations
  add_executable(test_collector
    ${PROJECT_SOURCE_DIR}/tests/test_collector.cpp
    ${PROJECT_SOURCE_DIR}/src/collector.cpp
    ${PROJECT_SOURCE_DIR}/src/proccollector.cpp
  )
  target_link_libraries(test_collector PRIVATE nlohmann_json::nlohmann_json)
  add_test(NAME CollectorTest COMMAND test_collector)
endif()
