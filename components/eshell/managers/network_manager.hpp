#pragma once

#include <stdint.h>
#include <string>

namespace eshell {

class NetworkManager {
public:
    static bool init();
    static bool scan();
    static bool connect(const char* ssid, const char* password);
    static bool start_ap(const char* ssid = "EShell-AP", const char* password = "");
    static bool stop_ap();
    static bool disconnect();
    static bool clear_credentials();
    static void print_status();
    static bool is_connected();
    static bool is_ap_active();

private:
    static bool initialized_;
    static bool connected_;
    static bool ap_active_;
    static bool manual_disconnect_;
    static int sta_retry_count_;
    static void* sta_netif_;
    static void* ap_netif_;
    static void event_handler(void* arg, const char* event_base, int32_t event_id, void* event_data);
};

} // namespace eshell
