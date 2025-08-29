#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "stm_flash.h"

#define TAG "OTA_BRIDGE"

// UART config
#define UART_PORT_NUM   UART_NUM_2
#define UART_BAUD_RATE  115200
#define UART_TX_PIN     17   // ESP32 TX -> STM32 RX
#define UART_RX_PIN     16   // ESP32 RX <- STM32 TX

// GPIO config
#define STM32_BOOT0_PIN 19   // ESP32 -> STM32 BOOT0
#define STM32_RESET_PIN 21   // ESP32 -> STM32 RESET

// Bootloader protocol
#define STM32_ACK  0x79
#define STM32_NACK 0x1F

// --------------------------------------------------
// Utils
// --------------------------------------------------
static bool uart_wait_ack(int timeout_ms) {
    uint8_t resp;
    int len = uart_read_bytes(UART_PORT_NUM, &resp, 1, timeout_ms / portTICK_PERIOD_MS);
    if (len > 0) {
        if (resp == STM32_ACK) {
            ESP_LOGI(TAG, "ACK received (0x79)");
            return true;
        } else if (resp == STM32_NACK) {
            ESP_LOGW(TAG, "NACK received (0x1F)");
            return false;
        } else {
            ESP_LOGW(TAG, "Unexpected byte: 0x%02X", resp);
            return false;
        }
    }
    ESP_LOGW(TAG, "No response from STM32");
    return false;
}

// --------------------------------------------------
// Bootloader commands
// --------------------------------------------------

// Synchronization
bool stm32_sync() {
    uint8_t start = 0x7F;
    uart_write_bytes(UART_PORT_NUM, (const char *)&start, 1);
    return uart_wait_ack(500);
}

// Erase flash
bool stm32_erase_memory() {
    uint8_t cmd[2] = {0x43, 0xBC};
    uart_write_bytes(UART_PORT_NUM, (const char *)cmd, 2);
    if (!uart_wait_ack(500)) return false;

    // Mass erase
    uint8_t mass_erase[2] = {0xFF, 0x00};
    uart_write_bytes(UART_PORT_NUM, (const char *)mass_erase, 2);
    return uart_wait_ack(2000);
}

// Write memory
bool stm32_write_memory(uint32_t addr, uint8_t *data, uint16_t len) {
    uint8_t cmd[2] = {0x31, 0xCE};
    uart_write_bytes(UART_PORT_NUM, (const char *)cmd, 2);
    if (!uart_wait_ack(500)) return false;

    // Send address
    uint8_t addr_buf[5];
    addr_buf[0] = (addr >> 24) & 0xFF;
    addr_buf[1] = (addr >> 16) & 0xFF;
    addr_buf[2] = (addr >> 8) & 0xFF;
    addr_buf[3] = addr & 0xFF;
    addr_buf[4] = addr_buf[0] ^ addr_buf[1] ^ addr_buf[2] ^ addr_buf[3];
    uart_write_bytes(UART_PORT_NUM, (const char *)addr_buf, 5);
    if (!uart_wait_ack(500)) return false;

    // Send data
    uint8_t packet[1 + 256 + 1];
    packet[0] = len - 1;
    memcpy(&packet[1], data, len);

    uint8_t checksum = packet[0];
    for (int i = 0; i < len; i++) checksum ^= data[i];
    packet[len + 1] = checksum;

    uart_write_bytes(UART_PORT_NUM, (const char *)packet, len + 2);
    return uart_wait_ack(1000);
}

// Go command
bool stm32_go(uint32_t addr) {
    uint8_t cmd[2] = {0x21, 0xDE};
    uart_write_bytes(UART_PORT_NUM, (const char *)cmd, 2);
    if (!uart_wait_ack(500)) return false;

    uint8_t addr_buf[5];
    addr_buf[0] = (addr >> 24) & 0xFF;
    addr_buf[1] = (addr >> 16) & 0xFF;
    addr_buf[2] = (addr >> 8) & 0xFF;
    addr_buf[3] = addr & 0xFF;
    addr_buf[4] = addr_buf[0] ^ addr_buf[1] ^ addr_buf[2] ^ addr_buf[3];
    uart_write_bytes(UART_PORT_NUM, (const char *)addr_buf, 5);

    return uart_wait_ack(500);
}

