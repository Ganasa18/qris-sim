# Dependensi pihak ketiga untuk build PC (tests + simulator).
# Versi dipin supaya sama dengan yang dipakai di ESP32-C6.
include(FetchContent)

# ---- cJSON (MIT) : hanya cJSON.c, tanpa CMake bawaannya -------------------
if(NOT TARGET cjson)
  FetchContent_Declare(cjson_src
    GIT_REPOSITORY https://github.com/DaveGamble/cJSON.git
    GIT_TAG        v1.7.18
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  _none_)            # jangan add_subdirectory CMake cJSON
  FetchContent_MakeAvailable(cjson_src)
  add_library(cjson STATIC ${cjson_src_SOURCE_DIR}/cJSON.c)
  target_include_directories(cjson SYSTEM PUBLIC ${cjson_src_SOURCE_DIR})
endif()

# ---- OSAL pthread (dipakai tests dan sim) ---------------------------------
if(NOT TARGET osal_posix)
  find_package(Threads REQUIRED)
  add_library(osal_posix STATIC ${CMAKE_CURRENT_LIST_DIR}/../sim/osal_pthread.c)
  target_link_libraries(osal_posix PUBLIC port Threads::Threads)
  target_compile_definitions(osal_posix PRIVATE _POSIX_C_SOURCE=200809L)
  target_compile_options(osal_posix PRIVATE -Wall -Wextra -Wpedantic)
endif()
