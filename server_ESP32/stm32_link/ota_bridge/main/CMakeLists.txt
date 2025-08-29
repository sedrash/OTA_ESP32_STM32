idf_component_register(SRCS "ota_bridge.c" "test.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_http_client spiffs stm_flash)

