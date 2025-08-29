file(REMOVE_RECURSE
  "bootloader/bootloader.bin"
  "bootloader/bootloader.elf"
  "bootloader/bootloader.map"
  "config/sdkconfig.cmake"
  "config/sdkconfig.h"
  "flash_project_args"
  "project_elf_src_esp32.c"
  "stm32_test.bin"
  "stm32_test.map"
  "CMakeFiles/stm32_test.elf.dir/project_elf_src_esp32.c.obj"
  "CMakeFiles/stm32_test.elf.dir/project_elf_src_esp32.c.obj.d"
  "project_elf_src_esp32.c"
  "stm32_test.elf"
  "stm32_test.elf.pdb"
)

# Per-language clean rules from dependency scanning.
foreach(lang C)
  include(CMakeFiles/stm32_test.elf.dir/cmake_clean_${lang}.cmake OPTIONAL)
endforeach()
