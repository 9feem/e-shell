#include "system_cmds.hpp"
#include "registry.hpp"
#include "managers/system_manager.hpp"
#include "managers/memory_manager.hpp"
#include "managers/task_manager.hpp"
#include "managers/config_manager.hpp"
#include "managers/time_manager.hpp"
#include "managers/script_engine.hpp"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define printf eshell::print

extern "C" uint8_t temprature_sens_read(void);

namespace eshell {

static bool parse_int_strict(const char* str, int& out_val) {
    if (!str || *str == '\0') return false;
    char* endptr = nullptr;
    long val = strtol(str, &endptr, 10);
    if (*endptr != '\0') return false;
    out_val = (int)val;
    return true;
}

static int s_pwm_pins[8] = {-1, -1, -1, -1, -1, -1, -1, -1};

static int find_pwm_channel(int pin) {
    for (int i = 0; i < 8; ++i) {
        if (s_pwm_pins[i] == pin) return i;
    }
    return -1;
}

static int alloc_pwm_channel(int pin) {
    int existing = find_pwm_channel(pin);
    if (existing >= 0) return existing;
    for (int i = 0; i < 8; ++i) {
        if (s_pwm_pins[i] == -1) {
            s_pwm_pins[i] = pin;
            return i;
        }
    }
    return -1;
}

static int release_pwm_if_active(int pin, gpio_num_t gpio_pin) {
    int ch_idx = find_pwm_channel(pin);
    if (ch_idx >= 0) {
        ledc_stop(LEDC_LOW_SPEED_MODE, (ledc_channel_t)ch_idx, 0);
        gpio_reset_pin(gpio_pin);
        s_pwm_pins[ch_idx] = -1;
    }
    return ch_idx;
}

static bool validate_gpio_pin(int pin, bool require_output) {
    if (pin < 0 || pin > 39) {
        printf("\033[1;31mError: Invalid GPIO pin %d (ESP32 supports 0-39)\033[0m\r\n", pin);
        return false;
    }
    if (pin >= 6 && pin <= 11) {
        printf("\033[1;31mError: GPIO %d is reserved for internal SPI Flash memory.\033[0m\r\n", pin);
        return false;
    }
    bool is_input_only = (pin == 34 || pin == 35 || pin == 36 || pin == 39);
    if (require_output && is_input_only) {
        printf("\033[1;31mError: GPIO %d is an input-only pin on ESP32 (no output driver).\033[0m\r\n", pin);
        return false;
    }
    return true;
}

void SystemCommands::register_all() {
    auto& reg = CommandRegistry::instance();
    reg.register_command("uptime", "Display system uptime", cmd_uptime);
    reg.register_command("memory", "Display memory information", cmd_memory);
    reg.register_command("free", "Display memory information (alias for memory)", cmd_memory);
    reg.register_command("system", "Display device information", cmd_system);
    reg.register_command("tasks", "Display FreeRTOS task information", cmd_tasks);
    reg.register_command("ps", "Display FreeRTOS task information (alias for tasks)", cmd_tasks);
    reg.register_command("reboot", "Restart the ESP32", cmd_reboot);
    reg.register_command("reset", "Restart the ESP32 (alias for reboot)", cmd_reboot);
    reg.register_command("gpio", "Control GPIO pins (write/read/toggle/pwm)", cmd_gpio);
    reg.register_command("adc", "Read analog voltage on pin (adc <pin>)", cmd_adc);
    reg.register_command("temp", "Read internal ESP32 junction temperature", cmd_temp);
    reg.register_command("i2c", "Scan and inspect I2C bus (i2c scan [sda] [scl])", cmd_i2c);
    reg.register_command("config", "Manage persistent settings (set/get/list/delete)", cmd_config);
    reg.register_command("time", "Display real-time clock & NTP time", cmd_time);
    reg.register_command("exec", "Execute script file line by line", cmd_exec);
    reg.register_command("run", "Execute script file line by line (alias for exec)", cmd_exec);
    reg.register_command("lock", "Enable system write-protection (lock [status])", cmd_lock);
    reg.register_command("unlock", "Disable system write-protection (unlock <password>)", cmd_unlock);
    reg.register_command("passwd", "Change system & web password (passwd <new_pass>)", cmd_passwd);
}

int SystemCommands::cmd_uptime(int argc, char** argv) {
    printf("Uptime: %s\r\n", SystemManager::get_uptime_string().c_str());
    return 0;
}

int SystemCommands::cmd_memory(int argc, char** argv) {
    MemoryManager::print_memory_statistics();
    return 0;
}

int SystemCommands::cmd_system(int argc, char** argv) {
    SystemManager::print_system_info();
    return 0;
}

int SystemCommands::cmd_tasks(int argc, char** argv) {
    TaskManager::print_tasks_table();
    return 0;
}

int SystemCommands::cmd_reboot(int argc, char** argv) {
    SystemManager::reboot();
    return 0;
}

int SystemCommands::cmd_gpio(int argc, char** argv) {
    if (argc < 3) {
        printf("Usage:\r\n");
        printf("  gpio write <pin> <0|1>         - Set pin output level\r\n");
        printf("  gpio read <pin>                - Read pin input level\r\n");
        printf("  gpio toggle <pin>              - Toggle pin output level\r\n");
        printf("  gpio pwm <pin> <0-255|stop>    - Configure 5kHz PWM or stop\r\n");
        printf("Example (Onboard LED): gpio write 2 1\r\n");
        return -1;
    }

    const char* action = argv[1];
    int pin = 0;
    if (!parse_int_strict(argv[2], pin)) {
        printf("\033[1;31mError: Invalid GPIO pin '%s' (must be a number 0-39)\033[0m\r\n", argv[2]);
        return -1;
    }

    bool needs_output = (strcmp(action, "write") == 0 || strcmp(action, "toggle") == 0 || strcmp(action, "pwm") == 0);
    if (!validate_gpio_pin(pin, needs_output)) {
        return -1;
    }

    gpio_num_t gpio_pin = (gpio_num_t)pin;

    if (strcmp(action, "write") == 0) {
        if (argc < 4) {
            printf("Error: Missing level (0 or 1)\r\n");
            return -1;
        }
        int val = atoi(argv[3]);
        release_pwm_if_active(pin, gpio_pin);
        gpio_reset_pin(gpio_pin);
        esp_err_t err = gpio_set_direction(gpio_pin, GPIO_MODE_OUTPUT);
        if (err != ESP_OK) {
            printf("Error: Failed to set GPIO %d direction (%s)\r\n", pin, esp_err_to_name(err));
            return -1;
        }
        err = gpio_set_level(gpio_pin, val ? 1 : 0);
        if (err != ESP_OK) {
            printf("Error: Failed to set GPIO %d level (%s)\r\n", pin, esp_err_to_name(err));
            return -1;
        }
        printf("GPIO %d output set to %d\r\n", pin, val ? 1 : 0);
        return 0;
    } else if (strcmp(action, "read") == 0) {
        release_pwm_if_active(pin, gpio_pin);
        gpio_reset_pin(gpio_pin);
        gpio_set_direction(gpio_pin, GPIO_MODE_INPUT);
        int lvl = gpio_get_level(gpio_pin);
        printf("GPIO %d input level: %d\r\n", pin, lvl);
        return 0;
    } else if (strcmp(action, "toggle") == 0) {
        release_pwm_if_active(pin, gpio_pin);
        gpio_reset_pin(gpio_pin);
        gpio_set_direction(gpio_pin, GPIO_MODE_INPUT_OUTPUT);
        int cur = gpio_get_level(gpio_pin);
        int next = cur ? 0 : 1;
        gpio_set_level(gpio_pin, next);
        printf("GPIO %d toggled to %d\r\n", pin, next);
        return 0;
    } else if (strcmp(action, "pwm") == 0) {
        if (argc < 4) {
            printf("Usage: gpio pwm <pin> <duty 0-255|stop>\r\n");
            return -1;
        }
        if (strcmp(argv[3], "stop") == 0) {
            int ch_idx = release_pwm_if_active(pin, gpio_pin);
            if (ch_idx < 0) {
                printf("GPIO %d PWM is not active.\r\n", pin);
                return 0;
            }
            printf("GPIO %d PWM stopped (Channel %d released).\r\n", pin, ch_idx);
            return 0;
        }
        int ch_idx = alloc_pwm_channel(pin);
        if (ch_idx < 0) {
            printf("\033[1;31mError: All 8 PWM channels are in use. Stop an active channel first.\033[0m\r\n");
            return -1;
        }
        ledc_channel_t ch = (ledc_channel_t)ch_idx;
        int duty = atoi(argv[3]);
        if (duty < 0) duty = 0;
        if (duty > 255) duty = 255;

        ledc_timer_config_t ledc_timer;
        memset(&ledc_timer, 0, sizeof(ledc_timer));
        ledc_timer.speed_mode       = LEDC_LOW_SPEED_MODE;
        ledc_timer.duty_resolution  = LEDC_TIMER_8_BIT;
        ledc_timer.timer_num        = LEDC_TIMER_0;
        ledc_timer.freq_hz          = 5000;
        ledc_timer.clk_cfg          = LEDC_AUTO_CLK;
        ledc_timer_config(&ledc_timer);

        ledc_channel_config_t ledc_channel;
        memset(&ledc_channel, 0, sizeof(ledc_channel));
        ledc_channel.gpio_num       = pin;
        ledc_channel.speed_mode     = LEDC_LOW_SPEED_MODE;
        ledc_channel.channel        = ch;
        ledc_channel.timer_sel      = LEDC_TIMER_0;
        ledc_channel.duty           = (uint32_t)duty;
        ledc_channel.hpoint         = 0;
        ledc_channel_config(&ledc_channel);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, ch, duty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, ch);

        printf("GPIO %d PWM configured: duty %d/255 (%.1f%% at 5kHz)\r\n", pin, duty, (duty * 100.0f) / 255.0f);
        return 0;
    }

