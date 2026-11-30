#pragma once

#include <stddef.h>
#include <string>

namespace eshell {

class FileManager {
public:
    static bool init();
    static bool is_mounted();
    static void print_fs_info();
    static bool list_files(const char* dir_path = "/fs");
    static bool read_file(const char* filename);
    static bool write_file(const char* filename, const char* content, bool append = false);
    static bool delete_file(const char* filename);
    static bool format();

    static std::string resolve_path(const char* filename);

private:
    static bool mounted_;
};

} // namespace eshell
