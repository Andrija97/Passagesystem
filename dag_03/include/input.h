#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>


int read_line(const char *prompt, char *buffer, size_t size);

int read_int(const char *prompt, int min, int max, int *out);

#endif
