#include "shell.hpp"
#include "parser.hpp"
#include "registry.hpp"
#include "config_defaults.hpp"
#include "managers/config_manager.hpp"
#include "driver/uart.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#if __has_include("driver/uart_vfs.h")
#include "driver/uart_vfs.h"
#define HAS_UART_VFS 1
#endif

namespace eshell {

Shell::Shell() 
    : history_count_(0), history_head_(0), history_browse_idx_(-1),
      line_len_(0), esc_state_(0), last_was_cr_(false), task_handle_(nullptr), initialized_(false) {
    memset(line_buffer_, 0, sizeof(line_buffer_));
    memset(history_, 0, sizeof(history_));
}

Shell::~Shell() {
    if (task_handle_) {
        vTaskDelete(task_handle_);
    }
}

bool Shell::init(uint32_t baud_rate) {
    if (!uart_is_driver_installed(UART_NUM_0)) {
        uart_config_t uart_config = {};
        uart_config.baud_rate = (int)baud_rate;
        uart_config.data_bits = UART_DATA_8_BITS;
        uart_config.parity    = UART_PARITY_DISABLE;
        uart_config.stop_bits = UART_STOP_BITS_1;
        uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        uart_config.source_clk = UART_SCLK_DEFAULT;

        esp_err_t err = uart_param_config(UART_NUM_0, &uart_config);
        if (err != ESP_OK) return false;

        err = uart_driver_install(UART_NUM_0, 1024, 1024, 0, NULL, 0);
        if (err != ESP_OK) return false;

#if defined(HAS_UART_VFS)
        uart_vfs_dev_use_driver(UART_NUM_0);
#endif
    }

    initialized_ = true;
    return true;
}

void Shell::start(uint32_t stack_size, UBaseType_t priority) {
    xTaskCreate(task_entry, "eshell_task", stack_size, this, priority, &task_handle_);
}

void Shell::task_entry(void* param) {
    Shell* shell = static_cast<Shell*>(param);
    shell->run();
}

void Shell::print_banner() {
    write("\r\n");
    write("\033[1;36m==================================================\033[0m\r\n");
    char banner[128];
    snprintf(banner, sizeof(banner), "\033[1;32m  %s v%s (Core Platform)      \033[0m\r\n", ESH_SYSTEM_NAME, ESH_VERSION_STRING);
    write(banner);
    write("  Developer       : " ESH_AUTHOR "\r\n");
    write("  Target Platform : ESP32 DevKit V1\r\n");
    write("  Type '\033[1;33mhelp\033[0m' for a list of available commands.\r\n");
    write("\033[1;36m==================================================\033[0m\r\n\r\n");
}

void Shell::print_prompt() {
    bool locked = ConfigManager::is_locked();
    std::string custom = ConfigManager::get_string("prompt", "");
    if (!custom.empty()) {
        write(locked ? "\033[1;32m" : "\033[1;31m");
        write(custom.c_str());
        write("\033[0m");
        return;
    }
    if (locked) {
        write("\033[1;32mesh:/$ \033[0m");
    } else {
        write("\033[1;31mesh:/# \033[0m");
    }
}

void Shell::write(const char* str) {
    if (!str) return;
    uart_write_bytes(UART_NUM_0, str, strlen(str));
}

void Shell::printf(const char* fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    write(buf);
}

void Shell::run() {
    print_banner();
    print_prompt();

    uint8_t ch = 0;
    while (true) {
        int len = uart_read_bytes(UART_NUM_0, &ch, 1, pdMS_TO_TICKS(50));
        if (len <= 0) {
            continue;
        }

        // 1. ANSI Escape Sequence State Machine (Arrow keys: ESC [ A)
        if (ch == 0x1B) { // ESC
            esc_state_ = 1;
            continue;
        }
        if (esc_state_ == 1) {
            if (ch == '[') {
                esc_state_ = 2;
                continue;
            }
            esc_state_ = 0;
        }
        if (esc_state_ == 2) {
            esc_state_ = 0;
            if (ch == 'A') { // Up Arrow -> Recall history
                if (history_count_ > 0) {
                    if (history_browse_idx_ == -1) {
                        history_browse_idx_ = (history_head_ + MAX_HISTORY - 1) % MAX_HISTORY;
                    } else {
                        size_t oldest = (history_head_ + MAX_HISTORY - history_count_) % MAX_HISTORY;
                        if ((size_t)history_browse_idx_ != oldest) {
                            history_browse_idx_ = (history_browse_idx_ + MAX_HISTORY - 1) % MAX_HISTORY;
                        }
                    }
                    while (line_len_ > 0) {
                        write("\b \b");
                        line_len_--;
                    }
                    strncpy(line_buffer_, history_[history_browse_idx_], sizeof(line_buffer_) - 1);
                    line_buffer_[sizeof(line_buffer_) - 1] = '\0';
                    line_len_ = strlen(line_buffer_);
                    write(line_buffer_);
                }
                continue;
            } else if (ch == 'B') { // Down Arrow -> Navigate forward or clear line
                if (history_browse_idx_ != -1) {
                    size_t newest = (history_head_ + MAX_HISTORY - 1) % MAX_HISTORY;
                    while (line_len_ > 0) {
                        write("\b \b");
                        line_len_--;
                    }
                    if ((size_t)history_browse_idx_ == newest) {
                        history_browse_idx_ = -1;
                        line_buffer_[0] = '\0';
                    } else {
                        history_browse_idx_ = (history_browse_idx_ + 1) % MAX_HISTORY;
                        strncpy(line_buffer_, history_[history_browse_idx_], sizeof(line_buffer_) - 1);
                        line_buffer_[sizeof(line_buffer_) - 1] = '\0';
                        line_len_ = strlen(line_buffer_);
                        write(line_buffer_);
                    }
                }
                continue;
            }
            continue;
        }

        // 2. Handle Enter (\r / \n)
        if (ch == '\r') {
            last_was_cr_ = true;
        } else if (ch == '\n') {
            if (last_was_cr_) {
                last_was_cr_ = false;
                continue; // Suppress trailing LF of a \r\n pair
            }
        } else {
            last_was_cr_ = false;
        }

        if (ch == '\r' || ch == '\n') {
            write("\r\n");
            if (line_len_ > 0) {
                line_buffer_[line_len_] = '\0';

                // Save non-empty line to circular history (avoiding immediate duplicates)
                bool duplicate = (history_count_ > 0 && 
                                  strcmp(history_[(history_head_ + MAX_HISTORY - 1) % MAX_HISTORY], line_buffer_) == 0);
                if (!duplicate) {
                    strncpy(history_[history_head_], line_buffer_, sizeof(history_[0]) - 1);
                    history_[history_head_][sizeof(history_[0]) - 1] = '\0';
                    history_head_ = (history_head_ + 1) % MAX_HISTORY;
                    if (history_count_ < MAX_HISTORY) history_count_++;
                }
                history_browse_idx_ = -1;

                // Tokenize & execute
                char* argv[Parser::MAX_ARGS];
                int argc = Parser::tokenize(line_buffer_, argv, Parser::MAX_ARGS);

                if (argc > 0) {
                    int status = CommandRegistry::instance().execute(argc, argv);
                    if (status != 0 && status != -1) {
                        printf("\033[1;31mCommand returned non-zero exit code: %d\033[0m\r\n", status);
                    }
                }
                line_len_ = 0;
            }
            print_prompt();
        }
        // 3. Handle Backspace (0x08) or Delete (0x7F)
        else if (ch == '\b' || ch == 0x7F) {
            if (line_len_ > 0) {
                line_len_--;
                write("\b \b");
            }
        }
        // 4. Handle Ctrl+C (Cancel line)
        else if (ch == 0x03) {
            write("^C\r\n");
            line_len_ = 0;
            print_prompt();
        }
        // 5. Handle Ctrl+L (Clear screen)
        else if (ch == 0x0C) {
            write("\033[2J\033[H");
            print_prompt();
            if (line_len_ > 0) {
                line_buffer_[line_len_] = '\0';
                write(line_buffer_);
            }
        }
        // 6. Regular printable characters
        else if (ch >= 32 && ch <= 126) {
            if (line_len_ < sizeof(line_buffer_) - 1) {
                line_buffer_[line_len_++] = (char)ch;
                uart_write_bytes(UART_NUM_0, &ch, 1);
            }
        }
    }
}

} // namespace eshell
