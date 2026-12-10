# ===========================================================================
#  QRIS Soundbox - emulator desktop (LVGL v9.5 + SDL2)
#
#  Biasanya dibangun lewat CMakeLists.txt di root (lihat README.md).
#  Bisa juga sendiri:
#    cmake -S sim -B build-sim
#    cmake --build build-sim -j
#    ./build-sim/qris_soundbox_sim            (jalankan dari root repo)
#
#  Syarat: UI sudah di-export dari LVGL Editor (components/ui/editor, Ctrl+B).
# ===========================================================================
cmake_minimum_required(VERSION 3.16)
project(qris_soundbox_sim C)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(LVGL_VERSION "v9.5.0" CACHE STRING "Tag LVGL")

# ---- LVGL ------------------------------------------------------------------
include(FetchContent)
if(POLICY CMP0169)
  cmake_policy(SET CMP0169 OLD)
endif()
FetchContent_Declare(lvgl
  GIT_REPOSITORY https://github.com/lvgl/lvgl.git
  GIT_TAG        ${LVGL_VERSION}
  GIT_SHALLOW    TRUE)
FetchContent_GetProperties(lvgl)
if(NOT lvgl_POPULATED)
  message(STATUS "Mengambil LVGL ${LVGL_VERSION} ...")
  FetchContent_Populate(lvgl)
endif()

# lv_conf.h = lv_conf_template.h + sim/lv_conf.defaults
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(LV_CONF_DEFAULTS ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.defaults)
set(LV_CONF_PATH ${CMAKE_BINARY_DIR}/lv_conf.h)
execute_process(
  COMMAND ${Python3_EXECUTABLE} ${lvgl_SOURCE_DIR}/scripts/generate_lv_conf.py
          --template ${lvgl_SOURCE_DIR}/lv_conf_template.h
          --defaults ${LV_CONF_DEFAULTS}
          --config   ${LV_CONF_PATH}.tmp
  RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE out)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "generate lv_conf.h gagal:\n${out}")
endif()
execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different ${LV_CONF_PATH}.tmp ${LV_CONF_PATH})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${LV_CONF_DEFAULTS})
set(LV_BUILD_CONF_PATH ${LV_CONF_PATH} CACHE PATH "" FORCE)

set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
add_subdirectory(${lvgl_SOURCE_DIR} ${lvgl_BINARY_DIR})

find_package(SDL2 REQUIRED)
target_include_directories(lvgl SYSTEM PUBLIC ${SDL2_INCLUDE_DIRS})
target_compile_definitions(lvgl PUBLIC LV_LVGL_H_INCLUDE_SIMPLE)
# Header LVGL diperlakukan sebagai SYSTEM: warning-nya tidak ikut ke kode kita
get_target_property(_lv_inc lvgl INTERFACE_INCLUDE_DIRECTORIES)
set_target_properties(lvgl PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_lv_inc}")

# ---- Komponen kita (cabang non-ESP di tiap CMakeLists) ---------------------
add_subdirectory(${ROOT}/components/port port)
include(${ROOT}/cmake/deps.cmake)                 # cjson + osal_posix
add_subdirectory(${ROOT}/components/core core)
add_subdirectory(${ROOT}/components/ui   ui)
add_subdirectory(${ROOT}/components/app  app)

# ---- Program simulator -----------------------------------------------------
add_executable(qris_soundbox_sim
  main_sim.c
  control_panel.c
  vendor_sdk_mock.c
  mqtt_mock.c
  workers.c
  board_sim.c)
target_link_libraries(qris_soundbox_sim PRIVATE app ui core osal_posix lvgl
                      ${SDL2_LIBRARIES} m pthread)
target_compile_definitions(qris_soundbox_sim PRIVATE _DEFAULT_SOURCE)
target_compile_options(qris_soundbox_sim PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
set_target_properties(qris_soundbox_sim PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
