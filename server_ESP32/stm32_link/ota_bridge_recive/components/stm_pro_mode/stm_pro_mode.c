#include "stm_pro_mode.h"
#include "logger.h"  

static const char *TAG_STM_PRO = "stm_pro_mode";

// ----------------------------------------------------
// UART initialization for STM32 flashing
// ----------------------------------------------------
void initFlashUART(void)
{
    const uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_EVEN,         // Required by STM32 bootloader
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };

    uart_driver_install(UART_CONTROLLER, UART_BUF_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(UART_CONTROLLER, &uart_config);
    uart_set_pin(UART_CONTROLLER, TXD_PIN, RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    logI(TAG_STM_PRO, "Flash UART initialized");
}

// ----------------------------------------------------
// SPIFFS initialization (used if firmware is stored locally)
// ----------------------------------------------------
void initSPIFFS(void)
{
    logI(TAG_STM_PRO, "Initializing SPIFFS");

    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = NULL,
        .max_files = 5,
        .format_if_mount_failed = true
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            logE(TAG_STM_PRO, "Failed to mount or format filesystem");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            logE(TAG_STM_PRO, "Failed to find SPIFFS partition");
        } else {
            logE(TAG_STM_PRO, "Failed to initialize SPIFFS (%s)", esp_err_to_name(ret));
        }
        return;
    }

    size_t total, used;
    if (esp_spiffs_info(NULL, &total, &used) == ESP_OK) {
        logI(TAG_STM_PRO, "Partition size: total=%d, used=%d", total, used);
    }
}

// ----------------------------------------------------
// GPIO control for STM32 reset/boot pins
// ----------------------------------------------------
void initGPIO(void)
{
    // Example if you want to control BOOT0 and RESET pins from ESP32
    // gpio_set_direction(RESET_PIN, GPIO_MODE_OUTPUT);
    // gpio_set_level(RESET_PIN, HIGH);
    // gpio_set_direction(BOOT0_PIN, GPIO_MODE_OUTPUT);
    // gpio_set_level(BOOT0_PIN, HIGH);

    // logI(TAG_STM_PRO, "GPIO Initialized");
}

void resetSTM(void)
{
    // Example reset sequence:
    // gpio_set_level(RESET_PIN, LOW);
    // vTaskDelay(100 / portTICK_PERIOD_MS);
    // gpio_set_level(RESET_PIN, HIGH);
    // vTaskDelay(500 / portTICK_PERIOD_MS);

    logI(TAG_STM_PRO, "Reset sequence executed");
}

void endConn(void)
{
    // Example cleanup:
    // gpio_set_level(RESET_PIN, LOW);
    // gpio_set_level(BOOT0_PIN, LOW);
    // resetSTM();

    logI(TAG_STM_PRO, "Connection ended");
}

// ----------------------------------------------------
// STM32 Bootloader Command Sequence
// ----------------------------------------------------
void setupSTM(void)
{
    resetSTM();
    cmdSync();
    cmdGet();
    cmdVersion();
    cmdId();
    cmdErase();
    cmdExtErase();
}

int cmdSync(void)
{
    logI(TAG_STM_PRO, "SYNC");
    char bytes[] = {0x7F};
    return sendBytes(bytes, sizeof(bytes), 1);
}

int cmdGet(void)
{
    logI(TAG_STM_PRO, "GET");
    char bytes[] = {0x00, 0xFF};
    return sendBytes(bytes, sizeof(bytes), 15);
}

int cmdVersion(void)
{
    logI(TAG_STM_PRO, "GET VERSION & READ PROTECTION STATUS");
    char bytes[] = {0x01, 0xFE};
    return sendBytes(bytes, sizeof(bytes), 5);
}

int cmdId(void)
{
    logI(TAG_STM_PRO, "CHECK ID");
    char bytes[] = {0x02, 0xFD};
    return sendBytes(bytes, sizeof(bytes), 5);
}

int cmdErase(void)
{
    logI(TAG_STM_PRO, "ERASE MEMORY");
    char bytes[] = {0x43, 0xBC};
    if (sendBytes(bytes, sizeof(bytes), 1) == 1) {
        char params[] = {0xFF, 0x00}; // Global erase
        return sendBytes(params, sizeof(params), 1);
    }
    return 0;
}

int cmdExtErase(void)
{
    logI(TAG_STM_PRO, "EXTENDED ERASE MEMORY");
    char bytes[] = {0x44, 0xBB};
    if (sendBytes(bytes, sizeof(bytes), 1) == 1) {
        char params[] = {0xFF, 0xFF, 0x00}; // Extended global erase
        return sendBytes(params, sizeof(params), 1);
    }
    return 0;
}

