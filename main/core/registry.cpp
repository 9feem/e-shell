#include "registry.hpp"
#include <stdio.h>
#include <string.h>

namespace eshell {

CommandRegistry& CommandRegistry::instance() {
    static CommandRegistry s_instance;
    return s_instance;
}

bool CommandRegistry::register_command(const char* name, const char* description, CommandHandler handler) {
    if (!name || !handler) {
        return false;
    }

    if (find(name) != nullptr) {
        return false; // Already registered
    }

    commands_.push_back({name, description ? description : "", handler});
    return true;
}

const Command* CommandRegistry::find(const char* name) const {
    if (!name) return nullptr;

    for (const auto& cmd : commands_) {
        if (strcmp(cmd.name, name) == 0) {
            return &cmd;
        }
    }
    return nullptr;
}

int CommandRegistry::execute(int argc, char** argv) {
    if (argc <= 0 || !argv || !argv[0]) {
        return 0; // Empty input
    }

    const Command* cmd = find(argv[0]);
    if (!cmd) {
        printf("\033[1;31mCommand not found: %s\033[0m\r\nType 'help' for available commands.\r\n", argv[0]);
        return -1;
    }

    return cmd->handler(argc, argv);
}

} // namespace eshell
