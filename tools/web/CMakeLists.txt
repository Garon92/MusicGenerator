cmake_minimum_required(VERSION 3.22)
project(mg_web LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Use emcmake cmake or tools/web/build.sh")
endif()
set(CMAKE_CXX_STANDARD 20)
add_subdirectory(../../engine native EXCLUDE_FROM_ALL)
# instrument.cpp includes the MGI decoder with a resumable Vorbis reader.
set_property(SOURCE ../../engine/src/bank.cpp TARGET_DIRECTORY engine PROPERTY HEADER_FILE_ONLY TRUE)
add_executable(generator bridge.cpp instrument.cpp)
target_link_libraries(generator PRIVATE engine)
target_link_options(generator PRIVATE --no-entry -O3
    -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createGenerator -sENVIRONMENT=worker,node
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=4194304 -sFILESYSTEM=0
    "-sEXPORTED_RUNTIME_METHODS=HEAPF32,HEAPU8,ccall")
target_compile_options(engine PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-include;cstdlib>")
