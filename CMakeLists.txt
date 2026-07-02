cmake_minimum_required(VERSION 3.10)
project(DeterioratingScheduling CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(scheduling_core
    src/instance.cpp
    src/evaluate.cpp
    src/dp_solver.cpp
    src/moore_hodgson.cpp
    src/ga.cpp
    src/hybrid.cpp
    src/generator.cpp
)

add_executable(scheduler src/main.cpp)
target_link_libraries(scheduler scheduling_core)

enable_testing()
add_executable(test_correctness tests/test_correctness.cpp)
target_link_libraries(test_correctness scheduling_core)
add_test(NAME correctness COMMAND test_correctness)
