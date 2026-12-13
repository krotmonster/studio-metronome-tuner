cmake_minimum_required(VERSION 3.22.1)
project(studio_dsp_jni LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(DSP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../dsp")

add_library(studio_dsp_jni SHARED
    jni_bridge.cpp
    "${DSP_ROOT}/src/metronome_engine.cpp"
    "${DSP_ROOT}/src/yin_pitch_detector.cpp"
    "${DSP_ROOT}/src/auto_bpm_detector.cpp"
    "${DSP_ROOT}/src/dsp_bridge.cpp"
)

target_include_directories(studio_dsp_jni PRIVATE
    "${DSP_ROOT}/include"
)

target_compile_options(studio_dsp_jni PRIVATE -O3 -Wall -Wextra)

find_library(log-lib log)
target_link_libraries(studio_dsp_jni ${log-lib})
