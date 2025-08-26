# =========================================================
# NVIDIA HPC SDK Template

cmake_minimum_required(VERSION 3.20)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER "cmake")

set(ProjectName "nvhpc-template")
set(ProjectNamespace "nvhpc_tmpl")

option(ENABLE_CUDA "Enable CUDA for the project" ON)

set(PROJECT_LANGUAGES CXX)
if(ENABLE_CUDA)
    list(APPEND PROJECT_LANGUAGES CUDA)
endif()

set(CMAKE_CXX_STANDARD 17)
if(ENABLE_CUDA)
    set(CMAKE_CUDA_STANDARD 17)
    set(CMAKE_CUDA_SEPARABLE_COMPILATION ON)
endif()

project("${ProjectName}" LANGUAGES ${PROJECT_LANGUAGES})

if(CMAKE_CXX_COMPILER_ID MATCHES "NVIDIA|NVHPC")
    set(ARCH_FLAG "-tp=native")
    set(DEBUG_OPT_FLAG "-g") # nvc++ does not support -Og
    message(STATUS "Configuring for NVIDIA HPC SDK")
    list(APPEND CMAKE_PREFIX_PATH "/opt/nvidia/hpc_sdk/Linux_x86_64/25.7/cmake")
    find_package(NVHPC REQUIRED)
    add_compile_options(-mp)
    add_compile_options(-acc)
    add_compile_options(-Minfo=accel)
    if(ENABLE_CUDA)
        add_compile_options(-cuda)
        set(NVHPC_GPU_ARCH "ccnative" CACHE STRING "NVIDIA GPU architecture to target, e.g. ccnative")
        add_compile_options(-gpu=${NVHPC_GPU_ARCH})
    endif()
else ()
    set(ARCH_FLAG "-march=native")
    set(DEBUG_OPT_FLAG "-Og")
endif()

add_compile_options(
        -Wall
        -Werror
        -Wno-error
        $<$<CONFIG:RELEASE>:-O3>
        $<$<CONFIG:RELEASE>:-DNDEBUG>
        $<$<CONFIG:RELEASE>:${ARCH_FLAG}>
        $<$<CONFIG:RELWITHDEBINFO>:-O2>
        $<$<CONFIG:RELWITHDEBINFO>:-DNDEBUG>
        $<$<CONFIG:RELWITHDEBINFO>:-g>
        $<$<CONFIG:RELWITHDEBINFO>:${ARCH_FLAG}>
        $<$<CONFIG:MINSIZEREL>:-Oz>
        $<$<CONFIG:MINSIZEREL>:-DNDEBUG>
        $<$<CONFIG:MINSIZEREL>:${ARCH_FLAG}>
        $<$<CONFIG:DEBUG>:${DEBUG_OPT_FLAG}>
        $<$<CONFIG:DEBUG>:-g>
)

# =========================================================
# gtest

include(FetchContent)
FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
)

set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(GTEST_FORCE_SHARED_CRT ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

set_property(TARGET gmock PROPERTY FOLDER "gtest")
set_property(TARGET gmock_main PROPERTY FOLDER "gtest")
set_property(TARGET gtest PROPERTY FOLDER "gtest")
set_property(TARGET gtest_main PROPERTY FOLDER "gtest")

# =========================================================
# Targets

# --- project

add_library("${ProjectName}" STATIC
        include/information.h
        src/information.cpp
)

target_include_directories("${ProjectName}" PUBLIC "${CMAKE_SOURCE_DIR}/include")
target_include_directories("${ProjectName}" PUBLIC "${CMAKE_SOURCE_DIR}/src")

add_subdirectory(dependencies)
target_include_directories("${ProjectName}" PUBLIC dependencies/submodules)

if(CMAKE_CXX_COMPILER_ID MATCHES "NVIDIA|NVHPC")
    target_link_options("${ProjectName}" INTERFACE -mp)
    target_link_options("${ProjectName}" INTERFACE -acc)
    if(ENABLE_CUDA)
        target_link_options("${ProjectName}" INTERFACE -cuda)
    endif()
endif()

target_compile_definitions("${ProjectName}" PRIVATE PROJECT_NAMESPACE=${ProjectNamespace})

# --- main

add_executable("${ProjectName}-main" src/main.cpp)
target_link_libraries("${ProjectName}-main" PUBLIC "${ProjectName}")

# --- gtest

enable_testing()

add_executable("${ProjectName}-test"
        test/sanity_test.cpp
)

target_link_libraries("${ProjectName}-test" gtest_main "${ProjectName}")

include(GoogleTest)
gtest_discover_tests("${ProjectName}-test")

# =========================================================
