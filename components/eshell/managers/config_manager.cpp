#include "config_manager.hpp"
#include "nvs.h"
#include "nvs_flash.h"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include <stdio.h>
#include <string.h>

#define printf eshell::print

namespace eshell {

const char* ConfigManager::NAMESPACE = "eshell_cfg";
static bool s_is_locked = true;

bool ConfigManager::is_locked() {
    return s_is_locked;
}

void ConfigManager::set_locked(bool locked) {
    s_is_locked = locked;
}

bool ConfigManager::verify_password(const char* password) {
    if (!password) return false;
    std::string pass = get_string("web_pass", ESH_DEFAULT_WEB_PASS);
    return (pass == password);
}

bool ConfigManager::init() {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        ret = nvs_flash_init();
    }
    return ret == ESP_OK;
}

bool ConfigManager::set(const char* key, const char* value) {
    if (!key || !value) return false;

    nvs_handle_t handle;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) return false;

    err = nvs_set_str(handle, key, value);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    return err == ESP_OK;
}

bool ConfigManager::get(const char* key, std::string& value) {
    if (!key) return false;

    nvs_handle_t handle;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) return false;

    size_t required_size = 0;
    err = nvs_get_str(handle, key, NULL, &required_size);
    if (err == ESP_OK && required_size > 0) {
        char* buf = (char*)malloc(required_size);
        if (buf) {
            nvs_get_str(handle, key, buf, &required_size);
            value = std::string(buf);
            free(buf);
            nvs_close(handle);
            return true;
        }
    }
    nvs_close(handle);
    return false;
}

std::string ConfigManager::get_string(const char* key, const char* default_val) {
    std::string val;
    if (get(key, val) && !val.empty()) {
        return val;
    }
    return default_val ? default_val : "";
}

int ConfigManager::get_int(const char* key, int default_val) {
    std::string val;
    if (get(key, val) && !val.empty()) {
        return atoi(val.c_str());
    }
    return default_val;
}

bool ConfigManager::remove(const char* key) {
    if (!key) return false;

    nvs_handle_t handle;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) return false;

    err = nvs_erase_key(handle, key);
    if (err == ESP_OK) {
        nvs_commit(handle);
    }
    nvs_close(handle);
    return err == ESP_OK;
}

void ConfigManager::list_all() {
    printf("\r\n\033[1;36mStored Configuration Keys (NVS / %s):\033[0m\r\n", NAMESPACE);
    printf("--------------------------------------------------\r\n");

    nvs_iterator_t it = NULL;
    esp_err_t res = nvs_entry_find("nvs", NAMESPACE, NVS_TYPE_STR, &it);

    size_t count = 0;
    while (res == ESP_OK && it != NULL) {
        nvs_entry_info_t info;
        nvs_entry_info(it, &info);
        std::string val;
        get(info.key, val);
        bool is_sensitive = (strstr(info.key, "pass") != nullptr ||
                             strstr(info.key, "secret") != nullptr ||
                             strstr(info.key, "token") != nullptr);
        if (is_sensitive) {
            printf("  \033[1;33m%-20s\033[0m = ********\r\n", info.key);
        } else {
            printf("  \033[1;33m%-20s\033[0m = %s\r\n", info.key, val.c_str());
        }
        count++;
        res = nvs_entry_next(&it);
    }
    if (it != NULL) {
        nvs_release_iterator(it);
    }

    if (count == 0) {
        printf("  (No configuration keys stored)\r\n");
    }
    printf("--------------------------------------------------\r\n\r\n");
    fflush(stdout);
}

} // namespace eshell
