# CMakeLists.txt: top-level build configuration for the MiniMon system monitoring tool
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
set(CORE
  ${PROJECT_SOURCE_DIR}/src/cli.cpp
  ${PROJECT_SOURCE_DIR}/src/collector.cpp
  ${PROJECT_SOURCE_DIR}/src/proccollector.cpp
  ${PROJECT_SOURCE_DIR}/src/reporter.cpp
)
add_executable(minimon ${PROJECT_SOURCE_DIR}/src/main.cpp ${CORE})

# Link JSON library
find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(minimon PRIVATE nlohmann_json::nlohmann_json)

# Optional: Unit tests
option(BUILD_TESTS "Build unit tests" OFF)
if(BUILD_TESTS)
  enable_testing()
  # The parsers, the collectors, the options and the file writing
  add_executable(test_collector ${PROJECT_SOURCE_DIR}/tests/test_collector.cpp ${CORE})
  target_link_libraries(test_collector PRIVATE nlohmann_json::nlohmann_json)
  add_test(NAME CollectorTest COMMAND test_collector)
  # The finished program: what goes together, what is refused, and what a full disk does
  add_test(NAME ProgramTest COMMAND sh ${PROJECT_SOURCE_DIR}/tests/program.sh $<TARGET_FILE:minimon>)
endif()
