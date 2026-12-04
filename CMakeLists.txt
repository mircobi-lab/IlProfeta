cmake_minimum_required(VERSION 3.22)

# MBStudio91 IlProfeta - polifonico a cinque voci con Poly-Mod, motore scritto da zero.
project(IlProfeta VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(APPLE)
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "" FORCE)
    endif()
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
    endif()
endif()

include(FetchContent)
set(JUCE_DIR "" CACHE PATH "Percorso di una copia locale di JUCE")
if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" JUCE)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.5
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# Motore senza JUCE: serve anche allo strumento di prova
add_library(ilprofeta_engine STATIC Source/Synth.cpp)
target_include_directories(ilprofeta_engine PUBLIC Source)
target_compile_definitions(ilprofeta_engine PUBLIC _USE_MATH_DEFINES)

add_executable(ilprofeta_render tools/render.cpp)
target_link_libraries(ilprofeta_render PRIVATE ilprofeta_engine)

set(IP_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND IP_FORMATS AU)
endif()

juce_add_plugin(IlProfeta
    COMPANY_NAME "MBStudio91"
    COMPANY_WEBSITE "https://mbstudio91.fun"
    BUNDLE_ID "fun.mbstudio91.ilprofeta"
    PRODUCT_NAME "IlProfeta"
    VERSION ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE Mbst
    PLUGIN_CODE Mprf
    FORMATS ${IP_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    HARDENED_RUNTIME_ENABLED TRUE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/brand/ilprofeta_icon.png")

include(MBStudioUI/MBStudioUI.cmake)
mbstudio_ui_add(IlProfeta)

set(IP_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(IlProfeta PRIVATE ${IP_SOURCES})

target_compile_definitions(IlProfeta PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_JACK=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(IlProfeta
    PRIVATE
        ilprofeta_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# Prova del pannello senza DAW (solo per lo sviluppo)
option(IP_SNAPSHOT "Compila lo strumento di prova del pannello" OFF)
if(IP_SNAPSHOT)
    juce_add_gui_app(IlProfetaSnapshot PRODUCT_NAME "IlProfeta Snapshot")
    mbstudio_ui_add(IlProfetaSnapshot)
    target_sources(IlProfetaSnapshot PRIVATE tools/snapshot.cpp ${IP_SOURCES})
    target_compile_definitions(IlProfetaSnapshot PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="IlProfeta" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0)
    target_link_libraries(IlProfetaSnapshot PRIVATE ilprofeta_engine juce::juce_audio_utils)
endif()
