cmake_minimum_required(VERSION 3.28)
project(tools LANGUAGES C)

if(NOT DEFINED CMAKE_C_COMPILER AND NOT DEFINED ENV{CC})
    set(CMAKE_C_COMPILER clang)
endif()

option(TOOLS_BUILD_TESTS "Build the tools unit tests" ON)

add_library(tools SHARED
    src/hash/hash.c
    src/structures/vector.c
    src/structures/hash_map.c
    # src/strings/string_view.c  -- not compiling yet, see docs/ROADMAP.md
)

# Headers are included as "tools/<module>/<header>.h"
target_include_directories(tools PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# The library uses C23 (alignas/alignof keywords, etc.); consumers inherit this
target_compile_features(tools PUBLIC c_std_23)

if(TOOLS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
