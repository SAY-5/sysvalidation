cmake_minimum_required(VERSION 3.20)
project(sysvalidation CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_compile_options(-Wall -Wextra -Wpedantic -Werror -Wshadow)
find_package(Threads REQUIRED)

add_library(svf INTERFACE)
target_include_directories(svf INTERFACE include)

# Scenario binaries — each one exercises a specific defect class. The
# Python orchestrator runs each and parses its JSON report.
add_executable(scenario_race src/scenario_race.cpp)
target_link_libraries(scenario_race PRIVATE svf Threads::Threads)

add_executable(scenario_leak src/scenario_leak.cpp)
target_link_libraries(scenario_leak PRIVATE svf)

add_executable(scenario_uaf src/scenario_uaf.cpp)
target_link_libraries(scenario_uaf PRIVATE svf)

add_executable(scenario_double_free src/scenario_double_free.cpp)
target_link_libraries(scenario_double_free PRIVATE svf)

enable_testing()
add_subdirectory(tests)
