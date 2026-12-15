cmake_minimum_required(VERSION 3.22)

project(HarmonicBassEnhancer VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(HARMONIC_FETCH_JUCE "Fetch JUCE 9.0.2 when JUCE_DIR is not supplied" ON)
set(JUCE_DIR "" CACHE PATH "Path to a JUCE source tree or CMake package")

if(JUCE_DIR)
    if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
        add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
    else()
        find_package(JUCE CONFIG REQUIRED PATHS "${JUCE_DIR}" NO_DEFAULT_PATH)
    endif()
elseif(HARMONIC_FETCH_JUCE)
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.2
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
else()
    find_package(JUCE CONFIG REQUIRED)
endif()

juce_add_plugin(HarmonicBassEnhancer
    COMPANY_NAME "Harmonic Audio"
    BUNDLE_ID "audio.harmonic.bassenhancer"
    PLUGIN_MANUFACTURER_CODE Hrmn
    PLUGIN_CODE HEnh
    PRODUCT_NAME "Harmonic Bass Enhancer"
    DESCRIPTION "RBass-style harmonic bass enhancer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3 Standalone
)

target_sources(HarmonicBassEnhancer PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

juce_generate_juce_header(HarmonicBassEnhancer)

target_compile_definitions(HarmonicBassEnhancer
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(HarmonicBassEnhancer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
