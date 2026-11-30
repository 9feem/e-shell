#include "eshell.hpp"
#include "core/shell.hpp"
#include "commands/builtins.hpp"
#include "commands/system_cmds.hpp"
#include "commands/file_cmds.hpp"
#include "commands/network_cmds.hpp"
#include "managers/file_manager.hpp"
#include "managers/network_manager.hpp"
#include "managers/config_manager.hpp"
#include "managers/script_engine.hpp"

namespace eshell {

static Shell s_shell;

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

    // 5. Register All Command Modules
    BuiltinCommands::register_all();
    SystemCommands::register_all();
    FileCommands::register_all();
    NetworkCommands::register_all();

    // 6. Check and run startup script (/fs/init.esh) if present
    ScriptEngine::check_and_run_startup_script();
}

void start(uint32_t stack_size, uint32_t priority) {
    s_shell.start(stack_size, priority);
}

} // namespace eshell
