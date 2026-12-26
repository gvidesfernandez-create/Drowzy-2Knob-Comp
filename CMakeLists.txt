cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
project(Drowzy2KnobComp VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime estático en Windows: el usuario final no necesita instalar el redistribuible
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(DROWZY_BUILD_PLUGIN "Compilar VST3 y Standalone (necesita JUCE)" ON)
set(JUCE_PATH "" CACHE PATH "Copia local de JUCE; si se deja vacío se descarga")

enable_testing()
add_executable(drowzy_dsp_tests tests/dsp_tests.cpp)
add_test(NAME dsp COMMAND drowzy_dsp_tests)

if(NOT DROWZY_BUILD_PLUGIN)
    return()
endif()

if(JUCE_PATH)
    add_subdirectory("${JUCE_PATH}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.17-security
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Drowzy2KnobComp
    COMPANY_NAME "Drowzy JG"
    PRODUCT_NAME "Drowzy 2Knob Comp"
    PLUGIN_MANUFACTURER_CODE DrJG
    PLUGIN_CODE D2kc
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Dynamics
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(DrowzyAssets SOURCES
    assets/background.jpg
    assets/knob_left_cap.png
    assets/knob_left_light.png
    assets/knob_left_pointer.png
    assets/knob_right_cap.png
    assets/knob_right_light.png
    assets/knob_right_pointer.png
    assets/switch_lever.png)
set_target_properties(DrowzyAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(Drowzy2KnobComp PRIVATE
    Source/Parameters.cpp
    Source/PluginProcessor.cpp
    Source/UI/PluginEditor.cpp)

target_compile_definitions(Drowzy2KnobComp PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Drowzy2KnobComp
    PRIVATE
        DrowzyAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
