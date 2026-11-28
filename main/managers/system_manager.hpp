#pragma once

#include <stdint.h>
#include <string>

namespace eshell {

class SystemManager {
public:
    static uint64_t get_uptime_seconds();
    static std::string get_uptime_string();
    static void print_system_info();
    static void reboot();
};

} // namespace eshell
