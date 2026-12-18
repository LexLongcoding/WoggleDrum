cmake_minimum_required(VERSION 3.22)

# ---- The instrument's name. To rename, change these two lines and Source/Product.h.
set(PRODUCT_TARGET       "WoggleDrum")          # file names: Woggle Drum.vst3, Woggle Drum.exe
set(PRODUCT_DISPLAY_NAME "Woggle Drum")         # the name your DAW shows
# ----

# Windows: build with Visual Studio's Clang toolset (ClangCL). MSVC's own compiler rejects valid C++ in the
# Mutable Instruments code (explicit specialisations of static members in plaits/dsp/fm/algorithms.h), which we
# keep unmodified. Needs the "C++ Clang tools for Windows" component of Visual Studio.
if(CMAKE_GENERATOR MATCHES "Visual Studio" AND NOT CMAKE_GENERATOR_TOOLSET)
    set(CMAKE_GENERATOR_TOOLSET "ClangCL")
endif()

project(${PRODUCT_TARGET} VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: link the C++ runtime statically so the .exe / .vst3 run without the VC++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
# Mutable Instruments code (ThirdParty/eurorack, unmodified, MIT licence): Braids, Plaits, Peaks and the stmlib
# parts they use, built as the firmware's desktop/test build (TEST defined), plus the glue that runs it.
file(GLOB_RECURSE MI_SOURCES CONFIGURE_DEPENDS
    ThirdParty/eurorack/stmlib/*.cc
    ThirdParty/eurorack/braids/*.cc
    ThirdParty/eurorack/plaits/*.cc
    ThirdParty/eurorack/peaks/*.cc)
add_library(MiEngines STATIC ${MI_SOURCES}
    Source/Engines/PadEngine.cpp
    Source/Engines/BraidsModule.cpp
    Source/Engines/PlaitsModule.cpp
    Source/Engines/PeaksModule.cpp)
target_include_directories(MiEngines PUBLIC ThirdParty/eurorack Source)
target_compile_definitions(MiEngines PRIVATE TEST)
if(MSVC)
    target_compile_options(MiEngines PRIVATE /FI${CMAKE_CURRENT_SOURCE_DIR}/Source/Engines/mi_compat.h /W1)
else()
    target_compile_options(MiEngines PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/Source/Engines/mi_compat.h -w -O2)
endif()
set_target_properties(MiEngines PROPERTIES POSITION_INDEPENDENT_CODE ON)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(${PRODUCT_TARGET}
    COMPANY_NAME "LexLongcoding"
    PLUGIN_MANUFACTURER_CODE LxLc
    PLUGIN_CODE WgDr
    PRODUCT_NAME "${PRODUCT_DISPLAY_NAME}"
    FORMATS VST3 Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

set(SYNTH_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/PatchManager.cpp
    Source/PatchManager.h
    Source/FactoryPatches.h
    Source/Kits.cpp
    Source/Kits.h
    Source/Product.h
    Source/Parameters.cpp
    Source/Parameters.h
    Source/Modulation.h
    Source/NoteMap.h
    Source/PadMap.h
    Source/DspUtils.h
    Source/Sequencer.h
    Source/Engines/EngineCatalog.h
    Source/Engines/PadEngine.h
    Source/UI/Theme.cpp
    Source/UI/Theme.h
    Source/UI/Widgets.cpp
    Source/UI/Widgets.h
    Source/UI/Views.cpp
    Source/UI/Views.h
    Source/UI/WoggleView.cpp
    Source/UI/WoggleView.h
    Source/UI/SeqView.cpp
    Source/UI/SeqView.h)
target_sources(${PRODUCT_TARGET} PRIVATE ${SYNTH_SOURCES})

# Embedded fonts (SIL OFL 1.1 - see Resources/Fonts)
juce_add_binary_data(SynthFonts SOURCES
    Resources/Fonts/DecuDisplay-Bold.ttf
    Resources/Fonts/DecuDisplay-Black.ttf
    Resources/Fonts/ShareTechMono-Regular.ttf)

target_compile_definitions(${PRODUCT_TARGET} PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_compile_definitions(${PRODUCT_TARGET} PUBLIC JUCE_ALSA=1 JUCE_JACK=1)
endif()

target_link_libraries(${PRODUCT_TARGET}
    PRIVATE juce::juce_audio_utils
            SynthFonts
            MiEngines
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

# Editor screenshot / paint benchmark tool (not built by default):
#   cmake -B build -DSYNTH_BUILD_BENCH=ON && cmake --build build --target SynthPaintBench
option(SYNTH_BUILD_BENCH "Build the editor screenshot / paint benchmark (Tests/paint_bench.cpp)" OFF)
if(SYNTH_BUILD_BENCH)
    list(FILTER SYNTH_SOURCES INCLUDE REGEX "^Source/.*\\.cpp$")
    juce_add_console_app(SynthPaintBench PRODUCT_NAME "SynthPaintBench")
    target_sources(SynthPaintBench PRIVATE Tests/paint_bench.cpp ${SYNTH_SOURCES})
    target_compile_definitions(SynthPaintBench PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="${PRODUCT_DISPLAY_NAME}" JucePlugin_Build_Standalone=0 JucePlugin_IsSynth=1
        JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(SynthPaintBench PRIVATE juce::juce_audio_utils SynthFonts MiEngines
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# VST3 host test (loads the built plug-in like a DAW, opens / closes it, unloads it, exits):
#   cmake -B build -DSYNTH_BUILD_BENCH=ON && cmake --build build --target SynthHostTest
if(SYNTH_BUILD_BENCH)
    juce_add_console_app(SynthHostTest PRODUCT_NAME "SynthHostTest")
    target_sources(SynthHostTest PRIVATE Tests/host_test.cpp)
    target_compile_definitions(SynthHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(SynthHostTest PRIVATE juce::juce_audio_processors juce::juce_gui_basics
        juce::juce_recommended_config_flags)
endif()
