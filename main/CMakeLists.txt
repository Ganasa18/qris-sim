# Titik masuk firmware ESP32-C6. Semua logika ada di components/.
idf_component_register(SRCS main.c
                       PRIV_REQUIRES app platform_c6 port core)
