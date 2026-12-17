cmake_minimum_required(VERSION 3.22)

project(INFINITY_POLY VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: build the C++ runtime into the app and plugin, so nothing extra has to be installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# macOS: one universal build for Apple Silicon and Intel, macOS 10.13 and later.
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
endif()

# JUCE: use a local JUCE folder if present, otherwise download it.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.10
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# Standalone app + VST3 on every platform; AU as well on macOS (Logic, GarageBand).
set(POLY_FORMATS Standalone VST3)
if(APPLE)
    list(APPEND POLY_FORMATS AU)
endif()

juce_add_plugin(InfinityPoly
    COMPANY_NAME "VOG Audio"
    COMPANY_WEBSITE ""
    BUNDLE_ID "com.vogaudio.infinitypoly"
    PLUGIN_MANUFACTURER_CODE VogA
    PLUGIN_CODE IPly
    PRODUCT_NAME "INFINITY POLY"
    VERSION ${PROJECT_VERSION}
    FORMATS ${POLY_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE)

juce_add_binary_data(InfinityPolyData
    HEADER_NAME PolyBinaryData.h
    NAMESPACE PolyBinaryData
    SOURCES
        Resources/Fonts/Orbitron.ttf
        Resources/Fonts/IBMPlexMono-Regular.ttf
        Resources/Fonts/IBMPlexMono-Bold.ttf)

target_sources(InfinityPoly PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(InfinityPoly PRIVATE Source)

target_compile_definitions(InfinityPoly PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(InfinityPoly
    PRIVATE
        InfinityPolyData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- Optional self-test: renders audio and window pictures without a host ----
option(POLY_BUILD_TESTS "Build the INFINITY POLY self-test" OFF)
if(POLY_BUILD_TESTS)
    juce_add_console_app(PolySelfTest PRODUCT_NAME "PolySelfTest")
    target_sources(PolySelfTest PRIVATE tests/SelfTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(PolySelfTest PRIVATE Source)
    target_compile_definitions(PolySelfTest PRIVATE
        JucePlugin_Name="INFINITY POLY" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(PolySelfTest PRIVATE InfinityPolyData juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
    juce_add_console_app(PolyRenderDemo PRODUCT_NAME "PolyRenderDemo")
    target_sources(PolyRenderDemo PRIVATE tests/RenderDemo.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(PolyRenderDemo PRIVATE Source)
    target_compile_definitions(PolyRenderDemo PRIVATE
        JucePlugin_Name="INFINITY POLY" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(PolyRenderDemo PRIVATE InfinityPolyData juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
    enable_testing()
    add_test(NAME PolySelfTest COMMAND PolySelfTest ${CMAKE_BINARY_DIR}/selftest)
endif()
