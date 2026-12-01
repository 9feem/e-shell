#pragma once

#include <stdint.h>
#include <stdbool.h>

namespace eshell {

/**
 * @brief Command handler function pointer signature.
 */
typedef int (*CommandHandler)(int argc, char** argv);

/**
 * @brief Initialize all E-Shell core subsystems: NVS, Storage, Wi-Fi, and register built-in commands.
 */
void init();

/**
 * @brief Launch E-Shell interactive shell task on FreeRTOS.
 * @param stack_size Stack allocation in bytes (default 4608)
 * @param priority Task priority (default 5)
 */
void start(uint32_t stack_size = 4608, uint32_t priority = 5);

/**
 * @brief Register a custom command with E-Shell.
 * @param name Command name (e.g., "mycmd")
 * @param description Short human-readable description for 'help'
 * @param handler Function pointer to execute when called
 * @return true if successfully registered, false otherwise
 */
bool register_command(const char* name, const char* description, CommandHandler handler);

/**
 * @brief Thread-safe formatted print to terminal and capture buffer.
 */
void print(const char* fmt, ...);

/**
 * @brief Check if system write-protection (Safety Lock) is enabled.
 */
bool is_locked();

/**
 * @brief Set system write-protection state.
 */
void set_locked(bool locked);

} // namespace eshell
