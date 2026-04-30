#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>

char *input_read_line(char *buffer, size_t size);
void input_sanitize(const char *src, char *dst, size_t dst_size);

#endif /* INPUT_H */
