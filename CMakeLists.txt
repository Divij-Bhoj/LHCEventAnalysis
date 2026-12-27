cmake_minimum_required(VERSION 3.12)
project(LHCEventAnalysis VERSION 1.0 LANGUAGES CXX)

# C++17 standard required
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optimization flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall -Wextra")

# Find ROOT
find_package(ROOT REQUIRED COMPONENTS Core RIO Tree Hist Physics)

# Handle nlohmann_json dependency (required by ROOT 6.28+)
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json not found - attempting to install...")
    message(STATUS "Run: sudo apt install nlohmann-json3-dev")
    message(FATAL_ERROR "Please install nlohmann-json3-dev and retry")
endif()

include(${ROOT_USE_FILE})

# Find OpenMP
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
    add_definitions(-DUSE_OPENMP)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${ROOT_INCLUDE_DIRS})

# Source files for library
set(LIB_SOURCES
    src/Event.cpp
    src/Particle.cpp
    src/EventReader.cpp
    src/ZAnalysis.cpp
    src/TopAnalysis.cpp
    src/PerformanceTimer.cpp
    src/HistogramManager.cpp
    src/AnalysisRunner.cpp
)

# Create analysis library
add_library(AnalysisLib SHARED ${LIB_SOURCES})
target_link_libraries(AnalysisLib ${ROOT_LIBRARIES})
if(OpenMP_CXX_FOUND)
    target_link_libraries(AnalysisLib OpenMP::OpenMP_CXX)
endif()

# Event generator executable
add_executable(GenerateEvents src/GenerateEvents.cpp)
target_link_libraries(GenerateEvents AnalysisLib ${ROOT_LIBRARIES})

# Analysis executable
add_executable(RunAnalysis src/RunAnalysis.cpp)
target_link_libraries(RunAnalysis AnalysisLib ${ROOT_LIBRARIES})

# Benchmark executable
add_executable(BenchmarkPerformance src/BenchmarkPerformance.cpp)
target_link_libraries(BenchmarkPerformance AnalysisLib ${ROOT_LIBRARIES})
if(OpenMP_CXX_FOUND)
    target_link_libraries(BenchmarkPerformance OpenMP::OpenMP_CXX)
endif()

# Tests
enable_testing()
add_executable(test_threads tests/test_threads.cpp)
target_link_libraries(test_threads AnalysisLib ${ROOT_LIBRARIES})
add_executable(test_masses tests/test_masses.cpp)
target_link_libraries(test_masses AnalysisLib ${ROOT_LIBRARIES})
add_test(NAME generate_events COMMAND GenerateEvents 50000 test_events.root)
set_tests_properties(generate_events PROPERTIES FIXTURES_SETUP events)
add_test(NAME threads COMMAND test_threads test_events.root)
add_test(NAME masses COMMAND test_masses test_events.root)
add_test(NAME summaries_printed_once COMMAND RunAnalysis test_events.root test_output.root)
set_tests_properties(summaries_printed_once PROPERTIES
    PASS_REGULAR_EXPRESSION "Z Analysis Summary.*Top Analysis Summary"
    FAIL_REGULAR_EXPRESSION "Z Analysis Summary.*Z Analysis Summary;Top Analysis Summary.*Top Analysis Summary")
set_tests_properties(threads masses summaries_printed_once PROPERTIES FIXTURES_REQUIRED events)

# Installation
install(TARGETS AnalysisLib GenerateEvents RunAnalysis BenchmarkPerformance
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib)
