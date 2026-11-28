#include "network_cmds.hpp"
#include "registry.hpp"
#include "managers/network_manager.hpp"
#include "core/output.hpp"
#include <stdio.h>
#include <string.h>

#define printf eshell::print

namespace eshell {

void NetworkCommands::register_all() {
    auto& reg = CommandRegistry::instance();
    reg.register_command("wifi", "Manage Wi-Fi (scan/connect/status/disconnect/clear)", cmd_wifi);
}

int NetworkCommands::cmd_wifi(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage:\r\n");
        printf("  wifi scan                       - Scan nearby Wi-Fi networks\r\n");
        printf("  wifi connect <ssid> [password]  - Connect to a Wi-Fi network\r\n");
        printf("  wifi status                     - Display current Wi-Fi status\r\n");
        printf("  wifi disconnect                 - Disconnect from Wi-Fi\r\n");
        printf("  wifi clear                      - Clear saved Wi-Fi credentials\r\n");
        return -1;
    }

    const char* subcmd = argv[1];

    if (strcmp(subcmd, "scan") == 0) {
        return NetworkManager::scan() ? 0 : -1;
    } else if (strcmp(subcmd, "status") == 0) {
        NetworkManager::print_status();
        return 0;
    } else if (strcmp(subcmd, "disconnect") == 0) {
        return NetworkManager::disconnect() ? 0 : -1;
    } else if (strcmp(subcmd, "clear") == 0) {
        return NetworkManager::clear_credentials() ? 0 : -1;
    } else if (strcmp(subcmd, "connect") == 0) {
        if (argc < 3) {
            printf("Error: Missing SSID\r\nUsage: wifi connect <ssid> [password]\r\n");
            return -1;
        }
        const char* ssid = argv[2];
        const char* pass = (argc >= 4) ? argv[3] : "";
        return NetworkManager::connect(ssid, pass) ? 0 : -1;
    }

    printf("\033[1;31mUnknown Wi-Fi subcommand: %s\033[0m\r\n", subcmd);
    return -1;
}

} // namespace eshell
