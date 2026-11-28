#pragma once

namespace eshell {

class ScriptEngine {
public:
    /**
     * Execute a text script file line by line as E-Shell commands.
     * @param filepath File path (e.g. "/fs/init.esh" or "setup.esh")
     * @return true if file opened and executed, false on error
     */
    static bool execute_script(const char* filepath);

    /**
     * Check if /fs/init.esh exists on boot and execute it automatically.
     */
    static void check_and_run_startup_script();
};

} // namespace eshell
