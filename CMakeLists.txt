cmake_minimum_required(VERSION 3.16)
project(bf LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)               # -std=c++20, not -std=gnu++20
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)       # compile_commands.json for clangd

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug)
endif()

option(BF_SANITIZE "Build with AddressSanitizer + UBSan" OFF)

add_executable(bf
    main.cc
    input_buff/input_buff.cc
    lexer/lexer.cpp
    # ring_buff/ring_buff.cpp     # uncomment once your RingBuffer is ready
    # parser/parser.cc            # uncomment when you build the parser
)

target_compile_features(bf PRIVATE cxx_std_20)

# lets main.cc write #include "lexer/lexer.h"
target_include_directories(bf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bf PRIVATE -Wall -Wextra)
    if(BF_SANITIZE)
        target_compile_options(bf PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(bf PRIVATE -fsanitize=address,undefined)
    endif()
endif()
