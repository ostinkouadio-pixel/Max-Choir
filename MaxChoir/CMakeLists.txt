cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")   # Mac Intel + Apple Silicon
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
project(MaxChoir VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  add_compile_options(/utf-8)
endif()

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                     GIT_TAG 8.0.13 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MaxChoir
  PRODUCT_NAME "Max Choir"
  COMPANY_NAME "Studio Perso"
  PLUGIN_MANUFACTURER_CODE Stpe
  PLUGIN_CODE Mxc1
  BUNDLE_ID com.studioperso.maxchoir
  FORMATS VST3 Standalone
  VST3_CATEGORIES Fx Modulation
  MICROPHONE_PERMISSION_ENABLED TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(MaxChoir PRIVATE Source/Plugin.cpp)
target_compile_definitions(MaxChoir PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(MaxChoir
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
         juce::juce_recommended_warning_flags)
