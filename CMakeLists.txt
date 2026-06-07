cmake_minimum_required(VERSION 3.24)

project(
    bdo_tools
    VERSION 1.0
    LANGUAGES CXX
)

option(ENABLE_COVERAGE "Enable code coverage" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

find_package(yaml-cpp CONFIG REQUIRED)
find_package(glog CONFIG REQUIRED)

enable_testing()
find_package(GTest REQUIRED)
include(GoogleTest)

add_library(coverage_flags INTERFACE)
if(ENABLE_COVERAGE)
    target_compile_options(coverage_flags INTERFACE
        -O0
        -g
        -fprofile-instr-generate
        -fcoverage-mapping
    )
    target_link_options(coverage_flags INTERFACE
        -fprofile-instr-generate
    )
endif()

add_subdirectory(utility)
add_subdirectory(apps/bdo_enhance)