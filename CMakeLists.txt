cmake_minimum_required(VERSION 3.22)

# Universal binary: works on Apple Silicon and Intel Macs
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

project(OutColdChordGenerator VERSION 1.3.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use a local JUCE copy if given (-DJUCE_DIR=...), otherwise download JUCE 8.0.4
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(OC_FORMATS VST3 AU)   # VST3 for Reason, AU for Logic / GarageBand
else()
    set(OC_FORMATS VST3)
endif()

juce_add_plugin(OutColdChordGenerator
    COMPANY_NAME             "OutCold"
    PLUGIN_MANUFACTURER_CODE Vibe
    PLUGIN_CODE              OcCg
    PRODUCT_NAME             "OutCold Chord Generator"
    FORMATS                  ${OC_FORMATS}
    IS_SYNTH                 TRUE
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    VST3_CATEGORIES          Instrument Synth Generator
    AU_MAIN_TYPE             kAudioUnitType_MusicDevice
    BUNDLE_ID                com.outcold.chordgenerator
    COPY_PLUGIN_AFTER_BUILD  TRUE)

juce_generate_juce_header(OutColdChordGenerator)

juce_add_binary_data(OutColdChordAssets SOURCES Assets/logo.png)

target_sources(OutColdChordGenerator PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(OutColdChordGenerator PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(OutColdChordGenerator
    PRIVATE
        OutColdChordAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
