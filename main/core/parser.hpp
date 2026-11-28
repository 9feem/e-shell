#pragma once

#include <stddef.h>

namespace eshell {

class Parser {
public:
    static constexpr size_t MAX_ARGS = 16;
    static constexpr size_t MAX_LINE_LEN = 256;

    /**
     * Splits a null-terminated command line string into arguments in-place.
     * @param line Mutable buffer containing input text.
     * @param argv Output array of pointers to each argument string.
     * @param max_args Maximum arguments to parse.
     * @return Number of arguments parsed (argc).
     */
    static int tokenize(char* line, char* argv[], int max_args = MAX_ARGS);
};

} // namespace eshell
