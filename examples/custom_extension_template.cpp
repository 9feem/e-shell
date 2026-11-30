/**
 * @file custom_extension_template.cpp
 * @brief Template for adding custom user commands to E-Shell
 * 
 * Instructions:
 * 1. Place this file inside `main/` or reference it from `main/user_app.cpp`.
 * 2. Call `register_custom_user_commands()` inside `user_app_init()`.
 */

#include "eshell.hpp"
#include <stdio.h>
#include <stdlib.h>

// Example 1: Simple greeting command (`greet [name]`)
static int cmd_greet(int argc, char** argv) {
    const char* name = (argc > 1) ? argv[1] : "Developer";
    eshell::print("Hello, %s! Welcome to your custom E-Shell extension.\r\n", name);
    return 0;
}

// Example 2: Calculation command (`add <num1> <num2>`)
static int cmd_add(int argc, char** argv) {
    if (argc < 3) {
        eshell::print("Usage: add <num1> <num2>\r\n");
        return -1;
    }
    double a = atof(argv[1]);
    double b = atof(argv[2]);
    eshell::print("Result: %g + %g = %g\r\n", a, b, a + b);
    return 0;
}

// Registration function called from user_app_init()
void register_custom_user_commands() {
    eshell::register_command("greet", "Say hello (greet [name])", cmd_greet);
    eshell::register_command("add", "Add two numbers (add <a> <b>)", cmd_add);
}
