cmake_minimum_required(VERSION 3.22)
project(PtKeyDetect VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PtKeyDetect
    COMPANY_NAME "pt"
    PLUGIN_MANUFACTURER_CODE PtKd
    PLUGIN_CODE Kdl1
    FORMATS VST3
    PRODUCT_NAME "ptKeyDetect Lite"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Analyzer
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(PtKeyDetect PRIVATE Source/PluginProcessor.cpp)
target_compile_definitions(PtKeyDetect PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_compile_options(PtKeyDetect PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
target_link_libraries(PtKeyDetect PRIVATE
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
