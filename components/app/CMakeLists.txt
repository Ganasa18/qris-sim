# Perakit: menyambungkan core (store/services) dengan ui. Dipakai sim dan C6.
if(ESP_PLATFORM)
  idf_component_register(SRCS app.c
                         INCLUDE_DIRS .
                         REQUIRES core ui port)
else()
  add_library(app STATIC ${CMAKE_CURRENT_LIST_DIR}/app.c)
  target_include_directories(app PUBLIC ${CMAKE_CURRENT_LIST_DIR})
  target_link_libraries(app PUBLIC core ui port)
  target_compile_options(app PRIVATE -Wall -Wextra -Wpedantic)
endif()
