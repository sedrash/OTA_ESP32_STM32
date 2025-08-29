#include <stdio.h>
#include <dirent.h>
#include "esp_log.h"
#include "esp_err.h"
#include "esp_http_client.h"
#include "esp_spiffs.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "stm_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "OTA_BRIDGE"
// ---------------------- WiFi credentials ----------------------
#define WIFI_SSID "TeachableNetwork"
#define WIFI_PASS "KULeuven8200"
// ---------------------- Firmware info -------------------------
#define FIRMWARE_URL "http://192.168.0.102/firmware.bin"
#define FW_FILE_PATH "/spiffs/firmware.bin"

// Declare a handle for the event group
static EventGroupHandle_t wifi_event_group;
const int WIFI_CONNECTED_BIT = BIT0;

static esp_err_t init_spiffs(void);
static esp_err_t download_firmware(void);
static void list_spiffs_files(void);
static void check_firmware_file(int expected_size);
static void ota_task(void *pvParameter);

// --------------------------------------------------
// Initialize SPIFFS
// --------------------------------------------------
static esp_err_t init_spiffs(void) {
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = "storage",
        .max_files = 5,
        .format_if_mount_failed = true
    };
    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init SPIFFS (%s)", esp_err_to_name(ret));
        return ret;
    }
    size_t total = 0, used = 0;
    ret = esp_spiffs_info("storage", &total, &used);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "SPIFFS: total=%d, used=%d", total, used);
    } else {
        ESP_LOGE(TAG, "SPIFFS info failed (%s)", esp_err_to_name(ret));
    }
    return ESP_OK;
}

// --------------------------------------------------
// Download firmware (handles last partial block)
// --------------------------------------------------
static esp_err_t download_firmware(void) {
    esp_http_client_config_t config = {
        .url = FIRMWARE_URL,
        .timeout_ms = 30000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE(TAG, "Failed to init HTTP client");
        return ESP_FAIL;
    }
    esp_err_t err = esp_http_client_open(client, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open HTTP connection: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return err;
    }
    int content_length = esp_http_client_fetch_headers(client);
    ESP_LOGI(TAG, "HTTP Content length = %d", content_length);

    FILE *fp = fopen(FW_FILE_PATH, "wb");
    if (fp == NULL) {
        ESP_LOGE(TAG, "Failed to open file for writing");
        esp_http_client_cleanup(client);
        return ESP_FAIL;
    }

    char buffer[1024];
    int total_read = 0;
    while (total_read < content_length) {
        int data_read = esp_http_client_read(client, buffer, sizeof(buffer));
        if (data_read < 0) {
            ESP_LOGE(TAG, "Error reading data");
            fclose(fp);
            esp_http_client_cleanup(client);
            return ESP_FAIL;
        } else if (data_read == 0) {
            ESP_LOGW(TAG, "Connection closed early at %d/%d bytes", total_read, content_length);
            break;
        }
        fwrite(buffer, 1, data_read, fp);
        total_read += data_read;
        ESP_LOGI(TAG, "Downloaded %d/%d bytes", total_read, content_length);
    }

    fclose(fp);
    esp_http_client_close(client);
    esp_http_client_cleanup(client);

    if (total_read == content_length) {
        ESP_LOGI(TAG, "Download finished successfully: %d bytes written to %s", total_read, FW_FILE_PATH);
        check_firmware_file(content_length);
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "Download incomplete: %d/%d bytes", total_read, content_length);
        return ESP_FAIL;
    }
}

// --------------------------------------------------
// List files in SPIFFS
// --------------------------------------------------
static void list_spiffs_files(void) {
    DIR *dir = opendir("/spiffs");
    if (!dir) {
        ESP_LOGE(TAG, "Failed to open /spiffs directory");
        return;
    }
    ESP_LOGI(TAG, "Files in /spiffs:");
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        ESP_LOGI(TAG, "  %s", entry->d_name);
    }
    closedir(dir);
}

// --------------------------------------------------
// Check firmware file size
// --------------------------------------------------
static void check_firmware_file(int expected_size) {
    FILE *fp = fopen(FW_FILE_PATH, "rb");
    if (!fp) {
        ESP_LOGE(TAG, "Firmware file not found!");
        return;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fclose(fp);

    if (size == expected_size) {
        ESP_LOGI(TAG, "Firmware file verified: %ld bytes", size);
    } else {
        ESP_LOGW(TAG, "Firmware file size mismatch: got %ld, expected %d", size, expected_size);
    }
}

// --------------------------------------------------
// WiFi event handler
// --------------------------------------------------
static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi disconnected, retry...");
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
    }
}

// --------------------------------------------------
// Initialize WiFi in STA mode
// --------------------------------------------------
static void wifi_init_sta(void) {
    wifi_event_group = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "wifi_init_sta finished.");
}

// --------------------------------------------------
// OTA Task
// --------------------------------------------------
static void ota_task(void *pvParameter) {
    ESP_LOGI(TAG, "OTA Task waiting for WiFi connection...");
    xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdFALSE, portMAX_DELAY);
    ESP_LOGI(TAG, "WiFi connected. Starting OTA process...");

    if (download_firmware() == ESP_OK) {
        list_spiffs_files();
        ESP_LOGI(TAG, "Flashing firmware to STM32...");
        if (flashSTM(FW_FILE_PATH) == ESP_OK) {
            ESP_LOGI(TAG, "Firmware update completed successfully!");
        } else {
            ESP_LOGE(TAG, "Firmware update failed!");
        }
    } else {
        ESP_LOGE(TAG, "Failed to download firmware");
    }

    vTaskDelete(NULL);
}

// --------------------------------------------------
// Main
// --------------------------------------------------
void app_main(void) {
    ESP_LOGI(TAG, "Starting STM32 OTA Bridge TEST...");

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    if (init_spiffs() != ESP_OK) {
        ESP_LOGE(TAG, "SPIFFS init failed, stopping.");
        return;
    }

    wifi_init_sta();
    xTaskCreate(&ota_task, "ota_task", 8192, NULL, 5, NULL); // bigger stack
}

