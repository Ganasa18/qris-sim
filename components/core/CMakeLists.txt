# Platform-independent payment/audio/QRIS logic. Pure C11.
# Deliberately NO lvgl here: #include "lvgl.h" inside core fails to build.
file(GLOB_RECURSE CORE_SRCS CONFIGURE_DEPENDS
     ${CMAKE_CURRENT_SOURCE_DIR}/lib/*.c
     ${CMAKE_CURRENT_SOURCE_DIR}/services/*.c
     ${CMAKE_CURRENT_SOURCE_DIR}/store/*.c)

add_library(core STATIC ${CORE_SRCS})
target_include_directories(core PUBLIC
     ${CMAKE_CURRENT_SOURCE_DIR}/interface
     ${CMAKE_CURRENT_SOURCE_DIR}/store
     ${CMAKE_CURRENT_SOURCE_DIR}/services
     ${CMAKE_CURRENT_SOURCE_DIR}/lib)
target_link_libraries(core PUBLIC port cjson m)
target_compile_options(core PRIVATE
     -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
