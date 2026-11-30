#include "user_app.hpp"
#include "eshell.hpp"
#include <stdio.h>
#include <string.h>

/**
 * Example Custom Command 1: hello [name]
 * Demonstrates basic input argument handling and text output.
 */
static int cmd_user_hello(int argc, char** argv) {
    const char* name = (argc > 1) ? argv[1] : "Developer";
    eshell::print("Hello %s! Welcome to your custom E-Shell project.\r\n", name);
    return 0;
}

/**
 * Example Custom Command 2: project
 * Demonstrates displaying custom telemetry/status information.
 */
static int cmd_user_project(int argc, char** argv) {
    (void)argc; (void)argv;
    eshell::print("==================================================\r\n");
    eshell::print("  Project Name : My Custom ESP32 Application\r\n");
    eshell::print("  Powered by   : E-Shell Microkernel Runtime\r\n");
    eshell::print("  Status       : Operational\r\n");
    eshell::print("==================================================\r\n");
    return 0;
}

void user_app_init() {
    // 1. Register custom commands into E-Shell
    eshell::register_command("hello", "Say hello (hello [name])", cmd_user_hello);
    eshell::register_command("project", "Display user project information", cmd_user_project);

    // 2. Optional: Start custom FreeRTOS background task here!
    // Example:
    // xTaskCreatePinnedToCore(my_worker_task, "user_worker", 3072, NULL, 4, NULL, 1);
}
