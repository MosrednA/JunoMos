# Manufacturer code, plugin code and bundle id are permanent once a build has
# been used in a DAW project.
juce_add_plugin(JunoMos
    COMPANY_NAME                MosrednA
    BUNDLE_ID                   com.mosredna.junomos
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    MsrA
    PLUGIN_CODE                 Jnmo
    FORMATS                     VST3 AU Standalone
    PRODUCT_NAME                "JunoMos"
    VST3_CATEGORIES             Instrument Synth
)

# The panel's typeface: Lexend, under the SIL Open Font License (fonts/OFL.txt).
juce_add_binary_data(JunoMos_fonts
    HEADER_NAME PanelFonts.h
    NAMESPACE   panelFonts
    SOURCES     fonts/Lexend-Regular.ttf fonts/Lexend-SemiBold.ttf
)

target_sources(JunoMos PRIVATE
    Editor.cpp
    Editor.h
    OutputView.h
    Panel.cpp
    Panel.h
    PanelParameters.cpp
    PanelParameters.h
    PresetLibrary.cpp
    PresetLibrary.h
    Processor.cpp
    Processor.h
    WindowScale.cpp
    WindowScale.h
    ui/BendLever.cpp
    ui/BendLever.h
    ui/DropDown.cpp
    ui/DropDown.h
    ui/Fader.cpp
    ui/Fader.h
    ui/Glyphs.cpp
    ui/Glyphs.h
    ui/Help.cpp
    ui/Help.h
    ui/LedButton.cpp
    ui/LedButton.h
    ui/Logo.cpp
    ui/Logo.h
    ui/ModWheel.cpp
    ui/ModWheel.h
    ui/PresetBrowser.cpp
    ui/PresetBrowser.h
    ui/PresetStrip.cpp
    ui/PresetStrip.h
    ui/PresetWidgets.cpp
    ui/PresetWidgets.h
    ui/Scope.cpp
    ui/Scope.h
    ui/Segments.cpp
    ui/Segments.h
    ui/SlideSwitch.cpp
    ui/SlideSwitch.h
    ui/Style.cpp
    ui/Style.h
)

target_link_libraries(JunoMos
    PRIVATE
        JunoMos_fonts
        junomos_dsp
        juce::juce_audio_utils
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
target_compile_features(JunoMos PRIVATE cxx_std_20)
target_compile_definitions(JunoMos
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

# Renders the panel to a PNG without a host, so its look can be checked from
# the command line (docs/panel.md).
add_executable(JunoMos_snapshot ui/tools/snapshot.cpp)
target_link_libraries(JunoMos_snapshot PRIVATE JunoMos junomos_dsp)
target_include_directories(JunoMos_snapshot
    PRIVATE $<TARGET_PROPERTY:JunoMos,INCLUDE_DIRECTORIES>)
target_compile_definitions(JunoMos_snapshot
    PRIVATE $<TARGET_PROPERTY:JunoMos,COMPILE_DEFINITIONS>)
target_compile_features(JunoMos_snapshot PRIVATE cxx_std_20)

# The parts of the shell that a host or a folder of files would show.
if (BUILD_TESTING)
    add_executable(junomos_plugin_tests tests/plugin_tests.cpp)
    target_link_libraries(junomos_plugin_tests PRIVATE JunoMos junomos_dsp Catch2::Catch2)
    target_include_directories(junomos_plugin_tests
        PRIVATE $<TARGET_PROPERTY:JunoMos,INCLUDE_DIRECTORIES>)
    target_compile_definitions(junomos_plugin_tests
        PRIVATE $<TARGET_PROPERTY:JunoMos,COMPILE_DEFINITIONS>)
    target_compile_features(junomos_plugin_tests PRIVATE cxx_std_20)
    add_test(NAME junomos_plugin_tests COMMAND junomos_plugin_tests)
endif()

# The preset reader, through the tool that loads a preset by name: a file from
# a later build, with controls and a tag this build does not know, is listed;
# one whose value for a known control is not a number is not.
if (BUILD_TESTING)
    add_test(
        NAME JunoMos_preset_from_a_later_build
        COMMAND JunoMos_snapshot "${CMAKE_CURRENT_BINARY_DIR}/preset-test.png"
            --presets "${CMAKE_CURRENT_SOURCE_DIR}/tests/presets" --load "From A Later Build"
    )
    add_test(
        NAME JunoMos_preset_not_a_number
        COMMAND JunoMos_snapshot "${CMAKE_CURRENT_BINARY_DIR}/preset-test.png"
            --presets "${CMAKE_CURRENT_SOURCE_DIR}/tests/presets" --load "Not A Number"
    )
    set_tests_properties(JunoMos_preset_not_a_number PROPERTIES WILL_FAIL TRUE)
endif()

if (BUILD_TESTING AND PLUGINVAL_EXECUTABLE)
    add_test(
        NAME JunoMos_pluginval
        COMMAND "${PLUGINVAL_EXECUTABLE}"
            --validate-in-process
            --strictness-level 5
            "$<TARGET_FILE:JunoMos_VST3>"
    )
endif()
