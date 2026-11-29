#include "input.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int read_line(const char *prompt, char *buffer, size_t size){

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return -1;
    }

    /* Ta bort radbrytningen */
    buffer[strcspn(buffer, "\n")] = '\0';
    return 0;
}

int read_int(const char *prompt, int min, int max, int *out){

    char buffer[32];
    char *end;
    long value;

    while (1) {
        if (read_line(prompt, buffer, sizeof buffer) != 0) {
            printf("Felaktig inmatning, försök igen.\n");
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
        return 0;
    }
}

int read_yes_no(const char *prompt, bool *out){

    char buffer[8];

    while (1) {
        if (read_line(prompt, buffer, sizeof buffer) != 0) {
            printf("Felaktig inmatning, försök igen.\n");
            continue;
        }
        if (strcmp(buffer, "j") == 0 || strcmp(buffer, "J") == 0) {
            *out = true;
            return 0;
        }
        if (strcmp(buffer, "n") == 0 || strcmp(buffer, "N") == 0) {
            *out = false;
            return 0;
        }
        printf("Svara j eller n.\n");
    }
}
