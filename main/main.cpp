#include "core/shell.hpp"
#include "core/config_defaults.hpp"
#include "commands/builtins.hpp"
#include "commands/system_cmds.hpp"
#include "commands/file_cmds.hpp"
#include "commands/network_cmds.hpp"
#include "managers/file_manager.hpp"
#include "managers/network_manager.hpp"
#include "managers/config_manager.hpp"
#include "managers/script_engine.hpp"

using namespace eshell;

static Shell s_shell;

static void start_eshell() {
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
    BuiltinCommands::register_all();   // help, version, clear, echo
    SystemCommands::register_all();    // uptime, memory, system, tasks, reboot, gpio, i2c, config, time, exec
    FileCommands::register_all();      // ls, cat, write, append, rm, format, fsinfo
    NetworkCommands::register_all();   // wifi (scan/connect/status/disconnect/clear)

    // 6. Check and run startup script (/fs/init.esh) if present
    ScriptEngine::check_and_run_startup_script();

    // 7. Start Shell Core as a dedicated FreeRTOS task with robust 6KB stack
    s_shell.start(6144, 5);
}

#if defined(ARDUINO)
#include <Arduino.h>

void setup() {
    start_eshell();
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}

#else

extern "C" void app_main(void) {
    start_eshell();
}

#endif
