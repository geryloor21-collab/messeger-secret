# Veil - Core Crypto Module
add_library(veil_crypto INTERFACE)

target_sources(veil_crypto INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/..
    FILES signal_protocol.hpp
)

target_include_directories(veil_crypto INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
