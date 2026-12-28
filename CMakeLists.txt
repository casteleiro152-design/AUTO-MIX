cmake_minimum_required(VERSION 3.22)

project(AutoMixStageStudio VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AutoMixStageStudio
    COMPANY_NAME "CyberMix Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Cmix
    PLUGIN_CODE Amss
    FORMATS VST3 Standalone
    PRODUCT_NAME "AutoMix Stage Studio"
)

juce_generate_juce_header(AutoMixStageStudio)

target_sources(AutoMixStageStudio
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/StageLookAndFeel.cpp
        Source/StageLookAndFeel.h
        Source/StageEngine.cpp
        Source/StageEngine.h
        Source/StageHub.h
        Source/PresetManager.cpp
        Source/PresetManager.h
)

target_compile_definitions(AutoMixStageStudio
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(AutoMixStageStudio
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
