if(ESP_PLATFORM)
  # Build untuk ESP32-C6 (lewat PIO / ESP-IDF).
  # REQUIRES = pagar: hanya port dan json. Tidak ada lvgl, tidak ada driver.
  idf_component_register(SRC_DIRS lib services store
                         INCLUDE_DIRS interface store services lib
                         REQUIRES port json)
  target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Wshadow)
else()
  # Build untuk PC (tests + simulator).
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
  # Sengaja TIDAK ada lvgl di sini: #include "lvgl.h" di core = gagal build.
  target_link_libraries(core PUBLIC port cjson m)
  target_compile_options(core PRIVATE
       -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()
