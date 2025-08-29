file(REMOVE_RECURSE
  "bootloader/bootloader.bin"
  "bootloader/bootloader.elf"
  "bootloader/bootloader.map"
  "config/sdkconfig.cmake"
  "config/sdkconfig.h"
  "flash_project_args"
  "ota_client.bin"
  "ota_client.map"
  "project_elf_src_esp32.c"
  "CMakeFiles/ota_client.elf.dir/project_elf_src_esp32.c.obj"
  "CMakeFiles/ota_client.elf.dir/project_elf_src_esp32.c.obj.d"
  "ota_client.elf"
  "ota_client.elf.pdb"
  "project_elf_src_esp32.c"
)

# Per-language clean rules from dependency scanning.
foreach(lang C)
  include(CMakeFiles/ota_client.elf.dir/cmake_clean_${lang}.cmake OPTIONAL)
endforeach()
