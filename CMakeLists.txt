# SPDX-License-Identifier: MIT
# Copyright (c) 2026 suacayipkisi

cmake_minimum_required(VERSION 3.21)
project(umatrix VERSION 0.0.1 LANGUAGES C)

# Build mode: Debug (default) or Release, e.g. `-DCMAKE_BUILD_TYPE=Release`
# Visual Studio picks it at build time instead: `cmake --build ... --config Release`
get_property(UM_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(PROJECT_IS_TOP_LEVEL AND NOT UM_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Debug or Release" FORCE)
endif()

# MinGW GCC ships no sanitizer runtime
if(MSVC OR (MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU"))
  set(UM_SANITIZE_DEFAULT OFF)
else()
  set(UM_SANITIZE_DEFAULT ${PROJECT_IS_TOP_LEVEL})
endif()

option(UM_BUILD_EXAMPLES "Build the example programs" ${PROJECT_IS_TOP_LEVEL})
option(UM_SANITIZE "Use ASan + UBSan in Debug builds (GCC/Clang)" ${UM_SANITIZE_DEFAULT})
# The output may crash on other CPUs, do not distribute it
option(UM_NATIVE "Tune for the CPU of this machine (GCC/Clang)" OFF)
# GCC/Clang: value of -march (x86-64-v3), MSVC: value of /arch (AVX2)
set(UM_MARCH "" CACHE STRING "Target CPU architecture, empty means the default")

if(UM_NATIVE AND UM_MARCH)
  message(FATAL_ERROR "UM_NATIVE and UM_MARCH cannot be used together")
endif()
if(UM_NATIVE AND MSVC)
  message(FATAL_ERROR "MSVC has no native option, use UM_MARCH (e.g. AVX2)")
endif()
if(UM_SANITIZE AND MSVC)
  message(FATAL_ERROR "UM_SANITIZE is supported only with GCC and Clang")
endif()

# Recursive: picks up .c files in any nested subdirectory
file(GLOB_RECURSE UM_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

add_library(umatrix STATIC ${UM_SOURCES})
add_library(umatrix::umatrix ALIAS umatrix)
target_include_directories(umatrix PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(umatrix PUBLIC c_std_17)
if(UNIX)
  target_link_libraries(umatrix PUBLIC m)
endif()

# Flags shared by the library and the examples, not passed on to users
add_library(um_flags INTERFACE)
if(MSVC)
  target_compile_options(um_flags INTERFACE /W4)
  if(UM_MARCH)
    target_compile_options(um_flags INTERFACE "/arch:${UM_MARCH}")
  endif()
else()
  target_compile_options(um_flags INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wstrict-prototypes
    $<$<CONFIG:Debug>:-O0;-g3;-fno-omit-frame-pointer>
    $<$<CONFIG:Release>:-O2>
  )
  if(UM_NATIVE)
    target_compile_options(um_flags INTERFACE -march=native)
  elseif(UM_MARCH)
    target_compile_options(um_flags INTERFACE "-march=${UM_MARCH}")
  endif()
endif()

set_target_properties(umatrix PROPERTIES C_STANDARD 17 C_EXTENSIONS OFF)
target_link_libraries(umatrix PRIVATE $<BUILD_INTERFACE:um_flags>)

# The sanitizer runtime must also be linked into the final program
if(UM_SANITIZE)
  target_compile_options(umatrix PUBLIC
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
  )
  target_link_options(umatrix PUBLIC
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
  )
endif()

# Examples: each examples/<name>.c becomes one executable
if(UM_BUILD_EXAMPLES)
  file(GLOB_RECURSE UM_EXAMPLES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/*.c"
  )
  foreach(source IN LISTS UM_EXAMPLES)
    cmake_path(GET source STEM name)
    add_executable(${name} "${source}")
    target_link_libraries(${name} PRIVATE umatrix::umatrix um_flags)
    set_target_properties(${name} PROPERTIES
      C_STANDARD 17
      C_EXTENSIONS OFF
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/examples"
    )
    # Otherwise the program needs libwinpthread-1.dll next to it
    if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
      target_link_options(${name} PRIVATE -static)
    endif()
  endforeach()
endif()
