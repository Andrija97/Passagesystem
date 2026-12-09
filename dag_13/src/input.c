#include "input.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void discard_rest_of_line(void){

    int ch;
    do {
        ch = getchar();
    } while (ch != '\n' && ch != EOF);
}

InputResult read_line(const char *prompt, char *buffer, size_t size){

    char *newline;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return INPUT_EOF;
    }

    newline = strchr(buffer, '\n');
    if (newline != NULL) {
        *newline = '\0';
        return INPUT_OK;
    }

    if (feof(stdin)) {
        return INPUT_OK;
    }


    {
        int next = getchar();
        if (next == '\n' || next == EOF) {
            return INPUT_OK;
        }
    }

    discard_rest_of_line();
    buffer[0] = '\0';
    return INPUT_TOO_LONG;
}

InputResult read_int(const char *prompt, int min, int max, int *out){

    char buffer[32];
    char *end;
    long value;
    InputResult result;

    while (1) {
        result = read_line(prompt, buffer, sizeof buffer);
        if (result == INPUT_EOF) {
            return INPUT_EOF;
        }
        if (result == INPUT_TOO_LONG) {
            printf("För lång inmatning.\n");
            continue;
        }

        errno = 0;
        value = strtol(buffer, &end, 10);

        if (end == buffer || *end != '\0' || errno == ERANGE) {
            printf("Ange ett heltal.\n");
            continue;
        }
        if (value < min || value > max) {
            printf("Värdet måste vara mellan %d och %d.\n", min, max);
            continue;
        }

        *out = (int)value;
        return INPUT_OK;
    }
}

InputResult read_yes_no(const char *prompt, bool *out){

    char buffer[8];
    InputResult result;

    while (1) {
        result = read_line(prompt, buffer, sizeof buffer);
        if (result == INPUT_EOF) {
            return INPUT_EOF;
        }
        if (result == INPUT_OK) {
            if (strcmp(buffer, "j") == 0 || strcmp(buffer, "J") == 0) {
                *out = true;
                return INPUT_OK;
            }
            if (strcmp(buffer, "n") == 0 || strcmp(buffer, "N") == 0) {
                *out = false;
                return INPUT_OK;
            }
        }
        printf("Svara j eller n.\n");
    }
}
