#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#define TAG "OTA_SERVER"
#define WIFI_SSID "TeachableNetwork"
#define WIFI_PASS "KULeuven8200"
#define TCP_PORT 1234
#define BUF_SIZE 1024

// -------------------- WiFi --------------------
static void event_handler(void* arg, esp_event_base_t base, int32_t id, void* data) {
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "Disconnected, reconnecting...");
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
    }
}

static void wifi_init(void) {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL);

    wifi_config_t wifi_config = {0};
    strncpy((char*)wifi_config.sta.ssid, WIFI_SSID, sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, WIFI_PASS, sizeof(wifi_config.sta.password));

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
}

// -------------------- TCP Server --------------------
static void tcp_server_task(void *pv) {
    char rx_buffer[BUF_SIZE];
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    int listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (listen_sock < 0) {
        ESP_LOGE(TAG, "Failed to create socket");
        vTaskDelete(NULL);
        return;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(TCP_PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listen_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "Socket bind failed");
        close(listen_sock);
        vTaskDelete(NULL);
        return;
    }

    if (listen(listen_sock, 1) < 0) {
        ESP_LOGE(TAG, "Socket listen failed");
        close(listen_sock);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Listening on port %d", TCP_PORT);

    while (1) {
        int sock = accept(listen_sock, (struct sockaddr*)&client_addr, &addr_len);
        if (sock < 0) {
            ESP_LOGE(TAG, "Accept failed");
            continue;
        }
        ESP_LOGI(TAG, "Client connected");

        // ---- Lecture taille fichier (4 octets envoyés par le client) ----
        uint32_t expected_size = 0;
        int r = recv(sock, &expected_size, sizeof(expected_size), MSG_WAITALL);
        if (r != sizeof(expected_size)) {
            ESP_LOGE(TAG, "Failed to read firmware size");
            close(sock);
            continue;
        }
        ESP_LOGI(TAG, "Expecting firmware of %d bytes", expected_size);

        // ---- Lecture firmware ----
        int total = 0;
        while (total < expected_size) {
            int len = recv(sock, rx_buffer, sizeof(rx_buffer), 0);
            if (len <= 0) break;
            total += len;
            ESP_LOGI(TAG, "Received %d bytes (total=%d/%d)", len, total, expected_size);
        }

        if (total == expected_size) {
            ESP_LOGI(TAG, "Firmware received successfully (%d bytes)", total);
        } else {
            ESP_LOGW(TAG, "Firmware reception incomplete (got %d/%d bytes)", total, expected_size);
        }

        close(sock);
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Starting OTA server (PC→ESP32)...");

    nvs_flash_init();
    wifi_init();

    xTaskCreate(tcp_server_task, "tcp_server", 8192, NULL, 5, NULL);
}
