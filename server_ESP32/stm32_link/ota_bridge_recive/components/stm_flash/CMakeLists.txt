idf_component_register(SRCS "stm_flash.c"
                       INCLUDE_DIRS "include"
                       REQUIRES freertos logger spiffs nvs_flash stm_pro_mode)

