# FindSeqAn3.cmake - Find SeqAn3 library
#
# This module tries to find SeqAn3 in the following order:
# 1. System installation (via find_package)
# 2. Environment variable SEQAN3_ROOT
# 3. Common installation paths
#
# Variables:
#   SeqAn3_FOUND - System has SeqAn3
#   SeqAn3_INCLUDE_DIRS - Include directories
#   SeqAn3_VERSION - Version string

include(FindPackageHandleStandardArgs)

# Try to find via pkg-config first
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PC_SEQAN3 seqan3-3 QUIET)
endif()

# Find include directory
find_path(SeqAn3_INCLUDE_DIR
    NAMES seqan3/version.hpp
    HINTS
        ${PC_SEQAN3_INCLUDEDIR}
        ${PC_SEQAN3_INCLUDE_DIRS}
        $ENV{SEQAN3_ROOT}/include
        ${SEQAN3_ROOT}/include
        ${CONAN_INCLUDE_DIRS_SEQAN}/include
        ${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include
    PATHS
        /usr/include
        /usr/local/include
        /opt/homebrew/include
        ~/homebrew/include
        ${CMAKE_PREFIX_PATH}/include
)

# Extract version if found
if(SeqAn3_INCLUDE_DIR)
    file(STRINGS "${SeqAn3_INCLUDE_DIR}/seqan3/version.hpp" 
        SEQAN3_VERSION_DEFINE REGEX "^#define SEQAN3_VERSION_(MAJOR|MINOR|PATCH)")
    
    string(REGEX REPLACE ".*SEQAN3_VERSION_MAJOR ([0-9]+).*" "\\1" 
        SeqAn3_VERSION_MAJOR "${SEQAN3_VERSION_DEFINE}")
    string(REGEX REPLACE ".*SEQAN3_VERSION_MINOR ([0-9]+).*" "\\1" 
        SeqAn3_VERSION_MINOR "${SEQAN3_VERSION_DEFINE}")
    string(REGEX REPLACE ".*SEQAN3_VERSION_PATCH ([0-9]+).*" "\\1" 
        SeqAn3_VERSION_PATCH "${SEQAN3_VERSION_DEFINE}")
    
    set(SeqAn3_VERSION "${SeqAn3_VERSION_MAJOR}.${SeqAn3_VERSION_MINOR}.${SeqAn3_VERSION_PATCH}")
endif()

# Check for required dependencies
if(SeqAn3_INCLUDE_DIR)
    # SeqAn3 requires C++20
    if(CMAKE_CXX_STANDARD LESS 20)
        message(WARNING "SeqAn3 requires C++20 or later, but CMAKE_CXX_STANDARD is ${CMAKE_CXX_STANDARD}")
    endif()
    
    # Check for required compiler features
    include(CheckCXXSourceCompiles)
    check_cxx_source_compiles("
        #include <seqan3/core/platform.hpp>
        int main() { return 0; }
    " SEQAN3_PLATFORM_TEST)
endif()

find_package_handle_standard_args(SeqAn3
    REQUIRED_VARS SeqAn3_INCLUDE_DIR
    VERSION_VAR SeqAn3_VERSION
    FAIL_MESSAGE "SeqAn3 not found. Set SEQAN3_ROOT or use FetchContent"
)

if(SeqAn3_FOUND)
    set(SeqAn3_INCLUDE_DIRS ${SeqAn3_INCLUDE_DIR})
    
    if(NOT TARGET seqan3::seqan3)
        add_library(seqan3::seqan3 INTERFACE IMPORTED)
        set_target_properties(seqan3::seqan3 PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${SeqAn3_INCLUDE_DIRS}"
            INTERFACE_COMPILE_FEATURES cxx_std_20
        )
        
        # Add compile definitions for optional dependencies
        if(ZLIB_FOUND)
            target_link_libraries(seqan3::seqan3 INTERFACE ZLIB::ZLIB)
            target_compile_definitions(seqan3::seqan3 INTERFACE SEQAN3_HAS_ZLIB)
        endif()
    endif()
endif()

mark_as_advanced(
    SeqAn3_INCLUDE_DIR
    SeqAn3_VERSION
)
