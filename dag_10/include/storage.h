#ifndef STORAGE_H
#define STORAGE_H
#include "card_list.h"
#define STORAGE_DEFAULT_PATH "cards.txt"

typedef enum {
    STORAGE_OK = 0,
    STORAGE_NOT_FOUND,
    STORAGE_IO_ERROR,
    STORAGE_NO_MEMORY
} StorageResult;

StorageResult storage_load(CardList *list, const char *path);

StorageResult storage_save(const CardList *list, const char *path);

const char *storage_result_text(StorageResult result);

#endif
