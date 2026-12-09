#ifndef STORAGE_H
#define STORAGE_H
#include <stddef.h>
#include "card_list.h"

#define STORAGE_DEFAULT_PATH "cards.txt"

typedef enum {
    STORAGE_OK = 0,
    STORAGE_NOT_FOUND,
    STORAGE_IO_ERROR,
    STORAGE_NO_MEMORY,
    STORAGE_BAD_FORMAT
} StorageResult;


typedef struct {
    size_t loaded;
    size_t skipped;
} StorageReport;


StorageResult storage_load(CardList *list, const char *path, StorageReport *report);


StorageResult storage_save(const CardList *list, const char *path);

bool storage_backup(const char *path);

const char *storage_result_text(StorageResult result);

#endif
