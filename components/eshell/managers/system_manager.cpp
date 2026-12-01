#include "system_manager.hpp"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_chip_info.h"
#include "esp_mac.h"
#include "esp_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "core/output.hpp"
#include "sdkconfig.h"
#include <stdio.h>

#define printf eshell::print

namespace eshell {

uint64_t SystemManager::get_uptime_seconds() {
    return (uint64_t)(esp_timer_get_time() / 1000000ULL);
}

std::string SystemManager::get_uptime_string() {
    uint64_t total_sec = get_uptime_seconds();
    uint32_t days = total_sec / 86400;
    uint32_t hours = (total_sec % 86400) / 3600;
    uint32_t mins = (total_sec % 3600) / 60;
    uint32_t secs = total_sec % 60;

    char buf[64];
    if (days > 0) {
        snprintf(buf, sizeof(buf), "%lud %luh %lum %lus", (unsigned long)days, (unsigned long)hours, (unsigned long)mins, (unsigned long)secs);
    } else if (hours > 0) {
        snprintf(buf, sizeof(buf), "%luh %lum %lus", (unsigned long)hours, (unsigned long)mins, (unsigned long)secs);
    } else if (mins > 0) {
        snprintf(buf, sizeof(buf), "%lum %lus", (unsigned long)mins, (unsigned long)secs);
    } else {
        snprintf(buf, sizeof(buf), "%lus", (unsigned long)secs);
    }
    return std::string(buf);
}

void SystemManager::print_system_info() {
    esp_chip_info_t chip;
    esp_chip_info(&chip);

    uint8_t mac[6] = {0};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);

    uint32_t flash_size = 0;
    esp_flash_get_size(NULL, &flash_size);

    printf("\r\n\033[1;36mDevice Hardware & System Info:\033[0m\r\n");
    printf("--------------------------------------------------\r\n");
    printf("  Target Platform : ESP32 DevKit V1\r\n");
    printf("  Chip Model      : ESP32 (Revision %d)\r\n", chip.revision);
    printf("  CPU Cores       : %d\r\n", chip.cores);
#ifdef CONFIG_BT_ENABLED
    printf("  Wireless        : %s%s%s\r\n",
           (chip.features & CHIP_FEATURE_WIFI_BGN) ? "Wi-Fi 802.11bgn " : "",
           (chip.features & CHIP_FEATURE_BT) ? "Bluetooth Classic " : "",
           (chip.features & CHIP_FEATURE_BLE) ? "BLE" : "");
#else
    printf("  Wireless        : %s%s\r\n",
           (chip.features & CHIP_FEATURE_WIFI_BGN) ? "Wi-Fi 802.11bgn " : "",
           (chip.features & (CHIP_FEATURE_BT | CHIP_FEATURE_BLE)) ? "(BT/BLE Disabled in FW)" : "");
#endif
    printf("  Flash Size      : %lu MB\r\n", (unsigned long)(flash_size / (1024 * 1024)));
    printf("  MAC Address     : %02X:%02X:%02X:%02X:%02X:%02X\r\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    printf("  IDF Version     : %s\r\n", esp_get_idf_version());
    printf("  Uptime          : %s\r\n", get_uptime_string().c_str());
    printf("--------------------------------------------------\r\n\r\n");
    fflush(stdout);
}

void SystemManager::reboot() {
    printf("\033[1;33mRestarting ESP32 in 1 second...\033[0m\r\n");
    fflush(stdout);
    xTaskCreate([](void*) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    }, "reboot_task", 2048, NULL, 5, NULL);
}

} // namespace eshell
