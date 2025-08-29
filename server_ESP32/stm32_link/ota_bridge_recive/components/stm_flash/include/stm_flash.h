#ifndef _STM_FLASH_H
#define _STM_FLASH_H

#include <stdio.h>         // pour FILE*
#include "esp_err.h"       // pour esp_err_t
#include "stm_pro_mode.h"  // pour setupSTM, flashPage, etc.

/**
 * @brief Write the code into the flash memory of STM32Fxx
 * 
 * The data from the .bin file is written into the flash memory 
 * of the STM32, block-by-block.
 * 
 * @param flash_file File pointer of the .bin file to be flashed
 *   
 * @return ESP_OK - success, ESP_FAIL - failed
 */
esp_err_t writeTask(FILE *flash_file);

/**
 * @brief Read the flash memory of the STM32Fxx for verification
 * 
 * Reads the flash memory of the STM32 block-by-block and 
 * checks it against the data from the file.
 * 
 * @param flash_file File pointer of the .bin file to be verified against
 *   
 * @return ESP_OK - success, ESP_FAIL - failed
 */
esp_err_t readTask(FILE *flash_file);

/**
 * @brief Flash the .bin file to STM32Fxx, with read verification
 * 
 * @param file_name name of the .bin to be flashed (relative to SPIFFS base path)
 *   
 * @return ESP_OK - success, ESP_FAIL - failed
 */
esp_err_t flashSTM(const char *file_name);

#endif // _STM_FLASH_H