int cmdWrite(void)
{
    logI(TAG_STM_PRO, "WRITE MEMORY");
    char bytes[] = {0x31, 0xCE};
    return sendBytes(bytes, sizeof(bytes), 1);
}

int cmdRead(void)
{
    logI(TAG_STM_PRO, "READ MEMORY");
    char bytes[] = {0x11, 0xEE};
    return sendBytes(bytes, sizeof(bytes), 1);
}

int loadAddress(const char adrMS, const char adrMI, const char adrLI, const char adrLS)
{
    char xor = adrMS ^ adrMI ^ adrLI ^ adrLS;
    char params[] = {adrMS, adrMI, adrLI, adrLS, xor};
    return sendBytes(params, sizeof(params), 1);
}

// ----------------------------------------------------
// Data send/receive helpers
// ----------------------------------------------------
int sendBytes(const char *bytes, int count, int resp)
{
    sendData(TAG_STM_PRO, bytes, count);
    int length = waitForSerialData(resp, SERIAL_TIMEOUT);

    if (length > 0) {
        uint8_t data[length];
        int rxBytes = uart_read_bytes(UART_CONTROLLER, data, length, 1000 / portTICK_RATE_MS);

        if (rxBytes > 0 && data[0] == ACK) {
            logI(TAG_STM_PRO, "ACK received");
            return 1;
        } else {
            logE(TAG_STM_PRO, "NACK or wrong response");
            return 0;
        }
    } else {
        logE(TAG_STM_PRO, "Serial Timeout");
        return 0;
    }
}

int sendData(const char *logName, const char *data, const int count)
{
    return uart_write_bytes(UART_CONTROLLER, data, count);
}

int waitForSerialData(int dataCount, int timeout)
{
    int timer = 0;
    int length = 0;
    while (timer < timeout) {
        uart_get_buffered_data_len(UART_CONTROLLER, (size_t *)&length);
        if (length >= dataCount) {
            return length;
        }
        vTaskDelay(1 / portTICK_PERIOD_MS);
        timer++;
    }
    return 0;
}

// ----------------------------------------------------
// Address increment helper
// ----------------------------------------------------
void incrementLoadAddress(char *loadAddr)
{
    loadAddr[2] += 1;
    if (loadAddr[2] == 0) {
        loadAddr[1] += 1;
        if (loadAddr[1] == 0) {
            loadAddr[0] += 1;
        }
    }
}

// ----------------------------------------------------
// Flash a 256-byte page
// ----------------------------------------------------
esp_err_t flashPage(const char *address, const char *data)
{
    logI(TAG_STM_PRO, "Flashing Page");

    cmdWrite();
    loadAddress(address[0], address[1], address[2], address[3]);

    char xor = 0xFF;
    char sz = 0xFF;

    sendData(TAG_STM_PRO, &sz, 1);

    for (int i = 0; i < 256; i++) {
        sendData(TAG_STM_PRO, &data[i], 1);
        xor ^= data[i];
    }

    sendData(TAG_STM_PRO, &xor, 1);

    int length = waitForSerialData(1, SERIAL_TIMEOUT);
    if (length > 0) {
        uint8_t data[length];
        int rxBytes = uart_read_bytes(UART_CONTROLLER, data, length, 1000 / portTICK_RATE_MS);
        if (rxBytes > 0 && data[0] == ACK) {
            logI(TAG_STM_PRO, "Page flashed successfully");
            return ESP_OK;
        } else {
            logE(TAG_STM_PRO, "Flash failure");
            return ESP_FAIL;
        }
    } else {
        logE(TAG_STM_PRO, "Serial Timeout");
    }
    return ESP_FAIL;
}

// ----------------------------------------------------
// Read back a 256-byte page
// ----------------------------------------------------
esp_err_t readPage(const char *address, const char *data)
{
    logI(TAG_STM_PRO, "Reading page");
    char param[] = {0xFF, 0x00}; // Read 256 bytes

    cmdRead();
    loadAddress(address[0], address[1], address[2], address[3]);
    sendData(TAG_STM_PRO, param, sizeof(param));

    int length = waitForSerialData(257, SERIAL_TIMEOUT);
    if (length > 0) {
        uint8_t uart_data[length];
        int rxBytes = uart_read_bytes(UART_CONTROLLER, uart_data, length, 1000 / portTICK_RATE_MS);

        if (rxBytes > 0 && uart_data[0] == ACK) {
            logI(TAG_STM_PRO, "Page read successfully");
            memcpy((void *)data, uart_data, 257);
        } else {
            logE(TAG_STM_PRO, "Read failure");
            return ESP_FAIL;
        }
    } else {
        logE(TAG_STM_PRO, "Serial Timeout");
        return ESP_FAIL;
    }

    return ESP_OK;
}

