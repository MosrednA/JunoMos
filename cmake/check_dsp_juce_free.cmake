# Fails when anything under dsp/ mentions the plugin framework, comments
# included. The DSP has to build and render without a plugin host.

file(GLOB_RECURSE sources "${DSP_ROOT}/*.h" "${DSP_ROOT}/*.cpp")
set(offenders "")

foreach(source IN LISTS sources)
    file(READ "${source}" text)
    string(TOLOWER "${text}" lower)
    string(FIND "${lower}" "juce" position)

    if (NOT position EQUAL -1)
        list(APPEND offenders "${source}")
    endif()
endforeach()

if (offenders)
    string(REPLACE ";" "\n  " listing "${offenders}")
    message(FATAL_ERROR "The DSP must not mention the plugin framework:\n  ${listing}")
endif()
