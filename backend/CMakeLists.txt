cmake_minimum_required(VERSION 3.20)
project(nectar_dsp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE NECTAR_DSP_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

add_executable(nectar_dsp
    src/main.cpp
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