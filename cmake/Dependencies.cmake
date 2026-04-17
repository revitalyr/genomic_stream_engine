# Dependencies.cmake - CMake dependency management using FetchContent

include(FetchContent)

# ============================================================================
# nlohmann/json - JSON library
# ============================================================================
function(fetch_nlohmann_json)
    message(STATUS "Fetching nlohmann/json...")
    
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
        GIT_SHALLOW TRUE
    )
    
    # Configure options
    set(JSON_BuildTests OFF CACHE INTERNAL "")
    set(JSON_Install OFF CACHE INTERNAL "")
    
    FetchContent_MakeAvailable(nlohmann_json)
    
    # Create alias for consistent usage
    if(NOT TARGET nlohmann_json::nlohmann_json)
        add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
    endif()
    
    message(STATUS "nlohmann/json fetched: ${nlohmann_json_SOURCE_DIR}")
endfunction()

# ============================================================================
# SeqAn3 - Sequence analysis library
# ============================================================================
function(fetch_seqan3)
    # Check for SEQAN3_ROOT environment variable
    set(SEQAN3_ROOT "$ENV{SEQAN3_ROOT}")
    if(SEQAN3_ROOT)
        message(STATUS "Using SeqAn3 from SEQAN3_ROOT: ${SEQAN3_ROOT}")
        
        # SeqAn3 needs SDSL-lite
        if(NOT DEFINED SDSL_ROOT)
            set(SDSL_ROOT "${SEQAN3_ROOT}/submodules/sdsl-lite")
        endif()
        
        if(NOT EXISTS "${SDSL_ROOT}")
            # Try to find SDSL elsewhere
            fetch_sdsl()
            set(SDSL_INCLUDE "${sdsl_SOURCE_DIR}/include")
        else()
            set(SDSL_INCLUDE "${SDSL_ROOT}/include")
            # Create sdsl target
            if(NOT TARGET sdsl::sdsl)
                add_library(sdsl::sdsl INTERFACE IMPORTED)
                set_target_properties(sdsl::sdsl PROPERTIES
                    INTERFACE_INCLUDE_DIRECTORIES "${SDSL_INCLUDE}"
                )
            endif()
        endif()
        
        # Create SeqAn3 interface library
        if(NOT TARGET seqan3::seqan3)
            add_library(seqan3::seqan3 INTERFACE IMPORTED)
            set_target_properties(seqan3::seqan3 PROPERTIES
                INTERFACE_INCLUDE_DIRECTORIES "${SEQAN3_ROOT}/include;${SDSL_INCLUDE}"
                INTERFACE_COMPILE_FEATURES cxx_std_20
            )
            
            if(ZLIB_FOUND)
                target_link_libraries(seqan3::seqan3 INTERFACE ZLIB::ZLIB)
                target_compile_definitions(seqan3::seqan3 INTERFACE SEQAN3_HAS_ZLIB)
            endif()
            
            # Set source dir variable for compatibility
            set(seqan3_SOURCE_DIR "${SEQAN3_ROOT}" CACHE INTERNAL "SeqAn3 source directory")
        endif()
        
        message(STATUS "SeqAn3 configured from local path")
        return()
    endif()
    
    # Check if already available via system
    if(GSE_USE_SYSTEM_DEPS)
        find_package(SeqAn3 QUIET)
        if(SeqAn3_FOUND)
            message(STATUS "SeqAn3 found via system: ${SeqAn3_INCLUDE_DIRS}")
            return()
        endif()
    endif()
    
    message(STATUS "Fetching SeqAn3...")
    
    # SeqAn3 depends on SDSL-lite
    fetch_sdsl()
    
    FetchContent_Declare(
        seqan3
        GIT_REPOSITORY https://github.com/seqan/seqan3.git
        GIT_TAG 3.3.0
        GIT_SHALLOW TRUE
    )
    
    FetchContent_MakeAvailable(seqan3)
    
    # Create interface library only if not already exists
    if(NOT TARGET seqan3::seqan3)
        add_library(seqan3::seqan3 INTERFACE IMPORTED)
        set_target_properties(seqan3::seqan3 PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${seqan3_SOURCE_DIR}/include;${sdsl_SOURCE_DIR}/include"
            INTERFACE_COMPILE_FEATURES cxx_std_20
        )
        
        if(ZLIB_FOUND)
            target_link_libraries(seqan3::seqan3 INTERFACE ZLIB::ZLIB)
            target_compile_definitions(seqan3::seqan3 INTERFACE SEQAN3_HAS_ZLIB)
        endif()
    else()
        message(STATUS "seqan3::seqan3 target already exists, skipping creation")
    endif()
    
    message(STATUS "SeqAn3 fetched: ${seqan3_SOURCE_DIR}")
