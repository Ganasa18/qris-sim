# Komponen UI = hasil export LVGL Editor (editor/) + kode kita (hooks, routes).
# Catatan: ESP-IDF membaca FILE INI, bukan editor/CMakeLists.txt hasil generate.
set(APP_UI_SRCS
    ${CMAKE_CURRENT_LIST_DIR}/app_ui.c
    ${CMAKE_CURRENT_LIST_DIR}/hooks/store_bind.c
    ${CMAKE_CURRENT_LIST_DIR}/routes/app_router.c)

if(NOT EXISTS ${CMAKE_CURRENT_LIST_DIR}/editor/file_list_gen.cmake)
  message(FATAL_ERROR
    "UI belum di-export. Buka components/ui/editor di LVGL Editor lalu tekan Ctrl+B "
    "(atau Ctrl+E) sekali, supaya *_gen.c dan file_list_gen.cmake terbentuk.")
endif()

if(ESP_PLATFORM)
  set(LV_EDITOR_PROJECT_SOURCES)
  include(${CMAKE_CURRENT_LIST_DIR}/editor/user_config.cmake)    # ui_events.c
  include(${CMAKE_CURRENT_LIST_DIR}/editor/file_list_gen.cmake)  # *_gen.c
  idf_component_register(SRCS ${LV_EDITOR_PROJECT_SOURCES} ${APP_UI_SRCS}
                         INCLUDE_DIRS . editor hooks routes
                         REQUIRES lvgl core)
  target_compile_definitions(${COMPONENT_LIB} PUBLIC LV_LVGL_H_INCLUDE_SIMPLE)
  # Kode hasil generate bukan milik kita: jangan biarkan warning-nya menggagalkan build
  target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-variable -Wno-unused-function)
else()
  # CMake hasil generate Editor -> target lib-ui (butuh target lvgl sudah ada)
  add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/editor ${CMAKE_BINARY_DIR}/lib-ui)
  target_compile_definitions(lib-ui PUBLIC LV_LVGL_H_INCLUDE_SIMPLE)

  add_library(ui STATIC ${APP_UI_SRCS})
  target_include_directories(ui PUBLIC
      ${CMAKE_CURRENT_LIST_DIR}
      ${CMAKE_CURRENT_LIST_DIR}/editor
      ${CMAKE_CURRENT_LIST_DIR}/hooks
      ${CMAKE_CURRENT_LIST_DIR}/routes)
  target_link_libraries(ui PUBLIC lib-ui core lvgl)
  target_compile_options(ui PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
endif()
