set(CMAKE_C_COMPILER aarch64-buildroot-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-buildroot-linux-gnu-g++)
cmake_minimum_required(VERSION 3.13 FATAL_ERROR)

project(wekws VERSION 0.1)

set(CMAKE_VERBOSE_MAKEFILE on)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
get_filename_component(fc_base "fc_base" REALPATH BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(FETCHCONTENT_BASE_DIR ${fc_base})
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++14 -g -pthread")
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

include(portaudio)
include(onnxruntime)
add_subdirectory(frontend)
add_subdirectory(kws)
add_subdirectory(vad)
add_subdirectory(vqe)
add_subdirectory(agc)
add_subdirectory(bin)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/3rd/ixwebsocket/include/)
link_directories(${CMAKE_CURRENT_SOURCE_DIR}/3rd/ixwebsocket/lib/)
add_library(vui SHARED frontend/feature_pipeline.cc frontend/fft.cc
kws/keyword_spotting.cc
vad/vad.cc
agc/agc.cc
vqe/common_math.cpp vqe/fftwrap.cpp vqe/imcra_omlsa_ns.cpp vqe/kiss_fft.cpp vqe/kiss_fftr.cpp vqe/mmse_ns.cpp vqe/speech_memory.cpp vqe/speech_win.cpp vqe/webRtc_noise_suppression.cpp vqe/webRtc_ns_core.cpp vqe/webRtc_ns.cpp
bin/vui.cc bin/vui_c.cc)
