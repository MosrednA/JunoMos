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
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "JunoMos"
    VST3_CATEGORIES             Instrument Synth
)

target_sources(JunoMos PRIVATE
    Editor.cpp
    Editor.h
    Processor.cpp
    Processor.h
)

target_link_libraries(JunoMos
    PRIVATE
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

if (BUILD_TESTING AND PLUGINVAL_EXECUTABLE)
    add_test(
        NAME JunoMos_pluginval
        COMMAND "${PLUGINVAL_EXECUTABLE}"
            --validate-in-process
            --strictness-level 5
            "$<TARGET_FILE:JunoMos_VST3>"
    )
endif()
