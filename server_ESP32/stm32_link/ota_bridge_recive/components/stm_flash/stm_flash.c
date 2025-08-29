#include "stm_flash.h"
#include "logger.h"          // pour logI, logD, logE
#include "stm_pro_mode.h"    // pour setupSTM, flashPage, etc.

static const char *TAG_STM_FLASH = "stm_flash";

#define FILE_PATH_MAX 256
#define BASE_PATH "/spiffs/"


// -------------------------------
// Write firmware file to STM32
// -------------------------------
esp_err_t writeTask(FILE *flash_file)
{
    logI(TAG_STM_FLASH, "Write Task");

    char loadAddress[4] = {0x08, 0x00, 0x00, 0x00}; // STM32 flash base address 0x08000000
    char block[256] = {0};
    int curr_block = 0, bytes_read = 0;

    fseek(flash_file, 0, SEEK_SET);
    setupSTM();

    while ((bytes_read = fread(block, 1, 256, flash_file)) > 0)
    {
        curr_block++;
        logI(TAG_STM_FLASH, "Writing block %d (%d bytes)", curr_block, bytes_read);

        esp_err_t ret = flashPage(loadAddress, block);
        if (ret != ESP_OK)
        {
            logE(TAG_STM_FLASH, "Failed to flash block %d", curr_block);
            return ESP_FAIL;
        }

        incrementLoadAddress(loadAddress);
        memset(block, 0xFF, sizeof(block));
    }

    return ESP_OK;
}

// -------------------------------
// Read firmware back for verification
// -------------------------------
esp_err_t readTask(FILE *flash_file)
{
    logI(TAG_STM_FLASH, "Read & Verification Task");

    char readAddress[4] = {0x08, 0x00, 0x00, 0x00};
    char block[257] = {0};
    int curr_block = 0, bytes_read = 0;

    fseek(flash_file, 0, SEEK_SET);

    while ((bytes_read = fread(block, 1, 256, flash_file)) > 0)
    {
        curr_block++;
        logI(TAG_STM_FLASH, "Reading block %d (%d bytes)", curr_block, bytes_read);

        esp_err_t ret = readPage(readAddress, block);
        if (ret != ESP_OK)
        {
            logE(TAG_STM_FLASH, "Failed to read block %d", curr_block);
            return ESP_FAIL;
        }

        incrementLoadAddress(readAddress);
        memset(block, 0xFF, sizeof(block));
    }

    return ESP_OK;
}

// -------------------------------
// Flash STM32 with firmware file
// -------------------------------
esp_err_t flashSTM(const char *file_name)
{
    esp_err_t err = ESP_FAIL;

    char file_path[FILE_PATH_MAX];
    snprintf(file_path, sizeof(file_path), "%s%s", BASE_PATH, file_name);
    logD(TAG_STM_FLASH, "File path: %s", file_path);

    initGPIO();

    FILE *flash_file = fopen(file_path, "rb");
    if (flash_file == NULL)
    {
        logE(TAG_STM_FLASH, "Failed to open firmware file: %s", file_path);
        return ESP_FAIL;
    }

    logI(TAG_STM_FLASH, "Writing STM32 memory...");
    if (writeTask(flash_file) != ESP_OK)
    {
        logE(TAG_STM_FLASH, "Write task failed");
        goto cleanup;
    }

    logI(TAG_STM_FLASH, "Verifying STM32 memory...");
    if (readTask(flash_file) != ESP_OK)
    {
        logE(TAG_STM_FLASH, "Verification failed");
        goto cleanup;
    }

    err = ESP_OK;
    logI(TAG_STM_FLASH, "STM32 flashed successfully!");

cleanup:
    logI(TAG_STM_FLASH, "Ending connection");
    endConn();

    if (flash_file)
    {
        logI(TAG_STM_FLASH, "Closing file");
        fclose(flash_file);
    }

    return err;
}

