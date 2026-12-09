#ifndef INPUT_H
#define INPUT_H
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    INPUT_OK = 0,
    INPUT_EOF = -1,
    INPUT_TOO_LONG = -2
} InputResult;


InputResult read_line(const char *prompt, char *buffer, size_t size);

InputResult read_int(const char *prompt, int min, int max, int *out);

InputResult read_yes_no(const char *prompt, bool *out);

#endif
