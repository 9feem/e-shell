#pragma once

namespace eshell {

class FileCommands {
public:
    static void register_all();

    static int cmd_ls(int argc, char** argv);
    static int cmd_cat(int argc, char** argv);
    static int cmd_touch(int argc, char** argv);
    static int cmd_write(int argc, char** argv);
    static int cmd_append(int argc, char** argv);
    static int cmd_rm(int argc, char** argv);
    static int cmd_format(int argc, char** argv);
    static int cmd_fsinfo(int argc, char** argv);
};

} // namespace eshell