    printf("\033[1;31mUnknown action: %s\033[0m\r\n", action);
    return -1;
}

int SystemCommands::cmd_temp(int argc, char** argv) {
    uint8_t raw = temprature_sens_read();
    float celsius = (raw - 32) / 1.8f;
    printf("\r\n\033[1;36mESP32 Internal Temperature:\033[0m\r\n");
    printf("  Celsius    : %.1f C\r\n", celsius);
    printf("  Fahrenheit : %d F (Raw: %u)\r\n\r\n", raw, raw);
    return 0;
}

int SystemCommands::cmd_adc(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: adc <pin>\r\n");
        printf("  Common ADC pins: 32, 33, 34, 35, 36, 39\r\n");
        return -1;
    }
    int pin = 0;
    if (!parse_int_strict(argv[1], pin)) {
        printf("\033[1;31mError: Invalid ADC pin '%s' (must be a GPIO number)\033[0m\r\n", argv[1]);
        return -1;
    }
    adc_unit_t unit;
    adc_channel_t channel;
    esp_err_t err = adc_oneshot_io_to_channel((int)pin, &unit, &channel);
    if (err != ESP_OK) {
        printf("Error: GPIO %d is not a valid ADC pin.\r\n", pin);
        return -1;
    }

    adc_oneshot_unit_handle_t handle = NULL;
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = unit,
        .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    err = adc_oneshot_new_unit(&init_config, &handle);
    if (err != ESP_OK) {
        printf("ADC unit init error: %s\r\n", esp_err_to_name(err));
        return -1;
    }

    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    adc_oneshot_config_channel(handle, channel, &config);

    int raw_val = 0;
    err = adc_oneshot_read(handle, channel, &raw_val);
    adc_oneshot_del_unit(handle);

    if (err != ESP_OK) {
        if (unit == ADC_UNIT_2 && (err == ESP_ERR_TIMEOUT || err == ESP_ERR_INVALID_STATE)) {
            printf("\033[1;31mError: ADC2 (GPIO %d) is unavailable while Wi-Fi is active.\033[0m\r\n", pin);
            printf("Use ADC1 pins instead: 32, 33, 34, 35, 36, 39.\r\n");
        } else {
            printf("ADC read error: %s\r\n", esp_err_to_name(err));
        }
        return -1;
    }

    int mv = 0;
    bool calibrated = false;
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    adc_cali_handle_t cali_handle = NULL;
    adc_cali_line_fitting_config_t cali_config = {};
    cali_config.unit_id = unit;
    cali_config.atten = ADC_ATTEN_DB_12;
    cali_config.bitwidth = ADC_BITWIDTH_12;
    cali_config.default_vref = 1100;
    if (adc_cali_create_scheme_line_fitting(&cali_config, &cali_handle) == ESP_OK) {
        if (adc_cali_raw_to_voltage(cali_handle, raw_val, &mv) == ESP_OK) {
            calibrated = true;
        }
        adc_cali_delete_scheme_line_fitting(cali_handle);
    }
