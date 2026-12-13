#include <stdio.h>
#include <stdlib.h>
#include "test_util.h"

void test_write_file(const char *path, const char *text){

    FILE *f = fopen(path, "wb");
    if (f != NULL) {
        fputs(text, f);
        fclose(f);
    }
}

size_t test_read_file(const char *path, char *buffer, size_t size){

    size_t n = 0;
    FILE *f = fopen(path, "rb");
    if (f != NULL) {
        n = fread(buffer, 1, size - 1, f);
        fclose(f);
    }
    buffer[n] = '\0';
    return n;
}

static void run_suite(const char *name, void (*suite)(TestStats *), TestStats *total){

    TestStats stats = {0, 0};

    printf("[%s]\n", name);
    suite(&stats);
    printf("  %d kontroller, %d fel\n", stats.checks, stats.failures);
    total->checks += stats.checks;
    total->failures += stats.failures;
}

int main(void){

    TestStats total = {0, 0};

    run_suite("card_list", test_card_list, &total);
    run_suite("storage", test_storage, &total);
    run_suite("access", test_access, &total);
    run_suite("door", test_door, &total);
    run_suite("input", test_input, &total);

    remove(TEST_TMP_FILE);
    printf("\nTOTALT: %d kontroller, %d fel - %s\n", total.checks, total.failures,
           total.failures == 0 ? "OK" : "MISSLYCKADES");
    return total.failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
