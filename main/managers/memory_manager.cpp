#include "memory_manager.hpp"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "core/output.hpp"
#include <stdio.h>

#define printf eshell::print

namespace eshell {

void MemoryManager::print_memory_statistics() {
    uint32_t free_heap = esp_get_free_heap_size();
    uint32_t min_free_heap = esp_get_minimum_free_heap_size();
    uint32_t largest_block = heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT);
    uint32_t internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    uint32_t spiram_free   = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);

    printf("\r\n\033[1;36mMemory Statistics (Heap):\033[0m\r\n");
    printf("--------------------------------------------------\r\n");
    printf("  Current Free Heap      : %lu bytes (%lu KB)\r\n", (unsigned long)free_heap, (unsigned long)(free_heap / 1024));
    printf("  Minimum Ever Free Heap : %lu bytes (%lu KB)\r\n", (unsigned long)min_free_heap, (unsigned long)(min_free_heap / 1024));
    printf("  Largest Free Block     : %lu bytes (%lu KB)\r\n", (unsigned long)largest_block, (unsigned long)(largest_block / 1024));
    printf("  Internal SRAM Free     : %lu bytes (%lu KB)\r\n", (unsigned long)internal_free, (unsigned long)(internal_free / 1024));
    if (spiram_free > 0) {
        printf("  External PSRAM Free    : %lu bytes (%lu KB)\r\n", (unsigned long)spiram_free, (unsigned long)(spiram_free / 1024));
    }
    printf("--------------------------------------------------\r\n\r\n");
}

} // namespace eshell
