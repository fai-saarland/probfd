include_guard(GLOBAL)

# Use link-time optimization in release builds if the compiler supports it.
include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported OUTPUT ipo_output LANGUAGES CXX)
if (ipo_supported)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
else()
    message(WARNING "Link-time optimization is not supported: ${ipo_output}")
endif()

add_library(common_cxx_flags INTERFACE)
target_compile_features(common_cxx_flags INTERFACE cxx_std_23)
target_include_directories(
    common_cxx_flags
    INTERFACE
    ${PROJECT_SOURCE_DIR}/include)

set(using_gcc_like "$<CXX_COMPILER_ID:ARMClang,AppleClang,Clang,GNU,LCC>")
set(using_clang_like "$<CXX_COMPILER_ID:ARMClang,AppleClang,Clang>")
set(using_gcc "$<CXX_COMPILER_ID:GNU>")
set(using_msvc "$<CXX_COMPILER_ID:MSVC>")
set(using_gcc_like_release "$<AND:${using_gcc_like},$<CONFIG:RELEASE>>")
set(using_gcc_like_debug "$<AND:${using_gcc_like},$<CONFIG:DEBUG>>")
set(should_use_glibcxx_debug "$<AND:${using_gcc_like_debug},$<BOOL:${USE_GLIBCXX_DEBUG}>>")

# CMake already adds "-g" for debug builds and "-O3 -DNDEBUG" for release builds.
target_compile_options(common_cxx_flags INTERFACE
    "$<${using_gcc_like_release}:-fomit-frame-pointer>")
target_compile_definitions(common_cxx_flags INTERFACE
    "$<${should_use_glibcxx_debug}:_GLIBCXX_DEBUG>")

add_library(common_cxx_warnings INTERFACE)
target_compile_options(common_cxx_warnings INTERFACE
    "$<${using_gcc_like}:-Wall;-Wextra;-Wpedantic;-Wnon-virtual-dtor;-Wfloat-conversion;-Wmissing-declarations;-Wno-zero-as-null-pointer-constant>")

if (MINGW)
    target_link_libraries(common_cxx_warnings INTERFACE
        "$<$<AND:${using_gcc},$<VERSION_GREATER_EQUAL:$<CXX_COMPILER_VERSION>,14>>:stdc++exp>")
endif()

target_compile_options(common_cxx_warnings INTERFACE
    "$<${using_clang_like}:-Wno-unqualified-std-cast-call>")

# For MSVC, use warning level 4 (/W4) because /Wall currently detects too
# many warnings outside of our code to be useful.
target_compile_options(common_cxx_warnings INTERFACE
    "$<${using_msvc}:/W4;/wd4456;/wd4457;/wd4458;/wd4459;/wd4244;/wd4267;/w15038;/w14868>")
    # Disable warnings that currently trigger in the code until we fix them.
    #   /wd4456: declaration hides previous local declaration
    #   /wd4457: declaration hides function parameter
    #   /wd4458: declaration hides class member
    #   /wd4459: declaration hides global declaration
    #   /wd4244: conversion with possible loss of data
    #   /wd4267: conversion from size_t to int with possible loss of data
    # Enable additional warnings:
    #   /w15038: data member 'member1' will be initialized after data member 'member2'
target_link_libraries(common_cxx_flags INTERFACE common_cxx_warnings)

# Precompile the most frequently used standard library headers once and reuse
# the result in all object libraries (see create_library in macros.cmake).
option(
    USE_PRECOMPILED_HEADERS
    "Precompile frequently used standard library headers to speed up the build."
    TRUE)

if (USE_PRECOMPILED_HEADERS)
    file(CONFIGURE
        OUTPUT ${PROJECT_BINARY_DIR}/common_pch.cc
        CONTENT "")
    add_library(common_pch OBJECT ${PROJECT_BINARY_DIR}/common_pch.cc)
    set_target_properties(common_pch PROPERTIES FOLDER "ObjLibs")
    target_link_libraries(common_pch PUBLIC common_cxx_flags)
    target_precompile_headers(common_pch PRIVATE
        <algorithm>
        <chrono>
        <concepts>
        <deque>
        <format>
        <functional>
        <iostream>
        <limits>
        <map>
        <memory>
        <optional>
        <print>
        <ranges>
        <set>
        <sstream>
        <string>
        <string_view>
        <tuple>
        <type_traits>
        <unordered_map>
        <unordered_set>
        <utility>
        <vector>)
endif()
