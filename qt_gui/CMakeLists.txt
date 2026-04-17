cmake_minimum_required(VERSION 3.20)
project(GenomicEngineQt6 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# Enable automatic MOC, UIC, and RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../cpp_plugins/include)

# Source files
set(GUI_SOURCES
    main.cpp
    MainWindow.cpp
    MainWindow.h
)

set(PLUGIN_SOURCES
    ../cpp_plugins/src/fastq_parser.cpp
    ../cpp_plugins/src/kmer_index.cpp
    ../cpp_plugins/src/genomic_engine.cpp
)

# Create executable
add_executable(genomic_engine_qt6
    ${GUI_SOURCES}
    ${PLUGIN_SOURCES}
)

# Link Qt6 libraries
target_link_libraries(genomic_engine_qt6 PRIVATE
    Qt6::Core
    Qt6::Widgets
)

# Compiler flags for C++20 modules
if(MSVC)
    target_compile_options(genomic_engine_qt6 PRIVATE 
        /W4 /permissive- 
        /experimental:module /std:c++latest
    )
    # Set proper runtime library for Release
    set_property(TARGET genomic_engine_qt6 PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
else()
    target_compile_options(genomic_engine_qt6 PRIVATE -Wall -Wextra -std=c++23 -fmodules-ts)
endif()

# Set output directory based on build type
set_target_properties(genomic_engine_qt6 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_CURRENT_SOURCE_DIR}/../target/debug
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_CURRENT_SOURCE_DIR}/../target/release
)
