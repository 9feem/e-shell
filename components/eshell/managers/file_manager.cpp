#include "file_manager.hpp"
#include "esp_spiffs.h"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#define printf eshell::print

namespace eshell {

bool FileManager::mounted_ = false;

std::string FileManager::resolve_path(const char* filename) {
    if (!filename || strlen(filename) == 0) {
        return ESH_FS_MOUNT_POINT;
    }
    std::string s(filename);
    if (s.rfind(ESH_FS_MOUNT_POINT, 0) == 0) {
        return s;
    }
    if (s[0] == '/') {
        return std::string(ESH_FS_MOUNT_POINT) + s;
    }
    return std::string(ESH_FS_MOUNT_POINT) + "/" + s;
}

bool FileManager::init() {
    esp_vfs_spiffs_conf_t conf = {
        .base_path = ESH_FS_MOUNT_POINT,
        .partition_label = ESH_FS_PARTITION,
        .max_files = 5,
        .format_if_mount_failed = true
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK) {
        printf("\033[1;31m[Storage] Failed to mount SPIFFS (%s)\033[0m\r\n", esp_err_to_name(ret));
        mounted_ = false;
        return false;
    }

    mounted_ = true;
    return true;
}

bool FileManager::is_mounted() {
    return mounted_;
}

void FileManager::print_fs_info() {
    if (!mounted_) {
        printf("\033[1;31mError: File system is not mounted.\033[0m\r\n");
        return;
    }

    size_t total = 0, used = 0;
    esp_err_t ret = esp_spiffs_info(ESH_FS_PARTITION, &total, &used);
    if (ret != ESP_OK) {
        printf("\033[1;31mError retrieving storage info (%s)\033[0m\r\n", esp_err_to_name(ret));
        return;
    }

    printf("\r\n\033[1;36mSPIFFS Storage Information (%s):\033[0m\r\n", ESH_FS_MOUNT_POINT);
    printf("--------------------------------------------------\r\n");
    printf("  Total Space   : %lu bytes (%lu KB)\r\n", (unsigned long)total, (unsigned long)(total / 1024));
    printf("  Used Space    : %lu bytes (%lu KB)\r\n", (unsigned long)used, (unsigned long)(used / 1024));
    printf("  Free Space    : %lu bytes (%lu KB)\r\n", (unsigned long)(total - used), (unsigned long)((total - used) / 1024));
    printf("  Usage         : %.1f%%\r\n", total > 0 ? ((float)used / (float)total) * 100.0f : 0.0f);
    printf("--------------------------------------------------\r\n\r\n");
    fflush(stdout);
}

bool FileManager::list_files(const char* dir_path) {
    if (!mounted_) {
        printf("\033[1;31mError: File system is not mounted.\033[0m\r\n");
        return false;
    }

    std::string full_path = resolve_path(dir_path);
    DIR* dir = opendir(full_path.c_str());
    if (!dir) {
        printf("\033[1;31mError: Cannot open directory '%s'\033[0m\r\n", full_path.c_str());
        return false;
    }

    printf("\r\n\033[1;36mDirectory listing of %s:\033[0m\r\n", full_path.c_str());
    printf("--------------------------------------------------\r\n");
    printf("  %-24s %-12s\r\n", "File Name", "Size (Bytes)");
    printf("--------------------------------------------------\r\n");

    struct dirent* entry;
    size_t file_count = 0;
    size_t total_size = 0;

    while ((entry = readdir(dir)) != NULL) {
        std::string filepath = full_path;
        if (!filepath.empty() && filepath.back() != '/' && entry->d_name[0] != '/') {
            filepath += "/";
        }
        filepath += entry->d_name;
        struct stat st;
        if (stat(filepath.c_str(), &st) == 0) {
            printf("  %-24s %-12lu\r\n", entry->d_name, (unsigned long)st.st_size);
            total_size += st.st_size;
        } else {
            printf("  %-24s %-12s\r\n", entry->d_name, "-");
        }
        file_count++;
    }
    closedir(dir);

    printf("--------------------------------------------------\r\n");
    printf("  Total: %lu file(s), %lu bytes\r\n\r\n", (unsigned long)file_count, (unsigned long)total_size);
    fflush(stdout);
    return true;
}

bool FileManager::read_file(const char* filename) {
    if (!mounted_) {
        printf("\033[1;31mError: File system is not mounted.\033[0m\r\n");
        return false;
    }

    std::string path = resolve_path(filename);
    FILE* f = fopen(path.c_str(), "r");
    if (!f) {
        printf("\033[1;31mError: Cannot open file '%s'\033[0m\r\n", filename);
        return false;
    }

    char buffer[256];
    while (fgets(buffer, sizeof(buffer), f) != NULL) {
        printf("%s", buffer);
    }
    printf("\r\n");
    fflush(stdout);
    fclose(f);
    return true;
}

bool FileManager::write_file(const char* filename, const char* content, bool append) {
    if (!mounted_) {
        printf("\033[1;31mError: File system is not mounted.\033[0m\r\n");
        return false;
    }

    std::string path = resolve_path(filename);
    FILE* f = fopen(path.c_str(), append ? "a" : "w");
    if (!f) {
        printf("\033[1;31mError: Cannot write to file '%s'\033[0m\r\n", filename);
        return false;
    }

    if (content) {
        fputs(content, f);
        fputc('\n', f);
    }
    fclose(f);
    printf("File '%s' written successfully.\r\n", filename);
    fflush(stdout);
    return true;
}

bool FileManager::delete_file(const char* filename) {
    if (!mounted_) {
        printf("\033[1;31mError: File system is not mounted.\033[0m\r\n");
        return false;
    }

    std::string path = resolve_path(filename);
    if (unlink(path.c_str()) == 0) {
        printf("File '%s' deleted successfully.\r\n", filename);
        fflush(stdout);
        return true;
    } else {
        printf("\033[1;31mError: Could not delete file '%s'\033[0m\r\n", filename);
        return false;
    }
}

bool FileManager::format() {
    if (mounted_) {
        esp_vfs_spiffs_unregister(ESH_FS_PARTITION);
        mounted_ = false;
    }
    printf("Formatting SPIFFS flash partition... Please wait.\r\n");
    fflush(stdout);
    esp_err_t ret = esp_spiffs_format(ESH_FS_PARTITION);
    if (ret == ESP_OK) {
        printf("Flash storage formatted successfully.\r\n");
        fflush(stdout);
        init();
        return true;
    } else {
        printf("\033[1;31mError: Format failed (%s)\033[0m\r\n", esp_err_to_name(ret));
        init();
        return false;
    }
}

} // namespace eshell
