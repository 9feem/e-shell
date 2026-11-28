#include "parser.hpp"
#include <ctype.h>
#include <string.h>

namespace eshell {

int Parser::tokenize(char* line, char* argv[], int max_args) {
    if (!line || !argv || max_args <= 0) {
        return 0;
    }

    int argc = 0;
    char* p = line;

    while (*p && argc < max_args) {
        // Skip leading whitespace
        while (*p && isspace((unsigned char)*p)) {
            p++;
        }

        if (!*p) {
            break;
        }

        char quote = 0;
        if (*p == '"' || *p == '\'') {
            quote = *p;
            p++; // Skip opening quote
        }

        argv[argc++] = p;

        if (quote) {
            // Read until closing quote or null
            while (*p && *p != quote) {
                p++;
            }
            if (*p) {
                *p = '\0';
                p++;
            }
        } else {
            // Read until whitespace or null
            while (*p && !isspace((unsigned char)*p)) {
                p++;
            }
            if (*p) {
                *p = '\0';
                p++;
            }
        }
    }

    return argc;
}

} // namespace eshell
