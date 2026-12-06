cmake_minimum_required(VERSION 3.22)

project(HOMIES VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Homies
    COMPANY_NAME                "LE2NY"
    COMPANY_WEBSITE             "https://instagram.com/le2nyy"
    BUNDLE_ID                   com.le2ny.homies
    PLUGIN_MANUFACTURER_CODE    Le2n
    PLUGIN_CODE                 Hmie
    FORMATS                     AU VST3 Standalone
    PRODUCT_NAME                "HOMIES"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT  "HOMIES needs the microphone to turn your voice into a choir."
    AU_MAIN_TYPE                kAudioUnitType_Effect
    VST3_CATEGORIES             Fx Pitch Modulation
    COPY_PLUGIN_AFTER_BUILD     FALSE)

juce_add_binary_data(HomiesData SOURCES Resources/homies_crew.png)

target_sources(Homies PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(Homies PRIVATE Source)

target_compile_definitions(Homies PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Homies
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        HomiesData
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
