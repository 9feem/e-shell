#include "output.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <stdarg.h>
#include <stdio.h>

#undef printf

namespace eshell {

static std::string* s_capture_buf = nullptr;
static TaskHandle_t s_capture_task = nullptr;
static SemaphoreHandle_t s_print_mutex = nullptr;

static void ensure_mutex() {
    if (!s_print_mutex) {
        s_print_mutex = xSemaphoreCreateMutex();
    }
}

void set_capture_buffer(std::string* buf) {
    ensure_mutex();
    xSemaphoreTake(s_print_mutex, portMAX_DELAY);
    s_capture_buf = buf;
    s_capture_task = xTaskGetCurrentTaskHandle();
    xSemaphoreGive(s_print_mutex);
}

void release_capture_buffer() {
    ensure_mutex();
    xSemaphoreTake(s_print_mutex, portMAX_DELAY);
    s_capture_buf = nullptr;
    s_capture_task = nullptr;
    xSemaphoreGive(s_print_mutex);
}

void print(const char* fmt, ...) {
    ensure_mutex();
    xSemaphoreTake(s_print_mutex, portMAX_DELAY);

    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (s_capture_buf && s_capture_task == xTaskGetCurrentTaskHandle()) {
        *s_capture_buf += buf;
    } else {
        fputs(buf, stdout);
        fflush(stdout);
    }

    xSemaphoreGive(s_print_mutex);
}

} // namespace eshell
