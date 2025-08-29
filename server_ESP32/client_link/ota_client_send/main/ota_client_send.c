#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_http_client.h"

// ---- WiFi credentials ----
#define WIFI_SSID "TeachableNetwork"
#define WIFI_PASS "KULeuven8200"

// ---- URLs for test and firmware ----
#define FILE_URL "http://192.168.0.102/test.txt"
#define FIRMWARE_URL "http://192.168.0.102/ota_client.bin"

static const char *TAG = "ESP32_HTTP";

// ---------------- HTTP EVENT HANDLER ----------------
// This function is called when events occur during the HTTP transaction.
esp_err_t _http_event_handler(esp_http_client_event_t *evt) {
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:  
            // Called every time a chunk of data is received
            ESP_LOGI(TAG, "Received %d bytes", evt->data_len);
            printf("%.*s\n", evt->data_len, (char*)evt->data); // Print received data
            break;
        default:
            break;
    }
    return ESP_OK;
}

// ---------------- HTTP GET TASK ----------------
// Task that downloads a file via HTTP GET
void http_get_task(void *pvParameters) {
    // Configure HTTP client
    esp_http_client_config_t config = {
        .url = FILE_URL,  // For now, download test.txt
        .event_handler = _http_event_handler,
    };

    // Initialize HTTP client
    esp_http_client_handle_t client = esp_http_client_init(&config);

    // Perform the request
    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "HTTP GET OK, status = %d, content_length = %d",
                 esp_http_client_get_status_code(client),
                 esp_http_client_get_content_length(client));
    } else {
        ESP_LOGE(TAG, "HTTP GET error: %s", esp_err_to_name(err));
    }

    // Clean up
    esp_http_client_cleanup(client);
    vTaskDelete(NULL); // Delete this task when done
}

// ---------------- WIFI EVENT HANDLER ----------------
// Handles WiFi events such as connection, disconnection, or IP acquisition
static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        // Try to connect when WiFi starts
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        // Reconnect automatically if disconnected
        ESP_LOGI(TAG, "WiFi disconnected, retrying...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        // When ESP32 gets an IP address from the router
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));

        // Start HTTP GET only once WiFi connection is established
        xTaskCreate(&http_get_task, "http_get_task", 8192, NULL, 5, NULL);
    }
}

// ---------------- WIFI INIT ----------------
// Initializes WiFi in STA (station) mode
void wifi_init_sta(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register WiFi and IP event handlers
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        NULL,
                                                        NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        NULL,
                                                        NULL));

    // Configure WiFi with SSID and password
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };

    // Start WiFi in station mode
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "wifi_init_sta finished.");
}

// ---------------- MAIN APP ----------------
// Entry point of the program
void app_main(void) {
    wifi_init_sta(); // Start WiFi connection
}

