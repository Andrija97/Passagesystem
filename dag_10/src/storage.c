#include "storage.h"
#include <errno.h>
#include <stdio.h>
#define STORAGE_LINE_MAX 64

StorageResult storage_load(CardList *list, const char *path){

    FILE *file;
    char line[STORAGE_LINE_MAX];

    errno = 0;
    file = fopen(path, "r");
    if (file == NULL) {
        return (errno == ENOENT) ? STORAGE_NOT_FOUND : STORAGE_IO_ERROR;
    }

    while (fgets(line, sizeof line, file) != NULL) {
        Card card;
        int access;

        if (sscanf(line, "%16[^;];%d;%10s", card.number, &access, card.added_date) != 3) {
            continue;
        }
        card.has_access = (access != 0);

        if (!card_list_append(list, &card)) {
            fclose(file);
            return STORAGE_NO_MEMORY;
        }
    }

    fclose(file);
    return STORAGE_OK;
}

StorageResult storage_save(const CardList *list, const char *path){

    FILE *file = fopen(path, "w");

    if (file == NULL) {
        return STORAGE_IO_ERROR;
    }

    for (size_t i = 0; i < list->count; i++) {
        const Card *card = &list->items[i];
        fprintf(file, "%s;%d;%s\n", card->number, card->has_access ? 1 : 0, card->added_date);
    }

    fclose(file);
    return STORAGE_OK;
}

const char *storage_result_text(StorageResult result){

    switch (result) {
    case STORAGE_OK:
        return "OK";
    case STORAGE_NOT_FOUND:
        return "filen finns inte";
    case STORAGE_IO_ERROR:
        return "filen kunde inte läsas eller skrivas";
    case STORAGE_NO_MEMORY:
        return "minnet tog slut";
    default:
        return "okänt fel";
    }
}
