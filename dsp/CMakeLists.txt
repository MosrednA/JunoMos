add_library(junomos_dsp STATIC
    src/chorus.cpp
    src/decimator.cpp
    src/engine.cpp
    src/presets.cpp
    src/voice.cpp
)
target_include_directories(junomos_dsp PUBLIC include)
target_compile_features(junomos_dsp PUBLIC cxx_std_20)
junomos_set_warnings(junomos_dsp)

# Offline render: a patch and some notes to a WAV file.
add_executable(junomos_render tools/render.cpp)
target_link_libraries(junomos_render PRIVATE junomos_dsp)
junomos_set_warnings(junomos_render)

# Prints what the service procedure would read on its scope and counter.
add_executable(junomos_calibrate tools/calibrate.cpp)
target_link_libraries(junomos_calibrate PRIVATE junomos_dsp)
junomos_set_warnings(junomos_calibrate)

if (BUILD_TESTING)
    add_executable(junomos_dsp_tests
        tests/arpeggio_tests.cpp
        tests/dco_tests.cpp
        tests/engine_tests.cpp
        tests/extras_tests.cpp
        tests/lfo2_tests.cpp
        tests/math_tests.cpp
        tests/output_tests.cpp
        tests/panel_laws_tests.cpp
        tests/preset_tests.cpp
        tests/vcf_tests.cpp
    )
    target_link_libraries(junomos_dsp_tests PRIVATE junomos_dsp Catch2::Catch2WithMain)
    junomos_set_warnings(junomos_dsp_tests)
    add_test(NAME junomos_dsp_tests COMMAND junomos_dsp_tests)
endif()
