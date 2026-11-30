#pragma once

namespace eshell {

class SystemCommands {
public:
    static void register_all();

    static int cmd_uptime(int argc, char** argv);
    static int cmd_memory(int argc, char** argv);
    static int cmd_system(int argc, char** argv);
    static int cmd_tasks(int argc, char** argv);
    static int cmd_reboot(int argc, char** argv);
    static int cmd_gpio(int argc, char** argv);
    static int cmd_adc(int argc, char** argv);
    static int cmd_temp(int argc, char** argv);
    static int cmd_i2c(int argc, char** argv);
    static int cmd_config(int argc, char** argv);
    static int cmd_time(int argc, char** argv);
    static int cmd_exec(int argc, char** argv);
    static int cmd_lock(int argc, char** argv);
    static int cmd_unlock(int argc, char** argv);
    static int cmd_passwd(int argc, char** argv);
};

} // namespace eshell
