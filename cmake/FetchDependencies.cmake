# cmake/FetchDependencies.cmake
include(FetchContent)

function(fetch_seqan3)
    message(STATUS "Fetching SeqAn3...")
    FetchContent_Declare(
        seqan3
        GIT_REPOSITORY https://github.com/seqan/seqan3.git
        GIT_TAG        3.3.0
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(seqan3)
endfunction()

function(fetch_nlohmann_json)
    message(STATUS "Fetching nlohmann/json...")
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG        v3.11.3
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
endfunction()

function(fetch_catch2)
    message(STATUS "Fetching Catch2...")
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.5.4
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(Catch2)
endfunction()