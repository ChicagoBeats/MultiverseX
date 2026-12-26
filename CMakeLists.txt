cmake_minimum_required(VERSION 3.22)
project(MultiverseX2 VERSION 2.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(MVX_VIDEO "Enable video playback on the stage strip" OFF)
include(FetchContent)
# JUCE 7.0.12: last JUCE line targeting older Windows (JUCE 8 needs Win10+)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 7.0.12)
FetchContent_MakeAvailable(JUCE)
juce_add_binary_data(MvxPresets SOURCES Assets/presets.tsv.gz)
set_target_properties(MvxPresets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
juce_add_plugin(MultiverseX2
    COMPANY_NAME "Hazel Bandz" PLUGIN_MANUFACTURER_CODE HzBz PLUGIN_CODE MvX2
    FORMATS VST3 Standalone PRODUCT_NAME "MultiverseX 2"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(MultiverseX2 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp
    Source/Vfx.cpp Source/VfxScenes.cpp Source/Wavetables.cpp Source/VfxCyma.cpp)
target_compile_definitions(MultiverseX2 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 _WIN32_WINNT=0x0601)
target_link_libraries(MultiverseX2 PRIVATE juce::juce_audio_utils juce::juce_dsp MvxPresets
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(MVX_VIDEO)
    target_compile_definitions(MultiverseX2 PUBLIC MVX_VIDEO=1 JUCE_DIRECTSHOW=1)
    target_link_libraries(MultiverseX2 PRIVATE juce::juce_video)
else()
    target_compile_definitions(MultiverseX2 PUBLIC MVX_VIDEO=0)
endif()