endfunction()

# ============================================================================
# SDSL-lite - Succinct data structures (SeqAn3 dependency)
# ============================================================================
function(fetch_sdsl)
    message(STATUS "Fetching SDSL-lite (SeqAn3 dependency)...")
    
    FetchContent_Declare(
        sdsl
        GIT_REPOSITORY https://github.com/xxsds/sdsl-lite.git
        GIT_TAG v3.0.3
        GIT_SHALLOW TRUE
    )
    
    # SDSL doesn't have a CMakeLists.txt in the root, so we just populate
    FetchContent_GetProperties(sdsl)
    if(NOT sdsl_POPULATED)
        FetchContent_Populate(sdsl)
    endif()
    
    # Create interface library
    add_library(sdsl::sdsl INTERFACE IMPORTED)
    set_target_properties(sdsl::sdsl PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${sdsl_SOURCE_DIR}/include"
    )
    
    message(STATUS "SDSL-lite fetched: ${sdsl_SOURCE_DIR}")
endfunction()

# ============================================================================
# Catch2 v3 - Testing framework
# ============================================================================
function(fetch_catch2)
    message(STATUS "Fetching Catch2 v3...")
    
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.2
        GIT_SHALLOW TRUE
    )
    
    # Configure options
    set(CATCH_INSTALL_DOCS OFF CACHE INTERNAL "")
    set(CATCH_INSTALL_EXTRAS OFF CACHE INTERNAL "")
    set(CATCH_BUILD_TESTING OFF CACHE INTERNAL "")
    
    FetchContent_MakeAvailable(Catch2)
    
    # Include Catch2 CMake module for test discovery
    list(APPEND CMAKE_MODULE_PATH ${Catch2_SOURCE_DIR}/extras)
    
    message(STATUS "Catch2 v3 fetched: ${Catch2_SOURCE_DIR}")
endfunction()

# ============================================================================
# fmt - String formatting (optional, for better error messages)
# ============================================================================
function(fetch_fmt)
    message(STATUS "Fetching fmt...")
    
    FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt.git
        GIT_TAG 10.2.1
        GIT_SHALLOW TRUE
    )
    
    # Configure options
    set(FMT_TEST OFF CACHE INTERNAL "")
    set(FMT_DOC OFF CACHE INTERNAL "")
    
    FetchContent_MakeAvailable(fmt)
    
    message(STATUS "fmt fetched: ${fmt_SOURCE_DIR}")
endfunction()

# ============================================================================
# spdlog - Logging library (optional)
# ============================================================================
function(fetch_spdlog)
    message(STATUS "Fetching spdlog...")
    
    FetchContent_Declare(
        spdlog
        GIT_REPOSITORY https://github.com/gabime/spdlog.git
        GIT_TAG v1.13.0
        GIT_SHALLOW TRUE
    )
    
    # Configure options
    set(SPDLOG_BUILD_EXAMPLE OFF CACHE INTERNAL "")
    set(SPDLOG_INSTALL OFF CACHE INTERNAL "")
    
    FetchContent_MakeAvailable(spdlog)
    
    message(STATUS "spdlog fetched: ${spdlog_SOURCE_DIR}")
endfunction()

# ============================================================================
# HTSlib - BAM/VCF/CRAM support
# Note: HTSlib doesn't have CMake support, so we use ExternalProject
# ============================================================================
function(fetch_htslib)
    if(NOT GSE_USE_HTSLIB)
        return()
    endif()
    
    message(STATUS "HTSlib will need to be installed via package manager:")
    message(STATUS "  Ubuntu/Debian: sudo apt-get install libhts-dev")
    message(STATUS "  macOS: brew install htslib")
    message(STATUS "  Windows: Use vcpkg: vcpkg install htslib")
endfunction()

# ============================================================================
# Find or fetch dependency helper
# ============================================================================
function(find_or_fetch PACKAGE_NAME FETCH_FUNCTION)
    if(GSE_USE_SYSTEM_DEPS)
        find_package(${PACKAGE_NAME} QUIET)
        if(${PACKAGE_NAME}_FOUND)
            message(STATUS "Using system ${PACKAGE_NAME}")
            return()
        endif()
    endif()
    
    # Call the fetch function
    cmake_language(CALL ${FETCH_FUNCTION})
endfunction()
