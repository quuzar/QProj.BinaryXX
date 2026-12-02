cmake_minimum_required(VERSION 3.25)

project(BinaryXX VERSION 0.1.0 LANGUAGES CXX)

add_library(BinaryXX INTERFACE)
add_library(BinaryXX::BinaryXX ALIAS BinaryXX)

target_compile_features(BinaryXX INTERFACE cxx_std_23)

target_include_directories(BinaryXX INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

option(BINARYXX_BUILD_TESTS "Build BinaryXX tests" ${PROJECT_IS_TOP_LEVEL})

if(BINARYXX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()