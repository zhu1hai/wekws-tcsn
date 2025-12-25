# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-src"
  "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-build"
  "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-subbuild/onnxruntime-populate-prefix"
  "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-subbuild/onnxruntime-populate-prefix/tmp"
  "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-subbuild/onnxruntime-populate-prefix/src/onnxruntime-populate-stamp"
  "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-subbuild/onnxruntime-populate-prefix/src"
  "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-subbuild/onnxruntime-populate-prefix/src/onnxruntime-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-subbuild/onnxruntime-populate-prefix/src/onnxruntime-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/data/robot_speech_new/robot_speech/runtime/onnxruntime/fc_base/onnxruntime-subbuild/onnxruntime-populate-prefix/src/onnxruntime-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
