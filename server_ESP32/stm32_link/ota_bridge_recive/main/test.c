#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define TXD_PIN (GPIO_NUM_16)   // ESP32 TX2 -> STM32 RX (PA10)
#define RXD_PIN (GPIO_NUM_17)   // ESP32 RX2 -> STM32 TX (PA9)
#define UART_CONTROLLER UART_NUM_2
#define UART_BAUD_RATE 115200
#define UART_BUF_SIZE 1024

static const char *TAG = "STM_TEST";

void app_main(void)
{
    // Config UART
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };

    uart_param_config(UART_CONTROLLER, &uart_config);
    uart_set_pin(UART_CONTROLLER, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(UART_CONTROLLER, UART_BUF_SIZE, UART_BUF_SIZE, 0, NULL, 0);

    ESP_LOGI(TAG, "Sending 0x7F to STM32...");
    uint8_t sync = 0x7F;
    uart_write_bytes(UART_CONTROLLER, (const char *)&sync, 1);

    // Attente ACK
    uint8_t data[1];
    int len = uart_read_bytes(UART_CONTROLLER, data, 1, pdMS_TO_TICKS(1000));

    if (len > 0) {
        ESP_LOGI(TAG, "Received: 0x%02X", data[0]);
        if (data[0] == 0x79) {
            ESP_LOGI(TAG, "SUCCESS: STM32 Bootloader ACK received!");
        } else {
            ESP_LOGW(TAG, "Unexpected response");
        }
    } else {
        ESP_LOGE(TAG, "No response from STM32");
    }
}
