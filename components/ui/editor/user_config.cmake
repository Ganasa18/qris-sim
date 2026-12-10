# =============================================================================
# user_config.cmake - Add your custom source files here
# =============================================================================
# Dibaca CMakeLists.txt hasil generate Editor (dan oleh components/ui untuk
# build ESP-IDF). File di sini TIDAK ditimpa saat export.
# =============================================================================

list(APPEND LV_EDITOR_PROJECT_SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/ui_events.c
)
