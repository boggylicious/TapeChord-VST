cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build Universal Binary (Apple Silicon + Intel)")
endif()

project(TapeChord VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.9
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(TAPECHORD_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TAPECHORD_FORMATS AU)
endif()

# Embed all 46 CC0 studio samples (real ambiences, drums/foley, Rhodes, Piano, Guitar, Bass, Kalimba, Harp)
file(GLOB TAPECHORD_AUDIO_ASSETS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Audio/*.ogg")
juce_add_binary_data(TapeChordAssets
    NAMESPACE TapeChordAudio
    SOURCES ${TAPECHORD_AUDIO_ASSETS}
)
set_target_properties(TapeChordAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

juce_add_plugin(TapeChord
    COMPANY_NAME "Antigravity Audio"
    BUNDLE_ID "com.antigravityaudio.tapechord"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE AgAu
    PLUGIN_CODE TpCh
    FORMATS ${TAPECHORD_FORMATS}
    PRODUCT_NAME "TapeChord"
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
)

juce_generate_juce_header(TapeChord)

target_sources(TapeChord
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Theory/MusicData.h
        Source/Theory/PatternGenerator.h
        Source/Midi/MidiExporter.h
        Source/DSP/LoFiSynthEngine.h
)

target_include_directories(TapeChord
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(TapeChord
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_USE_OGGVORBIS=1
)

target_link_libraries(TapeChord
    PRIVATE
        TapeChordAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
