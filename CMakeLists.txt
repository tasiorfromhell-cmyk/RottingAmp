cmake_minimum_required(VERSION 3.22)
project(RottingAmp VERSION 0.3.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_SOURCE "" CACHE PATH "Path to a local JUCE 8.0.6 checkout")
if(JUCE_SOURCE)
  add_subdirectory("${JUCE_SOURCE}" JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                     GIT_TAG 8.0.6 GIT_SHALLOW YES)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(RottingAmp
  COMPANY_NAME "Rotting Audio"
  BUNDLE_ID "audio.rotting.rottingamp"
  PLUGIN_MANUFACTURER_CODE Rtga
  PLUGIN_CODE Rta1
  PRODUCT_NAME "RottingAmp"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE FORMATS VST3 VST3_CATEGORIES Fx Distortion)
target_sources(RottingAmp PRIVATE src/Engine.cpp src/Processor.cpp src/Panel.cpp)
set(ROT_BANNER "" CACHE FILEPATH "Optional studio banner PNG, embedded at build time")
if(ROT_BANNER)
  configure_file("${ROT_BANNER}" "${CMAKE_CURRENT_BINARY_DIR}/Studio.png" COPYONLY)
  juce_add_binary_data(StudioArt HEADER_NAME StudioArt.h NAMESPACE StudioArt
    SOURCES "${CMAKE_CURRENT_BINARY_DIR}/Studio.png")
  target_link_libraries(RottingAmp PRIVATE StudioArt)
  target_compile_definitions(RottingAmp PRIVATE ROT_HAS_BANNER=1)
endif()
target_compile_definitions(RottingAmp PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_REPORT_APP_USAGE=0 JUCE_USE_FLAC=0 JUCE_USE_OGGVORBIS=0)
target_link_libraries(RottingAmp PRIVATE juce::juce_audio_processors
  PUBLIC juce::juce_recommended_config_flags)
if(MSVC)
  target_compile_options(RottingAmp PRIVATE /utf-8 /bigobj)
endif()

option(ROT_TESTS "Build the offline signal and editor tests" OFF)
if(ROT_TESTS)
  enable_testing()
  add_executable(check_signal tests/Signal.cpp src/Engine.cpp)
  target_include_directories(check_signal PRIVATE src)
  add_test(NAME signal COMMAND check_signal)
  add_executable(check_amp tests/Check.cpp)
  target_include_directories(check_amp PRIVATE src "$<TARGET_PROPERTY:RottingAmp,INCLUDE_DIRECTORIES>")
  target_link_libraries(check_amp PRIVATE RottingAmp)
  add_test(NAME amp COMMAND check_amp)
endif()

option(ROT_HOST "Build a minimal VST3 host for offline verification" OFF)
if(ROT_HOST)
  juce_add_console_app(check_vst3 PRODUCT_NAME "RottingAmp offline check")
  target_sources(check_vst3 PRIVATE tests/Host.cpp)
  target_compile_definitions(check_vst3 PRIVATE JUCE_PLUGINHOST_VST3=1
      JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_FLAC=0 JUCE_USE_OGGVORBIS=0)
  target_link_libraries(check_vst3 PRIVATE juce::juce_audio_processors
      juce::juce_recommended_config_flags)
endif()
