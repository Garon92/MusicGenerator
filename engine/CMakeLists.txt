cmake_minimum_required(VERSION 3.22)
project(musicgenerator_engine LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(engine STATIC
  src/theory.cpp src/patches.cpp src/bank.cpp src/voice.cpp src/style.cpp src/titles.cpp
  src/electronic.cpp src/song.cpp src/band.cpp src/recital.cpp
  src/fusion.cpp src/scenes.cpp src/club.cpp src/roots.cpp src/guitars.cpp src/direction.cpp
  src/blend.cpp src/duet.cpp src/together.cpp src/accord.cpp src/storyboard.cpp src/singers.cpp src/vocals.cpp src/replies.cpp src/strikes.cpp src/piano.cpp src/idiom.cpp src/performance.cpp
  src/players.cpp src/keyboard.cpp src/drummer.cpp src/picking.cpp src/bowing.cpp
  src/arrangement.cpp src/compose.cpp src/form.cpp src/dynamics.cpp src/parts.cpp src/drums.cpp src/phrases.cpp src/motif.cpp src/ensemble.cpp src/score.cpp src/engine.cpp third_party/stb_vorbis.c)
target_include_directories(engine PUBLIC src)
# The same source must give the same notes everywhere, so no unsafe maths in the composer; the sound code may be fast.
target_compile_options(engine PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wno-missing-field-initializers -Wno-missing-designated-field-initializers> -O3)
set_source_files_properties(src/voice.cpp src/engine.cpp PROPERTIES COMPILE_OPTIONS "-fno-math-errno;-ffp-contract=fast;-fno-trapping-math")
set_source_files_properties(third_party/stb_vorbis.c PROPERTIES COMPILE_OPTIONS "-w")
find_package(Threads REQUIRED)
target_link_libraries(engine PUBLIC Threads::Threads)

if(NOT ANDROID)
  add_executable(mgen tools/mgen.cpp)
  target_link_libraries(mgen engine)
  add_executable(mgtest tests/test.cpp)
  target_link_libraries(mgtest engine)
  enable_testing()
  add_test(NAME engine COMMAND mgtest ${CMAKE_CURRENT_SOURCE_DIR}/../app/src/main/assets/bank)
endif()
