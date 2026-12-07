cmake_minimum_required(VERSION 3.22)
project(ChordPop VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

# ---------------------------------------------------------------------------
# JUCE: use a local checkout if JUCE_DIR is given, otherwise download it
# ---------------------------------------------------------------------------
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(CHORDPOP_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

function(chordpop_setup target)
    target_sources(${target} PRIVATE ${CHORDPOP_SOURCES})
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils
        PUBLIC  juce::juce_recommended_config_flags
                juce::juce_recommended_lto_flags
                juce::juce_recommended_warning_flags)
endfunction()

# ---------------------------------------------------------------------------
# Main plugin: VST3 (and AU on Mac). Registers as an instrument with a silent
# audio output + MIDI out, which is what most DAWs need to route MIDI onwards.
# ---------------------------------------------------------------------------
set(MAIN_FORMATS VST3)
if(APPLE)
    list(APPEND MAIN_FORMATS AU)
endif()

juce_add_plugin(ChordPop
    PRODUCT_NAME "ChordPop"
    COMPANY_NAME "ChordPop"
    BUNDLE_ID com.chordpop.chordpop
    PLUGIN_MANUFACTURER_CODE Cpop
    PLUGIN_CODE Cpp1
    FORMATS ${MAIN_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Tools
    COPY_PLUGIN_AFTER_BUILD FALSE)
chordpop_setup(ChordPop)

# ---------------------------------------------------------------------------
# Mac only: a true AU "MIDI FX" version for Logic Pro's MIDI FX slot
# ---------------------------------------------------------------------------
if(APPLE)
    juce_add_plugin(ChordPopMidiFX
        PRODUCT_NAME "ChordPop MIDI FX"
        COMPANY_NAME "ChordPop"
        BUNDLE_ID com.chordpop.chordpopmidifx
        PLUGIN_MANUFACTURER_CODE Cpop
        PLUGIN_CODE Cpp2
        FORMATS AU
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT TRUE
        COPY_PLUGIN_AFTER_BUILD FALSE)
    chordpop_setup(ChordPopMidiFX)
endif()

# ---------------------------------------------------------------------------
# Offline test of the chord engine (no host needed): ctest
# ---------------------------------------------------------------------------
option(CHORDPOP_TESTS "Build the chord engine tests" ON)
if(CHORDPOP_TESTS)
    juce_add_console_app(ChordPopTests PRODUCT_NAME "ChordPopTests")
    target_sources(ChordPopTests PRIVATE Tests/EngineTests.cpp)
    target_compile_definitions(ChordPopTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(ChordPopTests PRIVATE juce::juce_audio_basics juce::juce_recommended_config_flags)
    enable_testing()
    add_test(NAME ChordEngine COMMAND ChordPopTests)
endif()