// --------------------------------------------------
// GPIO helpers
// --------------------------------------------------
void stm32_enter_bootloader(void) {
    gpio_set_level(STM32_BOOT0_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(STM32_RESET_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(50));
    gpio_set_level(STM32_RESET_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_LOGI(TAG, "STM32 set to bootloader mode");
}

// --------------------------------------------------
// Main
// --------------------------------------------------
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "stm_flash.h"

#define TAG "OTA_BRIDGE"

// UART config
#define UART_PORT_NUM   UART_NUM_2
#define UART_BAUD_RATE  115200
#define UART_TX_PIN     17   // ESP32 TX -> STM32 RX
#define UART_RX_PIN     16   // ESP32 RX <- STM32 TX

// GPIO config
#define STM32_BOOT0_PIN 19   // ESP32 -> STM32 BOOT0
#define STM32_RESET_PIN 21   // ESP32 -> STM32 RESET

// Bootloader protocol
#define STM32_ACK  0x79
#define STM32_NACK 0x1F

// --------------------------------------------------
// Utils
// --------------------------------------------------
static bool uart_wait_ack(int timeout_ms) {
    uint8_t resp;
    int len = uart_read_bytes(UART_PORT_NUM, &resp, 1, timeout_ms / portTICK_PERIOD_MS);
    if (len > 0) {
        if (resp == STM32_ACK) {
            ESP_LOGI(TAG, "ACK received (0x79)");
            return true;
        } else if (resp == STM32_NACK) {
            ESP_LOGW(TAG, "NACK received (0x1F)");
            return false;
        } else {
            ESP_LOGW(TAG, "Unexpected byte: 0x%02X", resp);
            return false;
        }
    }
    ESP_LOGW(TAG, "No response from STM32");
    return false;
}

// --------------------------------------------------
// Bootloader commands
// --------------------------------------------------

// Synchronization
bool stm32_sync() {
    uint8_t start = 0x7F;
    uart_write_bytes(UART_PORT_NUM, (const char *)&start, 1);
    return uart_wait_ack(500);
}

// Erase flash
bool stm32_erase_memory() {
    uint8_t cmd[2] = {0x43, 0xBC};
    uart_write_bytes(UART_PORT_NUM, (const char *)cmd, 2);
    if (!uart_wait_ack(500)) return false;

    // Mass erase
    uint8_t mass_erase[2] = {0xFF, 0x00};
    uart_write_bytes(UART_PORT_NUM, (const char *)mass_erase, 2);
    return uart_wait_ack(2000);
}

// Write memory
bool stm32_write_memory(uint32_t addr, uint8_t *data, uint16_t len) {
    uint8_t cmd[2] = {0x31, 0xCE};
    uart_write_bytes(UART_PORT_NUM, (const char *)cmd, 2);
    if (!uart_wait_ack(500)) return false;

    // Send address
    uint8_t addr_buf[5];
    addr_buf[0] = (addr >> 24) & 0xFF;
    addr_buf[1] = (addr >> 16) & 0xFF;
    addr_buf[2] = (addr >> 8) & 0xFF;
    addr_buf[3] = addr & 0xFF;
    addr_buf[4] = addr_buf[0] ^ addr_buf[1] ^ addr_buf[2] ^ addr_buf[3];
    uart_write_bytes(UART_PORT_NUM, (const char *)addr_buf, 5);
    if (!uart_wait_ack(500)) return false;

    // Send data
    uint8_t packet[1 + 256 + 1];
    packet[0] = len - 1;
    memcpy(&packet[1], data, len);

    uint8_t checksum = packet[0];
    for (int i = 0; i < len; i++) checksum ^= data[i];
    packet[len + 1] = checksum;

    uart_write_bytes(UART_PORT_NUM, (const char *)packet, len + 2);
    return uart_wait_ack(1000);
}

// Go command
bool stm32_go(uint32_t addr) {
    uint8_t cmd[2] = {0x21, 0xDE};
    uart_write_bytes(UART_PORT_NUM, (const char *)cmd, 2);
    if (!uart_wait_ack(500)) return false;

    uint8_t addr_buf[5];
    addr_buf[0] = (addr >> 24) & 0xFF;
    addr_buf[1] = (addr >> 16) & 0xFF;
    addr_buf[2] = (addr >> 8) & 0xFF;
    addr_buf[3] = addr & 0xFF;
    addr_buf[4] = addr_buf[0] ^ addr_buf[1] ^ addr_buf[2] ^ addr_buf[3];
    uart_write_bytes(UART_PORT_NUM, (const char *)addr_buf, 5);

    return uart_wait_ack(500);
}

// --------------------------------------------------
// GPIO helpers
// --------------------------------------------------
void stm32_enter_bootloader(void) {
    gpio_set_level(STM32_BOOT0_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(STM32_RESET_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(50));
    gpio_set_level(STM32_RESET_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_LOGI(TAG, "STM32 set to bootloader mode");
}

// --------------------------------------------------
// Main
// --------------------------------------------------
void app_main(void) {
    // Configure GPIO
    gpio_config_t io_conf = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << STM32_BOOT0_PIN) | (1ULL << STM32_RESET_PIN),
        .pull_down_en = 0,
        .pull_up_en = 0,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);

    // Configure UART
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_APB,
    };
    uart_driver_install(UART_PORT_NUM, 2048, 0, 0, NULL, 0);
    uart_param_config(UART_PORT_NUM, &uart_config);
    uart_set_pin(UART_PORT_NUM, UART_TX_PIN, UART_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    // Enter bootloader mode
    stm32_enter_bootloader();

    // 1. Sync
    if (!stm32_sync()) {
        ESP_LOGE(TAG, "Failed to sync with STM32");
        return;
    }

    // 2. Erase flash
    if (!stm32_erase_memory()) {
        ESP_LOGE(TAG, "Failed to erase STM32 flash");
        return;
    }

    // 3. Write firmware (simulate with test buffer)
    uint8_t fw_data[256];
    memset(fw_data, 0xFF, sizeof(fw_data));
    ESP_LOGI(TAG, "Writing test data...");
    if (!stm32_write_memory(0x08000000, fw_data, sizeof(fw_data))) {
        ESP_LOGE(TAG, "Failed to write firmware");
        return;
    }

    // 4. Go (start firmware)
    if (!stm32_go(0x08000000)) {
        ESP_LOGE(TAG, "Failed to start firmware");
        return;
    }

    ESP_LOGI(TAG, "OTA sequence completed successfully!");
}

