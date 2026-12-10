cmake_minimum_required(VERSION 3.16)
project(qris_soundbox_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Sanitizer (Linux/WSL, satu build dir per mode):
#   -DQRIS_SANITIZE=address,undefined   atau   -DQRIS_SANITIZE=thread
set(QRIS_SANITIZE "" CACHE STRING "Daftar -fsanitize=, kosong = mati")
if(QRIS_SANITIZE)
  add_compile_options(-fsanitize=${QRIS_SANITIZE} -fno-omit-frame-pointer
                      -fno-sanitize-recover=all -g)
  add_link_options(-fsanitize=${QRIS_SANITIZE})
endif()

# Folder di luar tests/ wajib diberi nama binary dir (argumen ke-2).
add_subdirectory(../components/port port)
include(../cmake/deps.cmake)              # cjson + osal_posix
add_subdirectory(../components/core core)

enable_testing()

set(TEST_WARNINGS -Wall -Wextra -Wpedantic -Wshadow)

# Satu executable per file test_*.c (pakai vendor palsu fakes.c),
# otomatis terdaftar ke ctest. test_concurrency punya aturan sendiri.
file(GLOB TEST_SRCS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.c)
list(REMOVE_ITEM TEST_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/test_concurrency.c)
foreach(src ${TEST_SRCS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(${name} ${src} ${CMAKE_CURRENT_SOURCE_DIR}/fakes.c)
  target_link_libraries(${name} PRIVATE core osal_posix)
  target_compile_options(${name} PRIVATE ${TEST_WARNINGS})
  add_test(NAME ${name} COMMAND ${name})
endforeach()

# Konkurensi (untuk ThreadSanitizer): thread asli dari sim/ (broker mock +
# worker) + net_service + store, vendor audio palsu ber-thread. Tanpa LVGL.
add_executable(test_concurrency
  ${CMAKE_CURRENT_SOURCE_DIR}/test_concurrency.c
  ${CMAKE_CURRENT_SOURCE_DIR}/../sim/mqtt_mock.c
  ${CMAKE_CURRENT_SOURCE_DIR}/../sim/workers.c)
target_include_directories(test_concurrency PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../sim)
target_compile_definitions(test_concurrency PRIVATE _DEFAULT_SOURCE)
target_link_libraries(test_concurrency PRIVATE core osal_posix)
target_compile_options(test_concurrency PRIVATE ${TEST_WARNINGS})
add_test(NAME test_concurrency COMMAND test_concurrency)
set_tests_properties(test_concurrency PROPERTIES TIMEOUT 120)

# Fuzz parser input tak dipercaya. ctest menjalankan 100.000 iterasi
# (singkat); jalankan manual dengan angka lebih besar:  ./fuzz_parsers 5000000
add_executable(fuzz_parsers
  ${CMAKE_CURRENT_SOURCE_DIR}/fuzz_parsers.c
  ${CMAKE_CURRENT_SOURCE_DIR}/fakes.c)
target_link_libraries(fuzz_parsers PRIVATE core osal_posix)
target_compile_options(fuzz_parsers PRIVATE ${TEST_WARNINGS})
add_test(NAME fuzz_parsers COMMAND fuzz_parsers 100000 1)
set_tests_properties(fuzz_parsers PROPERTIES TIMEOUT 300)
