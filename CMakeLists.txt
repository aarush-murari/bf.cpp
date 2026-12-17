cmake_minimum_required(VERSION 3.16)
project(bf LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)               # -std=c++20, not -std=gnu++20
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)       # compile_commands.json for clangd

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug)
endif()

option(BF_SANITIZE "Build with AddressSanitizer + UBSan" OFF)
option(BF_STATIC "Fully static executable (-static, including glibc)" OFF)
option(BF_LLVM_SHARED "Link libLLVM.so instead of static LLVM archives" OFF)

if(BF_STATIC AND BF_SANITIZE)
    message(FATAL_ERROR "BF_SANITIZE cannot be combined with BF_STATIC (ASan does not support -static)")
endif()
if(BF_STATIC AND BF_LLVM_SHARED)
    message(FATAL_ERROR "BF_STATIC cannot be combined with BF_LLVM_SHARED (libLLVM.so is a shared library)")
endif()

if(BF_STATIC)
    # Workaround needed only for a fully static link
    list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES gcc_s_asneeded)
    list(REMOVE_ITEM CMAKE_CXX_IMPLICIT_LINK_LIBRARIES gcc_s_asneeded)
endif()

find_package(LLVM REQUIRED CONFIG)

if(BF_STATIC AND TARGET zstd::libzstd_shared)
    # Point LLVM's zstd dependency at the static archive (path is distro-specific)
    set_target_properties(zstd::libzstd_shared PROPERTIES IMPORTED_LOCATION /usr/lib64/libzstd.a)
endif()

add_executable(bf
    main.cc
    input_buff/input_buff.cc
    lexer/lexer.cpp
    parser/parser.cc            # uncomment when you build the parser
    emit_llvm/emit_llvm.cpp
    backend/backend.cpp
)

target_compile_features(bf PRIVATE cxx_std_20)

# lets main.cc write #include "lexer/lexer.h"
target_include_directories(bf PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${LLVM_INCLUDE_DIRS}
)

separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
target_compile_definitions(bf PRIVATE ${LLVM_DEFINITIONS_LIST})

# LLVM: shared libLLVM.so, or static component archives
if(BF_LLVM_SHARED)
    target_link_libraries(bf PRIVATE LLVM)
else()
    llvm_map_components_to_libnames(LLVM_LIBS
        core
        support
        targetparser
        irreader
        orcjit
        codegen
        mc
        target
        ${LLVM_TARGETS_TO_BUILD}
    )
    target_link_libraries(bf PRIVATE ${LLVM_LIBS})
endif()

# C/C++ runtime. glibc stays dynamic unless BF_STATIC is set.
if(BF_STATIC)
    target_link_options(bf PRIVATE -static)
elseif(NOT BF_LLVM_SHARED)
    # Mostly static: embed libstdc++/libgcc, keep glibc dynamic.
    # Skipped with libLLVM.so, which links libstdc++ dynamically (avoids two copies).
    target_link_options(bf PRIVATE -static-libstdc++ -static-libgcc)
endif()


if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bf PRIVATE -Wall -Wextra)
    if(BF_SANITIZE)
        target_compile_options(bf PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(bf PRIVATE -fsanitize=address,undefined)
    endif()
endif()
