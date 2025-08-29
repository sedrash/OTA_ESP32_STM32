cmake_minimum_required(VERSION 3.5)

# Indique à ESP-IDF d’utiliser ton partitions.csv personnalisé
set(PARTITION_TABLE_CUSTOM_FILENAME ${CMAKE_SOURCE_DIR}/partitions.csv)
set(PARTITION_TABLE_FILENAME ${PARTITION_TABLE_CUSTOM_FILENAME})

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(ota_bridge_receive)

