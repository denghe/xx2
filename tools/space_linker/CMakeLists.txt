cmake_minimum_required(VERSION 3.24)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
endif()

project(space_linker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

enable_testing()

add_executable(space_linker
    src/main.cpp
    src/space_linker.h
)
target_include_directories(space_linker PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../stb"
)

add_executable(space_linker_tests
    tests/space_linker_tests.cpp
    src/space_linker.h
)
target_include_directories(space_linker_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
add_test(NAME space_linker_tests COMMAND space_linker_tests)

if(WIN32)
    target_link_libraries(space_linker PRIVATE shell32)
endif()

if(MSVC)
    add_compile_options("/utf-8")
    target_compile_options(space_linker PRIVATE /W4 /permissive-)
    target_compile_options(space_linker_tests PRIVATE /W4 /permissive-)
endif()
