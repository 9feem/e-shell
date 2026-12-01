#include "script_engine.hpp"
#include "file_manager.hpp"
#include "core/registry.hpp"
#include "core/parser.hpp"
#include "core/output.hpp"
#include "core/config_defaults.hpp"
#include "managers/config_manager.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <vector>
#include <string>

#define printf eshell::print

namespace eshell {

static std::vector<std::string> s_active_scripts;
static const size_t MAX_SCRIPT_RECURSION = 3;

bool ScriptEngine::execute_script(const char* filepath) {
    if (!filepath || strlen(filepath) == 0) {
        printf("Usage: exec <script_file>\r\n");
        return false;
    }

    std::string full_path = FileManager::resolve_path(filepath);

    // 1. Cycle detection: Prevent self-referencing circular loops (e.g. bomb.txt calling bomb.txt)
    for (const auto& active : s_active_scripts) {
        if (active == full_path) {
            printf("\033[1;31mError: Circular script execution detected: '%s' is already active! Aborting.\033[0m\r\n", full_path.c_str());
            return false;
        }
    }

    // 2. Depth limit: Max 3 nested scripts
    if (s_active_scripts.size() >= MAX_SCRIPT_RECURSION) {
        printf("\033[1;31mError: Max script nesting depth (%u) reached. Aborting!\033[0m\r\n", (unsigned int)MAX_SCRIPT_RECURSION);
        return false;
    }

    FILE* f = fopen(full_path.c_str(), "r");
    if (!f) {
        printf("\033[1;31mError: Cannot open script '%s'\033[0m\r\n", filepath);
        return false;
    }

    s_active_scripts.push_back(full_path);
    printf("\r\n\033[1;36m[Script] Executing '%s' (depth %u)...\033[0m\r\n", full_path.c_str(), (unsigned int)s_active_scripts.size());
    printf("--------------------------------------------------\r\n");

    char line[256];
    int line_num = 0;
    int executed_count = 0;

    while (fgets(line, sizeof(line), f) != NULL) {
        line_num++;

        // Strip trailing \r and \n
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
            line[--len] = '\0';
        }

        // Trim leading spaces
        char* p = line;
        while (*p && isspace((unsigned char)*p)) p++;

        // Skip empty lines or comment lines
        if (*p == '\0' || *p == '#' || (p[0] == '/' && p[1] == '/')) {
            continue;
        }

        printf("\033[1;34m[%d]\033[0m \033[1;32mesh:/$\033[0m %s\r\n", line_num, p);

        char* argv[Parser::MAX_ARGS];
        int argc = Parser::tokenize(p, argv, Parser::MAX_ARGS);

        if (argc > 0) {
            CommandRegistry::instance().execute(argc, argv);
            executed_count++;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }

    s_active_scripts.pop_back();
    fclose(f);
    printf("--------------------------------------------------\r\n");
    printf("\033[1;36m[Script] Completed: %d command(s) executed.\033[0m\r\n\r\n", executed_count);
    fflush(stdout);
    return true;
}

void ScriptEngine::check_and_run_startup_script() {
    std::string boot_script = ConfigManager::get_string("boot_script", ESH_BOOT_SCRIPT);
    FILE* f = fopen(boot_script.c_str(), "r");
    if (f) {
        fclose(f);
        printf("\033[1;33m[Boot] Startup script '%s' detected, running...\033[0m\r\n", boot_script.c_str());
        execute_script(boot_script.c_str());
    }
}

} // namespace eshell
