#include "eshell.hpp"
#include "core/shell.hpp"
#include "core/registry.hpp"
#include "core/config_defaults.hpp"
#include "commands/builtins.hpp"
#include "commands/system_cmds.hpp"
#include "commands/file_cmds.hpp"
#include "commands/network_cmds.hpp"
#include "managers/file_manager.hpp"
#include "managers/network_manager.hpp"
#include "managers/config_manager.hpp"
#include "managers/script_engine.hpp"
#include "esp_ota_ops.h"

namespace eshell {

static Shell s_shell;

bool register_command(const char* name, const char* description, CommandHandler handler) {
    return CommandRegistry::instance().register_command(name, description, handler);
}

bool is_locked() {
    return ConfigManager::is_locked();
}

void set_locked(bool locked) {
    ConfigManager::set_locked(locked);
}

void init() {
    // 1. Initialize NVS Configuration Engine first
    ConfigManager::init();

    // 2. Initialize Shell hardware (UART0 with dynamic baud rate)
    uint32_t baud = (uint32_t)ConfigManager::get_int("baud", ESH_DEFAULT_BAUD);
    s_shell.init(baud > 0 ? baud : ESH_DEFAULT_BAUD);

    // 3. Initialize Flash Storage (SPIFFS at ESH_FS_MOUNT_POINT)
    FileManager::init();

    // 4. Initialize Wi-Fi & Auto-connect to saved network (starts Web Terminal on configured port)
    NetworkManager::init();

    // 5. Register All Built-in Command Modules
    BuiltinCommands::register_all();
    SystemCommands::register_all();
    FileCommands::register_all();
    NetworkCommands::register_all();
}

void start(uint32_t stack_size, uint32_t priority) {
    // 6. Check and run startup script (/fs/init.esh) after user_app commands have registered
    ScriptEngine::check_and_run_startup_script();

    s_shell.start(stack_size, priority);

    // 7. Confirm boot health to cancel OTA rollback if enabled
    esp_ota_mark_app_valid_cancel_rollback();
}

} // namespace eshell
