#pragma once

namespace eshell {

class BuiltinCommands {
public:
    static void register_all();

    static int cmd_help(int argc, char** argv);
    static int cmd_version(int argc, char** argv);
    static int cmd_clear(int argc, char** argv);
    static int cmd_echo(int argc, char** argv);
};

} // namespace eshell
