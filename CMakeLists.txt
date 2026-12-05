cmake_minimum_required(VERSION 3.22)
project(LuxDrum VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
endif()

# ดาวน์โหลด JUCE อัตโนมัติ (ต้องต่ออินเทอร์เน็ตตอน configure ครั้งแรก)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(LuxDrum
    COMPANY_NAME                "Personal"
    PLUGIN_MANUFACTURER_CODE    Prsn
    PLUGIN_CODE                 LxDr
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "LuxDrum"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Instrument Drum)

juce_generate_juce_header(LuxDrum)

# ภาพกลองชุด (สร้างจาก tools/gen_kit.py)
juce_add_binary_data(LuxDrumData SOURCES Resources/kit.svg)

set(LUXDRUM_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DrumKitView.cpp
    Source/PadStrip.cpp
    Source/DefaultKit.cpp)

set(LUXDRUM_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_WINDOWS_MEDIA_FORMAT=1)

target_sources(LuxDrum PRIVATE ${LUXDRUM_SOURCES})
target_compile_definitions(LuxDrum PUBLIC ${LUXDRUM_DEFS})

# ไฟล์ซอร์สมีคอมเมนต์ภาษาไทย: บังคับให้ MSVC อ่านเป็น UTF-8
if(MSVC)
    target_compile_options(LuxDrum PUBLIC /utf-8)
endif()

target_link_libraries(LuxDrum
    PRIVATE
        LuxDrumData
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------- ชุดทดสอบอัตโนมัติ (ไม่จำเป็นต่อการใช้งาน) ----------
option(LUXDRUM_BUILD_TESTS "Build automated tests" OFF)
if(LUXDRUM_BUILD_TESTS)
    juce_add_console_app(LuxDrumTests PRODUCT_NAME "LuxDrumTests")
    juce_generate_juce_header(LuxDrumTests)
    target_sources(LuxDrumTests PRIVATE Tests/TestMain.cpp ${LUXDRUM_SOURCES})
    target_compile_definitions(LuxDrumTests PRIVATE ${LUXDRUM_DEFS})
    if(MSVC)
        target_compile_options(LuxDrumTests PRIVATE /utf-8)
    endif()
    target_link_libraries(LuxDrumTests PRIVATE
        LuxDrumData
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
endif()
