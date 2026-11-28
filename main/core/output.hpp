#pragma once

#include <cstdint>
#include <string>

namespace eshell {

void print(const char* fmt, ...);
void set_capture_buffer(std::string* buf);
void release_capture_buffer();

} // namespace eshell
