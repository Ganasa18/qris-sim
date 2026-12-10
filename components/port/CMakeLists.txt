# Port interfaces (headers only): vendor_sdk.h, osal.h, mqtt_port.h, board.h.
add_library(port INTERFACE)
target_include_directories(port INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