#endif
    if (!calibrated) {
        mv = (raw_val * 3100) / 4095;
    }

    printf("ADC Reading (GPIO %d):\r\n", pin);
    printf("  Raw (12-bit) : %d / 4095\r\n", raw_val);
    printf("  Voltage      : ~%d mV (%.2f V)%s\r\n", mv, (float)mv / 1000.0f, calibrated ? " [Calibrated]" : "");
    return 0;
}

int SystemCommands::cmd_i2c(int argc, char** argv) {
    int def_sda = ConfigManager::get_int("i2c_sda", ESH_DEFAULT_I2C_SDA);
    int def_scl = ConfigManager::get_int("i2c_scl", ESH_DEFAULT_I2C_SCL);

    if (argc < 2 || strcmp(argv[1], "scan") != 0) {
        printf("Usage:\r\n");
        printf("  i2c scan [sda] [scl]  - Scan I2C bus (default SDA=%d, SCL=%d)\r\n", def_sda, def_scl);
        return -1;
    }

    int sda = def_sda;
    int scl = def_scl;
    if (argc >= 3 && !parse_int_strict(argv[2], sda)) {
        printf("\033[1;31mError: Invalid SDA pin '%s'\033[0m\r\n", argv[2]);
        return -1;
    }
    if (argc >= 4 && !parse_int_strict(argv[3], scl)) {
        printf("\033[1;31mError: Invalid SCL pin '%s'\033[0m\r\n", argv[3]);
        return -1;
    }
    if (!validate_gpio_pin(sda, true) || !validate_gpio_pin(scl, true)) {
        return -1;
    }
    if (sda == scl) {
        printf("\033[1;31mError: SDA and SCL cannot be the same GPIO pin (%d).\033[0m\r\n", sda);
        return -1;
    }

    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = (gpio_num_t)sda;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_io_num = (gpio_num_t)scl;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = 100000;

    esp_err_t err = i2c_param_config(I2C_NUM_0, &conf);
    if (err != ESP_OK) {
        printf("I2C config error: %s\r\n", esp_err_to_name(err));
        return -1;
    }

    bool driver_was_installed_by_us = false;
    err = i2c_driver_install(I2C_NUM_0, conf.mode, 0, 0, 0);
    if (err == ESP_OK) {
        driver_was_installed_by_us = true;
    } else if (err != ESP_ERR_INVALID_STATE) {
        printf("I2C install error: %s\r\n", esp_err_to_name(err));
        return -1;
    }

    printf("\r\n\033[1;36mScanning I2C Bus (SDA=GPIO%d, SCL=GPIO%d)...\033[0m\r\n", sda, scl);
    printf("     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f\r\n");

    int found_addrs[16];
    int devices_found = 0;
    for (int i = 0; i < 128; i += 16) {
        printf("%02x: ", i);
        for (int j = 0; j < 16; ++j) {
            int addr = i + j;
            if (addr < 3 || addr > 0x77) {
                printf("   ");
                continue;
            }

            i2c_cmd_handle_t cmd = i2c_cmd_link_create();
            i2c_master_start(cmd);
            i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
            i2c_master_stop(cmd);
            esp_err_t ret = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(15));
            i2c_cmd_link_delete(cmd);

            if (ret == ESP_OK) {
                printf("\033[1;32m%02x \033[0m", addr);
                if (devices_found < 16) {
                    found_addrs[devices_found] = addr;
                }
                devices_found++;
            } else {
                printf("-- ");
            }
        }
        printf("\r\n");
    }

    printf("\r\nTotal %d I2C device(s) found.\r\n", devices_found);

    if (devices_found > 0) {
        printf("Detected signatures:\r\n");
        int count = (devices_found > 16) ? 16 : devices_found;
        for (int k = 0; k < count; ++k) {
            int addr = found_addrs[k];
            const char* desc = "Unknown Device";
            if (addr == 0x3C || addr == 0x3D) desc = "OLED Display (SSD1306/SH1106)";
            else if (addr == 0x68) desc = "MPU6050 Gyro/Accel or DS3231 RTC";
            else if (addr == 0x76 || addr == 0x77) desc = "BMP280 / BME280 (Temp/Pressure/Humidity)";
            else if (addr == 0x27 || addr == 0x3F) desc = "PCF8574 (I2C LCD 1602/2004)";
            else if (addr == 0x48) desc = "ADS1115 (16-bit ADC)";
            else if (addr == 0x57) desc = "AT24C32 EEPROM";
            printf("  - 0x%02X : \033[1;33m%s\033[0m\r\n", addr, desc);
        }
    }
    printf("\r\n");

    if (driver_was_installed_by_us) {
        i2c_driver_delete(I2C_NUM_0);
    }
    return 0;
}

