#pragma once

namespace eshell {

class NetworkCommands {
public:
    static void register_all();

    static int cmd_wifi(int argc, char** argv);
    static int cmd_ping(int argc, char** argv);
    static int cmd_ifconfig(int argc, char** argv);
};

} // namespace eshell
