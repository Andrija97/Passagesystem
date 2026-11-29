#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stddef.h>

int read_line(const char *prompt, char *buffer, size_t size);

int read_int(const char *prompt, int min, int max, int *out);

int read_yes_no(const char *prompt, bool *out);

#endif