int SystemCommands::cmd_config(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage:\r\n");
        printf("  config set <key> <value>  - Store configuration setting\r\n");
        printf("  config get <key>          - Retrieve configuration setting\r\n");
        printf("  config list               - List all stored configuration keys\r\n");
        printf("  config delete <key>       - Delete configuration key\r\n");
        return -1;
    }
    const char* sub = argv[1];
    if (strcmp(sub, "set") == 0) {
        if (ConfigManager::is_locked()) {
            printf("\033[1;31m[LOCKED]\033[0m Configuration is write-protected to prevent accidental modification.\r\n");
            printf("Type '\033[1;33munlock <password>\033[0m' to enable editing.\r\n");
            return -1;
        }
        if (argc < 4) {
            printf("Usage: config set <key> <value>\r\n");
            return -1;
        }
        if (ConfigManager::set(argv[2], argv[3])) {
            printf("Config '%s' set successfully.\r\n", argv[2]);
            return 0;
        }
        return -1;
    } else if (strcmp(sub, "get") == 0) {
        if (argc < 3) {
            printf("Usage: config get <key>\r\n");
            return -1;
        }
        bool is_sensitive = (strstr(argv[2], "pass") != nullptr ||
                             strstr(argv[2], "secret") != nullptr ||
                             strstr(argv[2], "token") != nullptr);
        if (is_sensitive && ConfigManager::is_locked()) {
            printf("\033[1;31m[LOCKED]\033[0m Sensitive configuration key '%s' is protected.\r\n", argv[2]);
            printf("Type '\033[1;33munlock <password>\033[0m' to view sensitive values.\r\n");
            return -1;
        }
        std::string val;
        if (ConfigManager::get(argv[2], val)) {
            printf("%s = %s\r\n", argv[2], val.c_str());
            return 0;
        }
        printf("Key '%s' not found.\r\n", argv[2]);
        return -1;
    } else if (strcmp(sub, "list") == 0) {
        ConfigManager::list_all();
        return 0;
    } else if (strcmp(sub, "delete") == 0 || strcmp(sub, "del") == 0) {
        if (ConfigManager::is_locked()) {
            printf("\033[1;31m[LOCKED]\033[0m Configuration is write-protected to prevent accidental modification.\r\n");
            printf("Type '\033[1;33munlock <password>\033[0m' to enable editing.\r\n");
            return -1;
        }
        if (argc < 3) {
            printf("Usage: config del <key>\r\n");
            return -1;
        }
        if (ConfigManager::remove(argv[2])) {
            printf("Config '%s' deleted successfully.\r\n", argv[2]);
            return 0;
        }
        return -1;
    }
    printf("Unknown config subcommand: %s\r\n", sub);
    return -1;
}

