
cmake_minimum_required(VERSION 3.28)
project(tools LANGUAGES C)

if(NOT DEFINED CMAKE_C_COMPILER AND NOT DEFINED ENV{CC})
    set(CMAKE_C_COMPILER clang)
endif()

add_library(tools SHARED
    src/vector.c
)

target_include_directories(tools PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
