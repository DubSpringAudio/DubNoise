cmake_minimum_required(VERSION 3.22)

project(DUBNOISE VERSION 0.1.0)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
)

FetchContent_MakeAvailable(JUCE)

set(DUBNOISE_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/NoiseGenerator.cpp
    Source/ResonatorBank.cpp
)

set(DUBNOISE_HEADERS
    Source/PluginProcessor.h
    Source/PluginEditor.h
    Source/NoiseGenerator.h
    Source/ResonatorBank.h
)

juce_add_plugin(DUBNOISE
    COMPANY_NAME DubNoiseAudio
    BUNDLE_ID com.dubnoise.audio
    PLUGIN_MANUFACTURER_CODE DbNs
    PLUGIN_CODE DbN1
    PRODUCT_NAME "DUBNOISE"
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
)

juce_add_plugin(DUBNOISE_FX
    COMPANY_NAME DubNoiseAudio
    BUNDLE_ID com.dubnoise.audio.fx
    PLUGIN_MANUFACTURER_CODE DbNs
    PLUGIN_CODE DbF1
    PRODUCT_NAME "DUBNOISE FX"
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
)

foreach(target DUBNOISE DUBNOISE_FX)

    target_sources(${target}
        PRIVATE
        ${DUBNOISE_SOURCES}
        ${DUBNOISE_HEADERS}
    )

    target_compile_features(${target} PRIVATE cxx_std_17)

    target_compile_definitions(${target}
        PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
    )

    target_link_libraries(${target}
        PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
    )

endforeach()

# Generates JuceHeader.h for both targets (needed by all #include <JuceHeader.h>)
juce_generate_juce_header(DUBNOISE)
juce_generate_juce_header(DUBNOISE_FX)

target_compile_definitions(DUBNOISE
    PRIVATE DUBNOISE_IS_FX=0
)

target_compile_definitions(DUBNOISE_FX
    PRIVATE DUBNOISE_IS_FX=1
)
