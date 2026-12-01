#pragma once

#include <vector>
#include <string>

namespace eshell {

typedef int (*CommandHandler)(int argc, char** argv);

struct Command {
    const char* name;
    const char* description;
    CommandHandler handler;
};

class CommandRegistry {
public:
    static CommandRegistry& instance();

    /**
     * Register a new command in the shell environment.
     * @param name Command name invoked by user
     * @param description Brief explanation displayed in 'help'
     * @param handler Execution function callback
     */
    bool register_command(const char* name, const char* description, CommandHandler handler);

    /**
     * Find a registered command by name.
     */
    const Command* find(const char* name) const;

    /**
     * Execute a command with arguments.
     * @return Execution status (0 = success, -1 = not found, other = error)
     */
    int execute(int argc, char** argv);

    /**
     * Get list of all registered commands.
     */
    const std::vector<Command>& get_commands() const { return commands_; }

private:
    CommandRegistry() { commands_.reserve(48); }
    std::vector<Command> commands_;
};

} // namespace eshell
