#pragma once

#include <stddef.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace eshell {

class Shell {
public:
    Shell();
    ~Shell();

    /**
     * Initialize UART and configure terminal settings.
     * @param baud_rate Communication speed (default 115200)
     */
    bool init(uint32_t baud_rate = 115200);

    /**
     * Start the shell processing loop as a FreeRTOS task.
     * @param stack_size FreeRTOS task stack size (default 4096 bytes)
     * @param priority Task priority (default 5)
     */
    void start(uint32_t stack_size = 4096, UBaseType_t priority = 5);

    /**
     * Print the startup banner.
     */
    void print_banner();

    /**
     * Print the command prompt.
     */
    void print_prompt();

    /**
     * Write raw string to terminal.
     */
    void write(const char* str);

    /**
     * Write formatted string to terminal.
     */
    void printf(const char* fmt, ...);

private:
    static void task_entry(void* param);
    void run();

    char line_buffer_[256];
    static const size_t MAX_HISTORY = 8;
    char history_[MAX_HISTORY][256];
    size_t history_count_;
    size_t history_head_;
    int history_browse_idx_;
    size_t line_len_;
    int esc_state_;
    bool last_was_cr_;
    TaskHandle_t task_handle_;
    bool initialized_;
};

} // namespace eshell
