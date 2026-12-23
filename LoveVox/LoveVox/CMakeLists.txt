cmake_minimum_required(VERSION 3.22)
project(LoveVox VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8)   # acentos en los textos
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# El producto es solo Windows x64. LOVEVOX_DEV_BUILD permite comprobar el código en Linux.
option(LOVEVOX_DEV_BUILD "Compilacion de prueba fuera de Windows" OFF)
if(APPLE)
  message(FATAL_ERROR "LOVE VOX es exclusivo para Windows.")
endif()
if(NOT LOVEVOX_DEV_BUILD AND (NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8))
  message(FATAL_ERROR "LOVE VOX requiere Windows x64.")
endif()

if(DEFINED JUCE_DIR_LOCAL)
  add_subdirectory(${JUCE_DIR_LOCAL} juce)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(LoveVox
  PRODUCT_NAME "LOVE VOX"
  COMPANY_NAME "Love Vox Audio"
  PLUGIN_MANUFACTURER_CODE Lvvx
  PLUGIN_CODE Lvx1
  FORMATS VST3
  VST3_CATEGORIES Fx
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(LoveVox PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(LoveVox PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(LoveVox
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

juce_add_console_app(LoveVoxTests)
# runDispatchLoopUntil solo se usa en las pruebas
target_compile_definitions(LoveVox PUBLIC JUCE_MODAL_LOOPS_PERMITTED=1)
target_sources(LoveVoxTests PRIVATE Tests/Tests.cpp)
target_link_libraries(LoveVoxTests PRIVATE LoveVox juce::juce_audio_utils juce::juce_dsp)
target_include_directories(LoveVoxTests PRIVATE Source $<TARGET_PROPERTY:LoveVox,INCLUDE_DIRECTORIES>)
target_compile_definitions(LoveVoxTests PRIVATE $<TARGET_PROPERTY:LoveVox,COMPILE_DEFINITIONS>)
