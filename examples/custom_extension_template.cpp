/**
 * @file custom_extension_template.cpp
 * @brief Template for adding custom user commands to E-Shell
 * 
 * Instructions:
 * 1. Place this file inside `main/commands/` or include it in `main/main.cpp`.
 * 2. Call `register_custom_user_commands()` in `main/main.cpp` during startup.
 */

#include "core/registry.hpp"
#include "core/output.hpp"
#include <stdio.h>
#include <stdlib.h>

namespace eshell {

// Example 1: Simple greeting command (`hello [name]`)
static int cmd_hello(int argc, char** argv) {
    const char* name = (argc > 1) ? argv[1] : "Developer";
    print("Hello, %s! Welcome to your custom E-Shell extension.\r\n", name);
    return 0;
}

// Example 2: Calculation command (`add <num1> <num2>`)
static int cmd_add(int argc, char** argv) {
    if (argc < 3) {
        print("Usage: add <num1> <num2>\r\n");
        return -1;
    }
    double a = atof(argv[1]);
    double b = atof(argv[2]);
    print("Result: %g + %g = %g\r\n", a, b, a + b);
    return 0;
}

// Registration function
void register_custom_user_commands() {
    auto& reg = CommandRegistry::instance();
    reg.register_command("hello", "Say hello (hello [name])", cmd_hello);
    reg.register_command("add", "Add two numbers (add <a> <b>)", cmd_add);
}

} // namespace eshell
