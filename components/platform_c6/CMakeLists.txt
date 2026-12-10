# Platform ESP32-C6 (Waveshare + ST7789 240x320 + ES8311).
# Hanya dipakai ESP-IDF; simulator memakai sim/ sebagai pasangannya.
#
#   drivers/   : disalin dari C6_Display (branch speaker-test)
#   osal_freertos.c, vendor_*_c6.c, board_c6.c : implementasi port/*.h
if(NOT ESP_PLATFORM)
  return()
endif()

file(GLOB C6_DRIVERS ${CMAKE_CURRENT_LIST_DIR}/drivers/*.c)
file(GLOB C6_CLIPS ${CMAKE_CURRENT_LIST_DIR}/../../assets/audio/*.wav)

# WAV -> array C (clips_gen.c) saat configure. Pengganti EMBED_FILES, yang
# tidak berjalan di PlatformIO. Hasil: const uint8_t clip_<nama>[] di flash
# + const uint32_t clip_<nama>_size. Array const tetap di flash (rodata).
set(CLIPS_GEN ${CMAKE_CURRENT_BINARY_DIR}/clips_gen.c)
# Tahap awal IDF (CMAKE_BUILD_EARLY_EXPANSION) hanya membaca REQUIRES: lewati.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
  set(_out "// GENERATED dari assets/audio oleh platform_c6/CMakeLists.txt. Jangan diedit.\n#include <stdint.h>\n")
  foreach(_wav ${C6_CLIPS})
    get_filename_component(_name ${_wav} NAME_WE)
    file(READ ${_wav} _hex HEX)
    file(SIZE ${_wav} _size)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _bytes "${_hex}")
    string(APPEND _out "const uint8_t clip_${_name}[] = {${_bytes}};\n")
    string(APPEND _out "const uint32_t clip_${_name}_size = ${_size};\n")
  endforeach()
  file(WRITE ${CLIPS_GEN}.tmp "${_out}")
  configure_file(${CLIPS_GEN}.tmp ${CLIPS_GEN} COPYONLY)   # tulis ulang hanya kalau berubah
endif()

idf_component_register(
    SRCS ${C6_DRIVERS}
         platform_c6.c
         osal_freertos.c
         c6_wifi.c
         vendor_net_c6.c
         vendor_audio_c6.c
         board_c6.c
         ${CLIPS_GEN}
    INCLUDE_DIRS . config drivers
    REQUIRES port lvgl
    PRIV_REQUIRES driver esp_lcd esp_driver_gpio esp_driver_i2c esp_driver_i2s
                  esp_driver_spi esp_timer esp_codec_dev
                  esp_wifi esp_netif esp_event nvs_flash mqtt mbedtls)