int SystemCommands::cmd_time(int argc, char** argv) {
    TimeManager::print_time();
    return 0;
}

int SystemCommands::cmd_exec(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: exec <script_file>\r\n");
        return -1;
    }
    return ScriptEngine::execute_script(argv[1]) ? 0 : -1;
}

int SystemCommands::cmd_lock(int argc, char** argv) {
    if (argc > 1 && strcmp(argv[1], "status") == 0) {
        printf("System write-protection status: %s\r\n", 
               ConfigManager::is_locked() ? "\033[1;33mLOCKED\033[0m" : "\033[1;32mUNLOCKED\033[0m");
        return 0;
    }
    ConfigManager::set_locked(true);
    printf("\033[1;33m[LOCKED]\033[0m System write-protection enabled. Configuration and storage are protected.\r\n");
    return 0;
}

int SystemCommands::cmd_unlock(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: unlock <password>\r\n");
        return -1;
    }
    if (ConfigManager::verify_password(argv[1])) {
        ConfigManager::set_locked(false);
        printf("\033[1;32m[UNLOCKED]\033[0m System write-protection disabled. You can now modify configuration and files.\r\n");
        return 0;
    } else {
        printf("\033[1;31m[ERROR]\033[0m Incorrect password. Access denied.\r\n");
        return -1;
    }
}

int SystemCommands::cmd_passwd(int argc, char** argv) {
    if (ConfigManager::is_locked()) {
        printf("\033[1;31m[LOCKED]\033[0m System write-protection enabled.\r\n");
        printf("Type '\033[1;33munlock <password>\033[0m' first to change system password.\r\n");
        return -1;
    }
    if (argc < 2) {
        printf("Usage: passwd <new_password>\r\n");
        return -1;
    }
    if (strlen(argv[1]) < 3) {
        printf("\033[1;31mError: Password must be at least 3 characters.\033[0m\r\n");
        return -1;
    }
    if (ConfigManager::set("web_pass", argv[1])) {
        printf("\033[1;32m[SUCCESS]\033[0m System and Web Console password updated successfully.\r\n");
        return 0;
    }
    printf("\033[1;31mError: Failed to save password to NVS.\033[0m\r\n");
    return -1;
}

} // namespace eshell
