#include "eshell.hpp"
#include "user_app.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void app_main(void) {
    // 1. Initialize E-Shell Microkernel & OS Subsystems (NVS, Storage, Wi-Fi, Web Console)
    eshell::init();

    // 2. Initialize User Application & Custom Commands (Write your project in user_app.cpp)
    user_app_init();

    // 3. Start E-Shell Interactive Shell Task (6KB stack, priority 5)
    eshell::start();
}
