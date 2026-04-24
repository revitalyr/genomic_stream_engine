cmake_minimum_required(VERSION 3.20)
project(htslib_coverage_plugin VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(HTSlib htslib QUIET)
endif()

if(MSVC)
    add_compile_options(/W4 /std:c++latest)
    add_compile_definitions(GENOMIC_PLUGIN_EXPORTS)
else()
    add_compile_options(-Wall -Wextra -std=c++23 -fPIC)
    add_compile_definitions(GENOMIC_PLUGIN_EXPORTS)
endif()

add_library(htslib_coverage SHARED src/coverage_plugin.cpp)

target_include_directories(htslib_coverage PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
)

if(HTSlib_FOUND)
    target_include_directories(htslib_coverage PRIVATE ${HTSlib_INCLUDE_DIRS})
endif()

# Link nlohmann/json
if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(htslib_coverage PRIVATE nlohmann_json::nlohmann_json)
endif()

if(HTSlib_FOUND)
    target_link_libraries(htslib_coverage ${HTSlib_LIBRARIES})
endif()

set_target_properties(htslib_coverage PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/../build
)

if(WIN32)
    set_target_properties(htslib_coverage PROPERTIES PREFIX "" SUFFIX ".dll")
elseif(APPLE)
    set_target_properties(htslib_coverage PROPERTIES PREFIX "" SUFFIX ".dylib")
else()
    set_target_properties(htslib_coverage PROPERTIES PREFIX "" SUFFIX ".so")
endif()
