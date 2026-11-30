#include "builtins.hpp"
#include "registry.hpp"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include <stdio.h>
#include <string.h>

#define printf eshell::print

namespace eshell {

void BuiltinCommands::register_all() {
    auto& reg = CommandRegistry::instance();
    reg.register_command("help", "Display available commands", cmd_help);
    reg.register_command("?", "Display available commands (alias for help)", cmd_help);
    reg.register_command("version", "Display software version", cmd_version);
    reg.register_command("clear", "Clear terminal display", cmd_clear);
    reg.register_command("cls", "Clear terminal display (alias for clear)", cmd_clear);
    reg.register_command("echo", "Display supplied text", cmd_echo);
}

int BuiltinCommands::cmd_help(int argc, char** argv) {
    if (argc >= 2) {
        const Command* cmd = CommandRegistry::instance().find(argv[1]);
        if (cmd) {
            printf("\r\nCommand     : \033[1;33m%s\033[0m\r\n", cmd->name);
            printf("Description : %s\r\n\r\n", cmd->description);
            return 0;
        } else {
            printf("\033[1;31mUnknown command: %s\033[0m\r\nType 'help' to list all commands.\r\n", argv[1]);
            return -1;
        }
    }

    const auto& cmds = CommandRegistry::instance().get_commands();
    printf("\r\n\033[1;36mAvailable Commands (%lu):\033[0m\r\n", (unsigned long)cmds.size());
    printf("--------------------------------------------------\r\n");
    for (const auto& cmd : cmds) {
        printf("  \033[1;33m%-12s\033[0m - %s\r\n", cmd.name, cmd.description);
    }
    printf("--------------------------------------------------\r\n\r\n");
    return 0;
}

int BuiltinCommands::cmd_version(int argc, char** argv) {
    printf("%s v%s (Core Platform)\r\n", ESH_SYSTEM_NAME, ESH_VERSION_STRING);
    printf("Developed by: %s\r\n", ESH_AUTHOR);
    printf("Built: %s %s\r\n", __DATE__, __TIME__);
    printf("SRS Ref: ES-SRS-001\r\n");
    return 0;
}

int BuiltinCommands::cmd_clear(int argc, char** argv) {
    // ANSI Escape Code to clear screen and move cursor to home (top-left)
    printf("\033[2J\033[H");
    return 0;
}

int BuiltinCommands::cmd_echo(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        printf("%s%s", argv[i], (i + 1 < argc) ? " " : "");
    }
    printf("\r\n");
    return 0;
}

} // namespace eshell
