#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "input.h"

char *input_read_line(char *buffer, size_t size) {
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return NULL;
    }
    buffer[strcspn(buffer, "\n")] = '\0';
    return buffer;
}

void input_sanitize(const char *src, char *dst, size_t dst_size) {
    size_t si = 0, di = 0;

    while (src[si] != '\0' && di < dst_size - 1) {
        /* Odstraneni komentarovych sekvenci: -- */
        if (src[si] == '-' && src[si + 1] == '-') {
            while (src[si] != '\0') {
                si++;
            }
        }
        /* Odstraneni blokovych komentaru: / * ... * / */
        else if (src[si] == '/' && src[si + 1] == '*') {
            si += 2;
            while (src[si] != '\0' && !(src[si] == '*' && src[si + 1] == '/')) {
                si++;
            }
            if (src[si] == '*') {
                si += 2;
            }
        }
        /* Odstraneni stredniku (prevence stacked queries) */
        else if (src[si] == ';') {
            si++;
        }
        /* Odstraneni mrizky (#) jako komentare */
        else if (src[si] == '#') {
            while (src[si] != '\0') {
                si++;
            }
        }
        else {
            dst[di++] = src[si++];
        }
    }

    dst[di] = '\0';

    /* Odstraneni koncovych mezer */
    while (di > 0 && isspace((unsigned char)dst[di - 1])) {
        dst[--di] = '\0';
    }
}
