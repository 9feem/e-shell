#include "file_cmds.hpp"
#include "registry.hpp"
#include "managers/file_manager.hpp"
#include "managers/config_manager.hpp"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include <stdio.h>
#include <string>

#define printf eshell::print

namespace eshell {

void FileCommands::register_all() {
    auto& reg = CommandRegistry::instance();
    reg.register_command("ls", "List files in directory", cmd_ls);
    reg.register_command("cat", "Display contents of a file", cmd_cat);
    reg.register_command("touch", "Create an empty file or update timestamp", cmd_touch);
    reg.register_command("write", "Write text to a file (overwrite)", cmd_write);
    reg.register_command("append", "Append text to a file", cmd_append);
    reg.register_command("rm", "Delete a file", cmd_rm);
    reg.register_command("format", "Format and wipe flash storage partition", cmd_format);
    reg.register_command("fsinfo", "Display flash file system information", cmd_fsinfo);
    reg.register_command("df", "Display flash disk usage (alias for fsinfo)", cmd_fsinfo);
}

int FileCommands::cmd_ls(int argc, char** argv) {
    const char* path = (argc > 1) ? argv[1] : ESH_FS_MOUNT_POINT;
    return FileManager::list_files(path) ? 0 : -1;
}

int FileCommands::cmd_cat(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: cat <filename>\r\n");
        return -1;
    }
    return FileManager::read_file(argv[1]) ? 0 : -1;
}

int FileCommands::cmd_touch(int argc, char** argv) {
    if (ConfigManager::is_locked()) {
        printf("\033[1;31m[LOCKED]\033[0m Storage is write-protected to prevent accidental modification.\r\n");
        printf("Type '\033[1;33munlock <password>\033[0m' to enable file editing.\r\n");
        return -1;
    }
    if (argc < 2) {
        printf("Usage: touch <filename>\r\n");
        return -1;
    }
    std::string full_path = argv[1];
    if (full_path.find(ESH_FS_MOUNT_POINT) != 0) {
        if (full_path[0] == '/') {
            full_path = std::string(ESH_FS_MOUNT_POINT) + full_path;
        } else {
            full_path = std::string(ESH_FS_MOUNT_POINT) + "/" + full_path;
        }
    }
    FILE* f = fopen(full_path.c_str(), "a");
    if (!f) {
        printf("Error: Cannot touch file '%s'\r\n", full_path.c_str());
        return -1;
    }
    fclose(f);
    printf("Touched '%s'\r\n", full_path.c_str());
    return 0;
}

int FileCommands::cmd_write(int argc, char** argv) {
    if (ConfigManager::is_locked()) {
        printf("\033[1;31m[LOCKED]\033[0m Storage is write-protected to prevent accidental modification.\r\n");
        printf("Type '\033[1;33munlock <password>\033[0m' to enable file editing.\r\n");
        return -1;
    }
    if (argc < 3) {
        printf("Usage: write <filename> \"<text>\"\r\n");
        return -1;
    }

    std::string content;
    for (int i = 2; i < argc; ++i) {
        content += argv[i];
        if (i + 1 < argc) content += " ";
    }
    return FileManager::write_file(argv[1], content.c_str(), false) ? 0 : -1;
}

int FileCommands::cmd_append(int argc, char** argv) {
    if (ConfigManager::is_locked()) {
        printf("\033[1;31m[LOCKED]\033[0m Storage is write-protected to prevent accidental modification.\r\n");
        printf("Type '\033[1;33munlock <password>\033[0m' to enable file editing.\r\n");
        return -1;
    }
    if (argc < 3) {
        printf("Usage: append <filename> \"<text>\"\r\n");
        return -1;
    }

    std::string content;
    for (int i = 2; i < argc; ++i) {
        content += argv[i];
        if (i + 1 < argc) content += " ";
    }
    return FileManager::write_file(argv[1], content.c_str(), true) ? 0 : -1;
}

int FileCommands::cmd_rm(int argc, char** argv) {
    if (ConfigManager::is_locked()) {
        printf("\033[1;31m[LOCKED]\033[0m Storage is write-protected to prevent accidental modification.\r\n");
        printf("Type '\033[1;33munlock <password>\033[0m' to enable file deletion.\r\n");
        return -1;
    }
    if (argc < 2) {
        printf("Usage: rm <filename>\r\n");
        return -1;
    }
    return FileManager::delete_file(argv[1]) ? 0 : -1;
}

int FileCommands::cmd_format(int argc, char** argv) {
    if (ConfigManager::is_locked()) {
        printf("\033[1;31m[LOCKED]\033[0m Storage is write-protected to prevent accidental wipe.\r\n");
        printf("Type '\033[1;33munlock <password>\033[0m' to enable format.\r\n");
        return -1;
    }
    return FileManager::format() ? 0 : -1;
}

int FileCommands::cmd_fsinfo(int argc, char** argv) {
    FileManager::print_fs_info();
    return 0;
}

} // namespace eshell
