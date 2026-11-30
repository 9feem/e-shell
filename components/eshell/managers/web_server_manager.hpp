#pragma once

#include <cstdint>

namespace eshell {

class WebServerManager {
public:
    static bool start(uint16_t port = 80);
    static void stop();
    static bool is_running();

private:
    static void* server_handle_;
};

} // namespace eshell
