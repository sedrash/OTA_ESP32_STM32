cmake_minimum_required(VERSION 3.5)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Indiquer la table des partitions custom
idf_build_set_property(PARTITION_TABLE_CUSTOM ${CMAKE_SOURCE_DIR}/partitions.csv APPEND)

project(ota_bridge_receive)

