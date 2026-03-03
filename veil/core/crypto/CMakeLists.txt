# Veil - Core Crypto Module
add_library(veil_crypto STATIC
    signal_protocol.hpp
    signal_protocol.cpp
)

target_include_directories(veil_crypto PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
