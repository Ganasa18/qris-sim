# Project ESP-IDF (firmware ESP32-C6). Dibaca PlatformIO / idf.py.
# Simulator dan unit test TIDAK lewat file ini: lihat sim/ dan tests/.
cmake_minimum_required(VERSION 3.16)

# sim/ dan tests/ bukan komponen IDF. components/ dipindai otomatis.
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(qris_soundbox)
