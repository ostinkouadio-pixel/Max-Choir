cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")   # Mac Intel + Apple Silicon
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
project(MaxChoir VERSION 1.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  add_compile_options(/utf-8)
endif()

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                     GIT_TAG 8.0.13 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

function(ajouter_plugin cible nom code identifiant mono)
  juce_add_plugin(${cible}
    PRODUCT_NAME "${nom}"
    COMPANY_NAME "Studio Perso"
    PLUGIN_MANUFACTURER_CODE Stpe
    PLUGIN_CODE ${code}
    BUNDLE_ID ${identifiant}
    FORMATS VST3 AU Standalone          # AU : Mac uniquement
    VST3_CATEGORIES Fx Modulation
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(${cible} PRIVATE Source/Plugin.cpp)
  target_compile_definitions(${cible} PUBLIC MAXCHOIR_MONO=${mono}
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(${cible}
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
endfunction()

ajouter_plugin(MaxChoirStereo "Max Choir Stereo" Mxc1 com.studioperso.maxchoir 0)
ajouter_plugin(MaxChoirMono   "Max Choir Mono"   Mxc2 com.studioperso.maxchoirmono 1)
