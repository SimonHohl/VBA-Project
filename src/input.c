#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "input.h"

/* Reads one line from stdin and strips the trailing '\n' */
char *input_read_line(char *buffer, size_t size) {
    if (buffer == NULL || size == 0) {
        return NULL;
    }
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return NULL;
    }
    buffer[strcspn(buffer, "\n")] = '\0';
    return buffer;
}

/* Strips SQL comments and semicolons out of the query */
void input_sanitize(const char *src, char *dst, size_t dst_size) {
    size_t si = 0, di = 0;

    while (src[si] != '\0' && di < dst_size - 1) {
        if (src[si] == '-' && src[si + 1] == '-') {
            /* line comment - drop the rest of the input */
            while (src[si] != '\0') si++;
        }
        else if (src[si] == '/' && src[si + 1] == '*') {
            /* block comment - skip until the closing */
            si += 2;
            while (src[si] != '\0' && !(src[si] == '*' && src[si + 1] == '/')) {
                si++;
            }
            if (src[si] == '*') si += 2;
        }
        else if (src[si] == ';') {
            si++;
        }
        else if (src[si] == '#') {
            while (src[si] != '\0') si++;
        }
        else {
            dst[di++] = src[si++];
        }
    }

    dst[di] = '\0';

    /* trim trailing whitespace */
    while (di > 0 && isspace((unsigned char)dst[di - 1])) {
        dst[--di] = '\0';
    }
}
