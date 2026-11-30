#include "task_manager.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "core/output.hpp"
#include <stdio.h>

#define printf eshell::print

namespace eshell {

#if (configUSE_TRACE_FACILITY == 1)
static const char* task_state_to_str(eTaskState state) {
    switch (state) {
        case eRunning:   return "Running";
        case eReady:     return "Ready";
        case eBlocked:   return "Blocked";
        case eSuspended: return "Suspended";
        case eDeleted:   return "Deleted";
        default:         return "Unknown";
    }
}
#endif

void TaskManager::print_tasks_table() {
#if (configUSE_TRACE_FACILITY == 1)
    UBaseType_t max_tasks = uxTaskGetNumberOfTasks() + 10;
    TaskStatus_t* status_array = (TaskStatus_t*)pvPortMalloc(max_tasks * sizeof(TaskStatus_t));

    if (!status_array) {
        printf("\033[1;31mError: Insufficient memory to query task status\033[0m\r\n");
        return;
    }

    UBaseType_t actual_tasks = uxTaskGetSystemState(status_array, max_tasks, NULL);

    printf("\r\n\033[1;36mFreeRTOS Task Status (%lu Tasks):\033[0m\r\n", (unsigned long)actual_tasks);
    printf("----------------------------------------------------------------------\r\n");
    printf("  %-16s %-10s %-8s %-14s %-8s\r\n", "Task Name", "State", "Prio", "Min Stack (B)", "Task ID");
    printf("----------------------------------------------------------------------\r\n");

    for (UBaseType_t i = 0; i < actual_tasks; ++i) {
        printf("  %-16s %-10s %-8lu %-14lu %-8lu\r\n",
               status_array[i].pcTaskName,
               task_state_to_str(status_array[i].eCurrentState),
               (unsigned long)status_array[i].uxCurrentPriority,
               (unsigned long)(status_array[i].usStackHighWaterMark * sizeof(StackType_t)),
               (unsigned long)status_array[i].xTaskNumber);
    }

    printf("----------------------------------------------------------------------\r\n\r\n");
    fflush(stdout);
    vPortFree(status_array);
#else
    printf("\033[1;33mTask trace facility is disabled.\033[0m\r\n");
#endif
}

} // namespace eshell
