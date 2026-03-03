cmake_minimum_required(VERSION 3.28)
project(Veil VERSION 7.0.0 LANGUAGES CXX)

# C++23 requirement
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for security and performance
if(MSVC)
    add_compile_options(/W4 /permissive- /Zc:preprocessor)
    add_link_options(/DYNAMICBASE /NXCOMPAT)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O3 -march=native)
endif()

# Find dependencies
find_package(Threads REQUIRED)
# OpenSSL optional - can be disabled for build testing
find_package(OpenSSL QUIET)

# Source groups - only existing ones
add_subdirectory(core/crypto)

# UI components (core header)
add_subdirectory(ui/components)

# Summary
message(STATUS "Veil Messenger v${PROJECT_VERSION}")
message(STATUS "C++ Standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
