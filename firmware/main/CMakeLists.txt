idf_component_register(
    SRCS main.c audio_io.c pipeline.c net_audio.c eth_init.c control.c profile.c debug_udp.c codecs.c
    INCLUDE_DIRS .
    REQUIRES lib esp_driver_i2s esp_driver_i2c esp_eth esp_netif esp_event esp_http_server json nvs_flash
)
