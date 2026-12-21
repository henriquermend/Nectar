cmake_minimum_required(VERSION 3.22)
project(nectar_dsp VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE NECTAR_DSP_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/dsp/*.h"
)

# ── Alvo CLI offline (sem dependência do JUCE) ──────────────────
add_executable(nectar_dsp
    src/main.cpp
    src/DspEngine.h
    src/WavIo.h
    ${NECTAR_DSP_HEADERS}
)

target_include_directories(nectar_dsp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/dsp"
)

if(MSVC)
    target_compile_options(nectar_dsp PRIVATE /W4 /permissive-)
else()
    target_compile_options(nectar_dsp PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ── JUCE via FetchContent + Plugin Standalone / VST3 ─────────────
option(NECTAR_BUILD_PLUGIN "Build JUCE Standalone and VST3 plugin targets" ON)

if(NECTAR_BUILD_PLUGIN)
    include(FetchContent)

    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)

    juce_add_plugin(Nectar
        COMPANY_NAME "Nectar"
        PLUGIN_MANUFACTURER_CODE Nctr
        PLUGIN_CODE Nctr
        FORMATS Standalone VST3
        PRODUCT_NAME "Nectar"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
    )

    target_sources(Nectar
        PRIVATE
            src/PluginProcessor.cpp
            src/PluginProcessor.h
            src/PluginEditor.cpp
            src/PluginEditor.h
            src/DspEngine.h
            ${NECTAR_DSP_HEADERS}
    )

    set(NECTAR_WEBVIEW2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/webview2")

    target_include_directories(Nectar
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/dsp"
        PUBLIC
            $<$<BOOL:${WIN32}>:${NECTAR_WEBVIEW2_DIR}/build/native/include>
    )

    set(NECTAR_FRONTEND_DIST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../frontend/dist")
    file(GLOB_RECURSE NECTAR_WEB_FILES CONFIGURE_DEPENDS "${NECTAR_FRONTEND_DIST_DIR}/*")
    set(NECTAR_HAS_WEB_ASSETS 0)
    if(NECTAR_WEB_FILES)
        juce_add_binary_data(NectarWebAssets SOURCES ${NECTAR_WEB_FILES})
        set(NECTAR_HAS_WEB_ASSETS 1)
    endif()

    target_compile_definitions(Nectar
        PUBLIC
            JUCE_WEB_BROWSER=1
            JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            NECTAR_HAS_WEB_ASSETS=${NECTAR_HAS_WEB_ASSETS}
            NECTAR_FRONTEND_DIST_DIR="${NECTAR_FRONTEND_DIST_DIR}"
    )

    target_link_libraries(Nectar
        PRIVATE
            juce::juce_audio_utils
            $<$<BOOL:${NECTAR_HAS_WEB_ASSETS}>:NectarWebAssets>
        PUBLIC
            $<$<BOOL:${WIN32}>:${NECTAR_WEBVIEW2_DIR}/build/native/x64/WebView2LoaderStatic.lib>
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )
endif()
