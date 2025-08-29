# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/home/sedra/esp-idf-v4.4.4/components/bootloader/subproject")
  file(MAKE_DIRECTORY "/home/sedra/esp-idf-v4.4.4/components/bootloader/subproject")
endif()
file(MAKE_DIRECTORY
  "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader"
  "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader-prefix"
  "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader-prefix/tmp"
  "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader-prefix/src/bootloader-stamp"
  "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader-prefix/src"
  "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/sedra/Documents/projet_KU/OTA_ESP32_STM32/server_ESP32/client_link/ota_client_receive/build/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
