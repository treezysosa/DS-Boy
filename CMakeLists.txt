cmake_minimum_required(VERSION 3.24)
project(DSBoy VERSION 0.2.0 LANGUAGES C CXX)
if(NOT WIN32 OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC"
   OR MSVC_VERSION LESS 1930 OR NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x64"
   OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8
   OR CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION VERSION_LESS "10.0")
    message(FATAL_ERROR "DS BOY requires Visual Studio 2022 or newer with MSVC, Windows 10+ SDK and -A x64")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
find_package(Git REQUIRED)
execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD WORKING_DIRECTORY "${juce_SOURCE_DIR}"
    OUTPUT_VARIABLE juce_revision OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
if(NOT juce_revision STREQUAL "51a8a6d7aeae7326956d747737ccf1575e61e209")
    message(FATAL_ERROR "Unexpected JUCE 8.0.6 source revision")
endif()

juce_add_plugin(DSBoy COMPANY_NAME "Treezy" PLUGIN_MANUFACTURER_CODE Trzy PLUGIN_CODE DsBy
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE FORMATS VST3 Standalone PRODUCT_NAME "DS BOY")
target_sources(DSBoy PRIVATE src/Plugin.cpp
    src/Base.h src/SampleLoader.h src/Analysis.h src/Tempo.h src/TempoControls.h src/Chop.h
    src/Controls.h src/Midi.h src/Effects.h src/Engine.h src/State.h src/Export.h
    src/Palette.h src/SkinPicker.h src/Theme.h src/Wave.h src/Lab.h src/LabWindow.h src/Presets.h src/Editor.h)
target_compile_features(DSBoy PRIVATE cxx_std_17)
target_compile_options(DSBoy PRIVATE /utf-8)
target_compile_definitions(DSBoy PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_USE_FLAC=1 JUCE_USE_OGGVORBIS=1)
target_link_libraries(DSBoy PRIVATE juce::juce_audio_utils juce::juce_dsp)

option(DS_CHECKS "Build Windows smoke tests" OFF)
if(DS_CHECKS)
    enable_testing()
    target_compile_definitions(DSBoy PRIVATE DS_CHECKS=1)
    add_executable(Checks tests/main.cpp)
    target_link_libraries(Checks PRIVATE DSBoy)
    add_test(NAME instrument COMMAND Checks WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    add_executable(FactoryCheck tests/FactoryCheck.cpp)
    target_compile_features(FactoryCheck PRIVATE cxx_std_17)
    target_include_directories(FactoryCheck PRIVATE
        "${juce_SOURCE_DIR}/modules/juce_audio_processors/format_types/VST3_SDK")
    add_dependencies(FactoryCheck DSBoy_VST3)
    add_test(NAME vst3_factory COMMAND FactoryCheck "$<TARGET_FILE:DSBoy_VST3>")
    set_tests_properties(instrument vst3_factory PROPERTIES TIMEOUT 120)
endif()

# Optional local SDK. Never download or redistribute ASIO headers from CI.
set(DS_ASIO_COMMON "" CACHE PATH "Licensed Steinberg ASIO SDK common directory")
if(DS_ASIO_COMMON)
    if(NOT EXISTS "${DS_ASIO_COMMON}/iasiodrv.h")
        message(FATAL_ERROR "DS_ASIO_COMMON must contain iasiodrv.h")
    endif()
    target_include_directories(DSBoy PRIVATE "${DS_ASIO_COMMON}")
    target_compile_definitions(DSBoy PUBLIC JUCE_ASIO=1)
endif()

juce_add_plugin(DSBoyFX COMPANY_NAME "Treezy" PLUGIN_MANUFACTURER_CODE Trzy PLUGIN_CODE DsFx
    IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE FORMATS VST3 PRODUCT_NAME "DS BOY FX")
target_sources(DSBoyFX PRIVATE src/Plugin.cpp)
target_compile_features(DSBoyFX PRIVATE cxx_std_17)
target_compile_options(DSBoyFX PRIVATE /utf-8)
target_compile_definitions(DSBoyFX PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_USE_FLAC=1 JUCE_USE_OGGVORBIS=1)
target_link_libraries(DSBoyFX PRIVATE juce::juce_audio_utils juce::juce_dsp)
