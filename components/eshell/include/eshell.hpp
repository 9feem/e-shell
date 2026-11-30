#pragma once

#include "core/registry.hpp"
#include "core/output.hpp"
#include "managers/config_manager.hpp"
#include "core/config_defaults.hpp"
#include <stdint.h>

namespace eshell {

/**
 * @brief Initialize all E-Shell core subsystems: NVS, Storage, Wi-Fi, and register built-in commands.
 */
void init();

/**
 * @brief Launch E-Shell interactive shell task on FreeRTOS.
 * @param stack_size Stack allocation in bytes (default 6144)
 * @param priority Task priority (default 5)
 */
void start(uint32_t stack_size = 6144, uint32_t priority = 5);

/**
 * @brief Register a custom command with E-Shell.
 */
inline bool register_command(const char* name, const char* description, CommandHandler handler) {
    return CommandRegistry::instance().register_command(name, description, handler);
}

/**
 * @brief Check if system write-protection (Safety Lock) is enabled.
 */
inline bool is_locked() {
    return ConfigManager::is_locked();
}

/**
 * @brief Set system write-protection state.
 */
inline void set_locked(bool locked) {
    ConfigManager::set_locked(locked);
}

} // namespace eshell
