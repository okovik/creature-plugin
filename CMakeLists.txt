cmake_minimum_required(VERSION 3.22)
project(CreatureVocalFX VERSION 0.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(creature_dsp STATIC
    src/CreatureDSP.cpp
)
target_include_directories(creature_dsp PUBLIC src)
target_compile_options(creature_dsp PRIVATE -Wall -Wextra -Wpedantic)

add_executable(creature_dsp_test tests/CreatureDSPTest.cpp)
target_link_libraries(creature_dsp_test PRIVATE creature_dsp)

add_executable(creature_render tools/RenderWav.cpp)
target_link_libraries(creature_render PRIVATE creature_dsp)

option(CREATURE_BUILD_PLUGIN "Build VST3/AU with a local JUCE checkout" OFF)
set(JUCE_PATH "" CACHE PATH "Path to JUCE")
set(CREATURE_PLUGINVAL_PATH "" CACHE PATH "Optional path to a pluginval checkout")

if(CREATURE_BUILD_PLUGIN)
    if(NOT EXISTS "${JUCE_PATH}/CMakeLists.txt")
        message(FATAL_ERROR "Set JUCE_PATH to a JUCE checkout")
    endif()
    add_subdirectory("${JUCE_PATH}" JUCE)

    juce_add_plugin(Creature
        COMPANY_NAME "xerces megaera"
        BUNDLE_ID "audio.xercesmegaera.creature"
        PLUGIN_MANUFACTURER_CODE Xmeg
        PLUGIN_CODE Crtr
        FORMATS AU VST3
        PRODUCT_NAME "CREATURE"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        VST3_CATEGORIES Fx Vocoder
        AU_MAIN_TYPE kAudioUnitType_Effect
        COPY_PLUGIN_AFTER_BUILD FALSE
    )

    target_sources(Creature PRIVATE
        plugin/PluginProcessor.cpp
        plugin/PluginProcessor.h
    )
    target_link_libraries(Creature PRIVATE
        creature_dsp
        juce::juce_audio_utils
        juce::juce_dsp
    )
    target_compile_definitions(Creature PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
    )

    # In CI, build Tracktion pluginval against the exact same JUCE checkout and
    # use it to load, instantiate, process audio and open the editor. A compiler-
    # only build is not sufficient evidence that a DAW can load the bundle.
    if(CREATURE_PLUGINVAL_PATH)
        if(NOT EXISTS "${CREATURE_PLUGINVAL_PATH}/CMakeLists.txt")
            message(FATAL_ERROR "CREATURE_PLUGINVAL_PATH is not a pluginval checkout")
        endif()
        set(PLUGINVAL_FETCH_JUCE OFF CACHE BOOL "" FORCE)
        add_subdirectory("${CREATURE_PLUGINVAL_PATH}" pluginval)
    endif()
endif()
