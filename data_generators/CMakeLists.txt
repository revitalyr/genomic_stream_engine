cmake_minimum_required(VERSION 3.20)
project(genomic_data_generators VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for modern C++
if(MSVC)
    add_compile_options(/W4 /std:c++latest)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2)
    endif()
else()
    add_compile_options(-Wall -Wextra -std=c++23)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -march=native)
    endif()
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/fastq_generator.cpp
    src/bam_generator.cpp
    src/vcf_generator.cpp
)

# Create static library
add_library(genomic_generators STATIC ${SOURCES})

# Link nlohmann/json
if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(genomic_generators PUBLIC nlohmann_json::nlohmann_json)
elseif(TARGET nlohmann_json)
    target_link_libraries(genomic_generators PUBLIC nlohmann_json)
else()
    # Fallback: include as header-only
    target_include_directories(genomic_generators PUBLIC ${nlohmann_json_SOURCE_DIR}/include)
endif()

# Create generator CLI executable
add_executable(generator_cli src/main.cpp)
target_link_libraries(generator_cli genomic_generators)

# Set output directory
set_target_properties(generator_cli PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/bin
)

# Install targets
install(TARGETS genomic_generators generator_cli
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)
