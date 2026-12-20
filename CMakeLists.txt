cmake_minimum_required(VERSION 3.24)

project(JunoMos VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(JUNOMOS_BUILD_PLUGIN "Build the JUCE VST3 and Standalone targets" ON)
set(PLUGINVAL_EXECUTABLE "" CACHE FILEPATH "Optional pluginval executable for the pluginval test")

include(FetchContent)
include(CTest)

if (JUNOMOS_BUILD_PLUGIN)
    # JUCE is pinned to the immutable commit behind tag 9.0.6, the same one Mos-vst uses.
    set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
    set(JUCE_ENABLE_MODULE_SOURCE_GROUPS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        JUCE
        URL            https://github.com/juce-framework/JUCE/archive/654bdbc7a9db0dae90849b44abe91f339e9f0768.tar.gz
        URL_HASH       SHA256=152AC7A137BF738454EE49309AE969D0AE3ABDEEF7EBF1FB0C479C1F9CCC39B9
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

if (BUILD_TESTING)
    set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
    set(CATCH_INSTALL_HELPERS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        Catch2
        URL            https://github.com/catchorg/Catch2/archive/9827c148c397289df17d3967692619a198032a24.tar.gz
        URL_HASH       SHA256=9F37D318E6BDFDCEDEE9260CFD5E769BDC0757D1F8A9AA978461E6BC6454E104
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(Catch2)
endif()

function(junomos_set_warnings target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_subdirectory(dsp)

if (JUNOMOS_BUILD_PLUGIN)
    add_subdirectory(plugin)
endif()

if (BUILD_TESTING)
    add_test(
        NAME DspJuceFree
        COMMAND "${CMAKE_COMMAND}"
            -DDSP_ROOT:PATH=${CMAKE_CURRENT_SOURCE_DIR}/dsp
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/check_dsp_juce_free.cmake"
    )
endif()
