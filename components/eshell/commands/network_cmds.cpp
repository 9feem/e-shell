#include "network_cmds.hpp"
#include "registry.hpp"
#include "managers/network_manager.hpp"
#include "managers/config_manager.hpp"
#include "core/output.hpp"
#include "ping/ping_sock.h"
#include "lwip/inet.h"
#include "lwip/netdb.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <stdio.h>
#include <string.h>

#define printf eshell::print

namespace eshell {

struct PingStats {
    SemaphoreHandle_t done_sem;
    uint32_t transmitted;
    uint32_t received;
    uint32_t total_time_ms;
};

static void ping_on_success(esp_ping_handle_t hdl, void *args) {
    uint8_t ttl;
    uint16_t seqno;
    uint32_t elapsed_time, recv_len;
    ip_addr_t target_addr;
    esp_ping_get_profile(hdl, ESP_PING_PROF_SEQNO, &seqno, sizeof(seqno));
    esp_ping_get_profile(hdl, ESP_PING_PROF_TTL, &ttl, sizeof(ttl));
    esp_ping_get_profile(hdl, ESP_PING_PROF_TIMEGAP, &elapsed_time, sizeof(elapsed_time));
    esp_ping_get_profile(hdl, ESP_PING_PROF_SIZE, &recv_len, sizeof(recv_len));
    esp_ping_get_profile(hdl, ESP_PING_PROF_IPADDR, &target_addr, sizeof(target_addr));
    printf("%lu bytes from %s: icmp_seq=%u ttl=%u time=%lu ms\r\n", 
           (unsigned long)recv_len, inet_ntoa(target_addr.u_addr.ip4), seqno, ttl, (unsigned long)elapsed_time);
}

static void ping_on_timeout(esp_ping_handle_t hdl, void *args) {
    uint16_t seqno;
    esp_ping_get_profile(hdl, ESP_PING_PROF_SEQNO, &seqno, sizeof(seqno));
    printf("Request timeout for icmp_seq %u\r\n", seqno);
}

static void ping_on_end(esp_ping_handle_t hdl, void *args) {
    PingStats *stats = (PingStats*)args;
    esp_ping_get_profile(hdl, ESP_PING_PROF_REQUEST, &stats->transmitted, sizeof(stats->transmitted));
    esp_ping_get_profile(hdl, ESP_PING_PROF_REPLY, &stats->received, sizeof(stats->received));
    esp_ping_get_profile(hdl, ESP_PING_PROF_DURATION, &stats->total_time_ms, sizeof(stats->total_time_ms));
    if (stats->done_sem) {
        xSemaphoreGive(stats->done_sem);
    }
}

void NetworkCommands::register_all() {
    auto& reg = CommandRegistry::instance();
    reg.register_command("wifi", "Manage Wi-Fi (scan/connect/status/ap/disconnect/clear)", cmd_wifi);
    reg.register_command("ping", "Ping an IP host or domain (ping <host> [count])", cmd_ping);
    reg.register_command("ifconfig", "Display network interface status & IP", cmd_ifconfig);
    reg.register_command("ip", "Display network interface status & IP (alias)", cmd_ifconfig);
}

int NetworkCommands::cmd_ifconfig(int argc, char** argv) {
    (void)argc; (void)argv;
    NetworkManager::print_status();
    return 0;
}

int NetworkCommands::cmd_ping(int argc, char** argv) {
    if (!NetworkManager::is_connected()) {
        printf("\033[1;31mError: Wi-Fi is not connected.\033[0m\r\nType 'wifi connect <ssid> <password>' first.\r\n");
        return -1;
    }

    if (argc < 2) {
        printf("Usage: ping <host> [count]\r\n");
        return -1;
    }
    const char* host = argv[1];
    int count = (argc >= 3) ? atoi(argv[2]) : 4;
    if (count <= 0) count = 4;
    if (count > 20) count = 20;

    ip_addr_t target_addr;
    memset(&target_addr, 0, sizeof(target_addr));

    struct addrinfo hint;
    memset(&hint, 0, sizeof(hint));
    hint.ai_family = AF_INET;
    struct addrinfo *res = NULL;
    int err = getaddrinfo(host, NULL, &hint, &res);
    if (err != 0 || res == NULL) {
        printf("ping: cannot resolve %s: Unknown host\r\n", host);
        return -1;
    }
    struct sockaddr_in *saddr = (struct sockaddr_in *)res->ai_addr;
    inet_addr_to_ip4addr(ip_2_ip4(&target_addr), &saddr->sin_addr);
    freeaddrinfo(res);

    printf("PING %s (%s) 56(84) bytes of data.\r\n", host, inet_ntoa(target_addr.u_addr.ip4));

    PingStats stats = {
        .done_sem = xSemaphoreCreateBinary(),
        .transmitted = 0,
        .received = 0,
        .total_time_ms = 0
    };

    esp_ping_config_t ping_config = ESP_PING_DEFAULT_CONFIG();
    ping_config.target_addr = target_addr;
    ping_config.count = (uint32_t)count;
    ping_config.interval_ms = 800;
    ping_config.timeout_ms = 1000;

    esp_ping_callbacks_t cbs = {
        .cb_args = &stats,
        .on_ping_success = ping_on_success,
        .on_ping_timeout = ping_on_timeout,
        .on_ping_end = ping_on_end
    };

    esp_ping_handle_t ping_handle = NULL;
    esp_ping_new_session(&ping_config, &cbs, &ping_handle);
    esp_ping_start(ping_handle);

    int wait_time = (count * 1000) + 2000;
    xSemaphoreTake(stats.done_sem, pdMS_TO_TICKS(wait_time));

    esp_ping_stop(ping_handle);
    esp_ping_delete_session(ping_handle);
    vSemaphoreDelete(stats.done_sem);

    uint32_t loss = (stats.transmitted > 0) ? 
        ((stats.transmitted - stats.received) * 100) / stats.transmitted : 100;

    printf("\r\n--- %s ping statistics ---\r\n", host);
    printf("%lu packets transmitted, %lu received, %lu%% packet loss, time %lu ms\r\n",
           (unsigned long)stats.transmitted, (unsigned long)stats.received, 
           (unsigned long)loss, (unsigned long)stats.total_time_ms);

    return 0;
}

int NetworkCommands::cmd_wifi(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage:\r\n");
        printf("  wifi scan                       - Scan nearby Wi-Fi networks\r\n");
        printf("  wifi connect <ssid> [password]  - Connect to a Wi-Fi network\r\n");
        printf("  wifi status                     - Display current Wi-Fi status\r\n");
        printf("  wifi disconnect                 - Disconnect from Wi-Fi\r\n");
        printf("  wifi clear                      - Clear saved Wi-Fi credentials\r\n");
        printf("  wifi ap [ssid] [password]       - Start SoftAP hotspot (default: EShell-AP)\r\n");
        printf("  wifi ap stop                    - Stop SoftAP hotspot\r\n");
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
    } else if (strcmp(subcmd, "ap") == 0) {
        if (ConfigManager::is_locked()) {
            printf("\033[1;31m[LOCKED]\033[0m Wi-Fi configuration is write-protected to prevent accidental modification.\r\n");
            printf("Type '\033[1;33munlock <password>\033[0m' to enable editing.\r\n");
            return -1;
        }
        if (argc >= 3 && strcmp(argv[2], "stop") == 0) {
            return NetworkManager::stop_ap() ? 0 : -1;
        }
        const char* ssid = (argc >= 3) ? argv[2] : "EShell-AP";
        const char* pass = (argc >= 4) ? argv[3] : "";
        return NetworkManager::start_ap(ssid, pass) ? 0 : -1;
    } else if (strcmp(subcmd, "clear") == 0) {
        if (ConfigManager::is_locked()) {
            printf("\033[1;31m[LOCKED]\033[0m Wi-Fi configuration is write-protected to prevent accidental modification.\r\n");
            printf("Type '\033[1;33munlock <password>\033[0m' to enable editing.\r\n");
            return -1;
        }
        return NetworkManager::clear_credentials() ? 0 : -1;
    } else if (strcmp(subcmd, "connect") == 0) {
        if (ConfigManager::is_locked()) {
            printf("\033[1;31m[LOCKED]\033[0m Wi-Fi configuration is write-protected to prevent accidental modification.\r\n");
            printf("Type '\033[1;33munlock <password>\033[0m' to enable editing.\r\n");
            return -1;
        }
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
