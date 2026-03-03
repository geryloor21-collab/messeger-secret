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
find_package(OpenSSL REQUIRED)

# Source groups
add_subdirectory(core/crypto)
add_subdirectory(core/tor)
add_subdirectory(core/network)
add_subdirectory(core/database)
add_subdirectory(ui/components)
add_subdirectory(ui/renderer)
add_subdirectory(ui/theme)
add_subdirectory(ui/animations)
add_subdirectory(ui/layout)
add_subdirectory(app)

# Platform-specific
if(WIN32)
    add_subdirectory(platform/windows)
elseif(APPLE)
    add_subdirectory(platform/macos)
elseif(LINUX)
    add_subdirectory(platform/linux)
endif()

# Tests
enable_testing()
add_subdirectory(tests)

# Summary
message(STATUS "Veil Messenger v${PROJECT_VERSION}")
message(STATUS "C++ Standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
