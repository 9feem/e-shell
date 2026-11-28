#pragma once

#include <stdint.h>
#include <string>

namespace eshell {

class NetworkManager {
public:
    static bool init();
    static bool scan();
    static bool connect(const char* ssid, const char* password);
    static bool disconnect();
    static bool clear_credentials();
    static void print_status();
    static bool is_connected();

private:
    static bool initialized_;
    static bool connected_;
    static void event_handler(void* arg, const char* event_base, int32_t event_id, void* event_data);
};

} // namespace eshell
