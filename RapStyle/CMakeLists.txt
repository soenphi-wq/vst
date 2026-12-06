cmake_minimum_required(VERSION 3.22)
project(RapStyle VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------- Plugin 1 : effet audio
juce_add_plugin(RapStyleFX
    COMPANY_NAME "RapStyle"
    PLUGIN_MANUFACTURER_CODE Rsty
    PLUGIN_CODE RsFx
    FORMATS VST3
    PRODUCT_NAME "RapStyle FX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx)

target_sources(RapStyleFX PRIVATE Source/FxPlugin.cpp Source/Common.h Source/Styles.h)

# ---------------------------------------------------------------- Plugin 2 : MIDI + synthé interne
juce_add_plugin(RapStyleMIDI
    COMPANY_NAME "RapStyle"
    PLUGIN_MANUFACTURER_CODE Rsty
    PLUGIN_CODE RsMi
    FORMATS VST3
    PRODUCT_NAME "RapStyle MIDI"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth)

target_sources(RapStyleMIDI PRIVATE Source/MidiPlugin.cpp Source/Common.h Source/Styles.h)

foreach(tgt RapStyleFX RapStyleMIDI)
    target_include_directories(${tgt} PRIVATE Source)
    target_compile_definitions(${tgt} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)
    target_compile_options(${tgt} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    target_link_libraries(${tgt}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endforeach()
