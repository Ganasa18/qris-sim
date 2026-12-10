# ===========================================================================
#  QRIS Soundbox - desktop emulator (LVGL v9.5 + SDL2) and unit tests
#
#    cmake -S . -B build
#    cmake --build build -j
#    ctest --test-dir build --output-on-failure
#    ./build/qris_soundbox_sim            (run from the repository root)
#
#  Options:
#    -DQRIS_BUILD_SIM=OFF    unit tests only (no SDL2 / LVGL needed)
#    -DQRIS_BUILD_TESTS=OFF  emulator only
# ===========================================================================
cmake_minimum_required(VERSION 3.16)
project(qris_soundbox C)

option(QRIS_BUILD_SIM   "Build the SDL2 emulator" ON)
option(QRIS_BUILD_TESTS "Build the core unit tests" ON)

# Sanitizers (GCC/Clang). Use one build directory per mode:
#   -DQRIS_SANITIZE=address,undefined   ASan + UBSan (+ LeakSanitizer on Linux)
#   -DQRIS_SANITIZE=thread              ThreadSanitizer (cannot be combined with ASan)
set(QRIS_SANITIZE "" CACHE STRING "Comma-separated -fsanitize= list, empty = off")
if(QRIS_SANITIZE)
  add_compile_options(-fsanitize=${QRIS_SANITIZE} -fno-omit-frame-pointer
                      -fno-sanitize-recover=all -g)
  add_link_options(-fsanitize=${QRIS_SANITIZE})
endif()

if(QRIS_BUILD_TESTS)
  enable_testing()
endif()

if(QRIS_BUILD_SIM)
  add_subdirectory(sim)
endif()
if(QRIS_BUILD_TESTS)
  add_subdirectory(tests)
endif()
