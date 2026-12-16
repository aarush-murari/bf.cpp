cmake_minimum_required(VERSION 3.16)
project(bf LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)               # -std=c++20, not -std=gnu++20
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)       # compile_commands.json for clangd

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug)
endif()

option(BF_SANITIZE "Build with AddressSanitizer + UBSan" OFF)

find_package(LLVM REQUIRED CONFIG)

add_executable(bf
    main.cc
    input_buff/input_buff.cc
    lexer/lexer.cpp
    parser/parser.cc            # uncomment when you build the parser
    emit_c/emit_c.cpp           
    emit_llvm/emit_llvm.cpp           
)

target_compile_features(bf PRIVATE cxx_std_20)

# lets main.cc write #include "lexer/lexer.h"
target_include_directories(bf PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${LLVM_INCLUDE_DIRS}
)

separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
target_compile_definitions(bf PRIVATE ${LLVM_DEFINITIONS_LIST})

target_link_libraries(bf PRIVATE LLVM)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bf PRIVATE -Wall -Wextra)
    if(BF_SANITIZE)
        target_compile_options(bf PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(bf PRIVATE -fsanitize=address,undefined)
    endif()
endif()
