#ifndef TEST_UTIL_H
#define TEST_UTIL_H

#include <stdio.h>

typedef struct {
    int checks;
    int failures;
} TestStats;

#define CHECK(stats, cond)                                                   \
    do {                                                                     \
        (stats)->checks++;                                                   \
        if (!(cond)) {                                                       \
            (stats)->failures++;                                             \
            fprintf(stderr, "  FEL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                    \
    } while (0)

#define TEST_TMP_FILE "passage_test_tmp.txt"

void test_write_file(const char *path, const char *text);

size_t test_read_file(const char *path, char *buffer, size_t size);

void test_card_list(TestStats *stats);
void test_storage(TestStats *stats);
void test_input(TestStats *stats);
void test_access(TestStats *stats);
void test_door(TestStats *stats);

#endif
