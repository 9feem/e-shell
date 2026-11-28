#include "network_manager.hpp"
#include "web_server_manager.hpp"
#include "time_manager.hpp"
#include "config_manager.hpp"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

#define printf eshell::print

namespace eshell {

bool NetworkManager::initialized_ = false;
bool NetworkManager::connected_ = false;

static const char* authmode_to_str(wifi_auth_mode_t authmode) {
    switch (authmode) {
        case WIFI_AUTH_OPEN:         return "Open";
        case WIFI_AUTH_WEP:          return "WEP";
        case WIFI_AUTH_WPA_PSK:      return "WPA";
        case WIFI_AUTH_WPA2_PSK:     return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
        case WIFI_AUTH_WPA3_PSK:     return "WPA3";
        case WIFI_AUTH_WPA2_WPA3_PSK:return "WPA2/WPA3";
        default:                     return "Unknown";
    }
}

void NetworkManager::event_handler(void* arg, const char* event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        connected_ = false;
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        connected_ = true;
        // Start NTP Clock Synchronization
        TimeManager::init_sntp();
        // Start Web Terminal automatically as soon as IP is assigned
        uint16_t web_port = (uint16_t)ConfigManager::get_int("web_port", ESH_DEFAULT_WEB_PORT);
        WebServerManager::start(web_port);
    }
}

bool NetworkManager::init() {
    if (initialized_) return true;

    // Initialize NVS (required by Wi-Fi driver)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL);

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();

    // Check if Wi-Fi credentials are already saved in NVS
    wifi_config_t saved_cfg = {};
    if (esp_wifi_get_config(WIFI_IF_STA, &saved_cfg) == ESP_OK) {
        if (strlen((char*)saved_cfg.sta.ssid) > 0) {
            printf("[Wi-Fi] Auto-connecting to saved network '%s'...\r\n", (char*)saved_cfg.sta.ssid);
            esp_wifi_connect();
        }
    }

    initialized_ = true;
    return true;
}

bool NetworkManager::is_connected() {
    return connected_;
}

bool NetworkManager::scan() {
    init();

    printf("Scanning Wi-Fi networks (2.4 GHz)...\r\n");
    fflush(stdout);

    wifi_scan_config_t scan_config = {};
    esp_wifi_scan_start(&scan_config, true);

    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);

    if (ap_count == 0) {
        printf("No Wi-Fi networks found.\r\n");
        return true;
    }

    wifi_ap_record_t* ap_records = (wifi_ap_record_t*)malloc(sizeof(wifi_ap_record_t) * ap_count);
    if (!ap_records) {
        printf("\033[1;31mError: Out of memory for scan results\033[0m\r\n");
        return false;
    }

    esp_wifi_scan_get_ap_records(&ap_count, ap_records);

    printf("\r\n\033[1;36mFound %u Wi-Fi Networks:\033[0m\r\n", ap_count);
    printf("----------------------------------------------------------------------\r\n");
    printf("  %-32s %-6s %-12s %-8s\r\n", "SSID", "RSSI", "Security", "Channel");
    printf("----------------------------------------------------------------------\r\n");

    for (uint16_t i = 0; i < ap_count; ++i) {
        printf("  %-32.32s %-6d %-12s %-8u\r\n",
               (char*)ap_records[i].ssid,
               ap_records[i].rssi,
               authmode_to_str(ap_records[i].authmode),
               ap_records[i].primary);
    }

    printf("----------------------------------------------------------------------\r\n\r\n");
    fflush(stdout);
    free(ap_records);
    return true;
}

bool NetworkManager::connect(const char* ssid, const char* password) {
    if (!ssid || strlen(ssid) == 0) {
        printf("\033[1;31mError: SSID cannot be empty\033[0m\r\n");
        return false;
    }

    init();

    printf("Connecting to Wi-Fi '%s'...\r\n", ssid);
    fflush(stdout);

    wifi_config_t wifi_cfg = {};
    strncpy((char*)wifi_cfg.sta.ssid, ssid, sizeof(wifi_cfg.sta.ssid) - 1);
    if (password && strlen(password) > 0) {
        strncpy((char*)wifi_cfg.sta.password, password, sizeof(wifi_cfg.sta.password) - 1);
    }

    esp_wifi_disconnect();
    esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg);
    esp_wifi_connect();

    // Wait up to 10 seconds for IP
    for (int i = 0; i < 20; ++i) {
        vTaskDelay(pdMS_TO_TICKS(500));
        if (connected_) {
            printf("\033[1;32mConnected successfully!\033[0m\r\n");
            print_status();
            return true;
        }
    }

    printf("\033[1;31mConnection timed out. Check SSID and password.\033[0m\r\n");
    return false;
}

bool NetworkManager::disconnect() {
    init();
    esp_wifi_disconnect();
    connected_ = false;
    printf("Wi-Fi disconnected.\r\n");
    return true;
}

bool NetworkManager::clear_credentials() {
    init();
    wifi_config_t empty_cfg = {};
    esp_wifi_disconnect();
    esp_wifi_set_config(WIFI_IF_STA, &empty_cfg);
    connected_ = false;
    printf("Saved Wi-Fi credentials cleared successfully.\r\n");
    return true;
}

void NetworkManager::print_status() {
    init();

    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    esp_netif_ip_info_t ip_info;
    memset(&ip_info, 0, sizeof(ip_info));
    if (netif) {
        esp_netif_get_ip_info(netif, &ip_info);
    }

    wifi_ap_record_t ap_info;
    bool is_ap_connected = (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK);

    printf("\r\n\033[1;36mWi-Fi Network Status:\033[0m\r\n");
    printf("--------------------------------------------------\r\n");
    printf("  Status       : %s\r\n", is_ap_connected ? "\033[1;32mConnected\033[0m" : "\033[1;31mDisconnected\033[0m");

    if (is_ap_connected) {
        printf("  SSID         : %s\r\n", (char*)ap_info.ssid);
        printf("  RSSI         : %d dBm\r\n", ap_info.rssi);
        printf("  Channel      : %u\r\n", ap_info.primary);
        printf("  IP Address   : " IPSTR "\r\n", IP2STR(&ip_info.ip));
        printf("  Subnet Mask  : " IPSTR "\r\n", IP2STR(&ip_info.netmask));
        printf("  Gateway      : " IPSTR "\r\n", IP2STR(&ip_info.gw));
        printf("  Web Console  : http://" IPSTR "\r\n", IP2STR(&ip_info.ip));
    }
    printf("--------------------------------------------------\r\n\r\n");
    fflush(stdout);
}

} // namespace eshell
