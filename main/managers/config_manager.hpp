#pragma once

#include <string>

namespace eshell {

class ConfigManager {
public:
    static bool init();
    static bool set(const char* key, const char* value);
    static bool get(const char* key, std::string& value);
    static std::string get_string(const char* key, const char* default_val = "");
    static int get_int(const char* key, int default_val = 0);
    static bool remove(const char* key);
    static void list_all();

    static bool is_locked();
    static void set_locked(bool locked);
    static bool verify_password(const char* password);

private:
    static const char* NAMESPACE;
};

} // namespace eshell
