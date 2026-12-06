cmake_minimum_required(VERSION 3.22)
project(ResonanzExciter VERSION 1.0.0 LANGUAGES C CXX)
if(NOT WIN32)
    message(FATAL_ERROR "Resonanz Exciter VST3 is configured for Windows only.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ResonanzExciter
    COMPANY_NAME "Resonanz Audio"
    BUNDLE_ID "audio.resonanz.exciter"
    PLUGIN_MANUFACTURER_CODE Rsnz
    PLUGIN_CODE Rex1
    PRODUCT_NAME "Resonanz Exciter"
    FORMATS VST3
    VST3_CATEGORIES Fx Distortion
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(ResonanzExciter)
target_sources(ResonanzExciter PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(ResonanzExciter PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ResonanzExciter PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
enable_testing()
add_executable(ResonanzDspTests Tests/DspTests.cpp)
target_include_directories(ResonanzDspTests PRIVATE Source)
add_test(NAME OutputSafetyAndModalModel COMMAND ResonanzDspTests)
