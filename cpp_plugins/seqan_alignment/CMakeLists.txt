cmake_minimum_required(VERSION 3.20)
project(seqan_alignment_plugin VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /std:c++latest)
    add_compile_definitions(GENOMIC_PLUGIN_EXPORTS)
else()
    add_compile_options(-Wall -Wextra -std=c++23 -fPIC)
    add_compile_definitions(GENOMIC_PLUGIN_EXPORTS)
endif()

add_library(seqan_alignment SHARED src/alignment_plugin.cpp)

target_include_directories(seqan_alignment PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
)

# Link nlohmann/json
if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(seqan_alignment PRIVATE nlohmann_json::nlohmann_json)
endif()

set_target_properties(seqan_alignment PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/../build
)

if(WIN32)
    set_target_properties(seqan_alignment PROPERTIES PREFIX "" SUFFIX ".dll")
elseif(APPLE)
    set_target_properties(seqan_alignment PROPERTIES PREFIX "" SUFFIX ".dylib")
else()
    set_target_properties(seqan_alignment PROPERTIES PREFIX "" SUFFIX ".so")
endif()
