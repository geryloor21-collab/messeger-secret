# Veil - Core Crypto Module
add_library(veil_crypto STATIC
    signal_protocol.hpp
    # signal_protocol.cpp  # Would be implemented in full version
)

target_include_directories(veil_crypto PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# C++23 features
target_compile_features(veil_crypto PUBLIC cxx23)
