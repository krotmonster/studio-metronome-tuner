cmake_minimum_required(VERSION 3.16)
project(studio_dsp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(studio_dsp STATIC
    src/metronome_engine.cpp
    src/yin_pitch_detector.cpp
    src/auto_bpm_detector.cpp
    src/dsp_bridge.cpp
)

target_include_directories(studio_dsp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(studio_dsp PRIVATE /W4 /O2)
else()
    target_compile_options(studio_dsp PRIVATE -Wall -Wextra -Wpedantic -O2)
endif()

add_executable(studio_dsp_tests tests/dsp_tests.cpp)
target_link_libraries(studio_dsp_tests PRIVATE studio_dsp)

enable_testing()
add_test(NAME studio_dsp_tests COMMAND studio_dsp_tests)
