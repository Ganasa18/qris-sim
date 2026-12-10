cmake_minimum_required(VERSION 3.16)
project(qris_soundbox_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Folder di luar tests/ wajib diberi nama binary dir (argumen ke-2).
# When built from the root CMakeLists together with sim/, these targets
# already exist: do not define them twice.
if(NOT TARGET port)
  add_subdirectory(../components/port port)
endif()
include(../cmake/deps.cmake)              # cjson + osal_posix (guarded)
if(NOT TARGET core)
  add_subdirectory(../components/core core)
endif()

enable_testing()

# Satu executable per file test_*.c, otomatis terdaftar ke ctest.
file(GLOB TEST_SRCS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.c)
foreach(src ${TEST_SRCS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(${name} ${src} ${CMAKE_CURRENT_SOURCE_DIR}/fakes.c)
  target_link_libraries(${name} PRIVATE core osal_posix)
  target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME ${name} COMMAND ${name})
endforeach()
