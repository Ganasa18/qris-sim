# Wires core (store/services) to the UI. Platform code calls app_start().
add_library(app STATIC ${CMAKE_CURRENT_LIST_DIR}/app.c)
target_include_directories(app PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(app PUBLIC core ui port)
target_compile_options(app PRIVATE -Wall -Wextra -Wpedantic)
