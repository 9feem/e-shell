#include "time_manager.hpp"
#include "esp_sntp.h"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include "managers/config_manager.hpp"
#include <stdio.h>
#include <time.h>
#include <sys/time.h>

#define printf eshell::print

namespace eshell {

static bool s_sntp_initialized = false;
static std::string s_ntp1;
static std::string s_ntp2;

void TimeManager::init_sntp() {
    if (s_sntp_initialized) return;

    std::string tz_str = ConfigManager::get_string("tz", ESH_DEFAULT_TZ);
    setenv("TZ", tz_str.c_str(), 1);
    tzset();

    s_ntp1 = ConfigManager::get_string("ntp1", ESH_DEFAULT_NTP_SERVER);
    s_ntp2 = ConfigManager::get_string("ntp2", ESH_DEFAULT_NTP_BACKUP);

    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, s_ntp1.c_str());
    esp_sntp_setservername(1, s_ntp2.c_str());
    esp_sntp_init();

    s_sntp_initialized = true;
}

bool TimeManager::is_synced() {
    time_t now = 0;
    time(&now);
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);
    // If year is greater than 2020, SNTP has synchronized
    return timeinfo.tm_year > (2020 - 1900);
}

std::string TimeManager::get_datetime_string() {
    time_t now = 0;
    time(&now);
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);

    char buf[64];
    if (is_synced()) {
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S (GMT+7)", &timeinfo);
    } else {
        snprintf(buf, sizeof(buf), "Not synchronized (Uptime mode)");
    }
    return std::string(buf);
}

void TimeManager::print_time() {
    printf("Current System Time: %s\r\n", get_datetime_string().c_str());
    if (!is_synced()) {
        printf("\033[1;33mTip: Connect to Wi-Fi to synchronize real-time clock via NTP.\033[0m\r\n");
    }
    fflush(stdout);
}

} // namespace eshell
