#pragma once

#include <string>

namespace eshell {

class TimeManager {
public:
    static void init_sntp();
    static bool is_synced();
    static std::string get_datetime_string();
    static void print_time();
};

} // namespace eshell
