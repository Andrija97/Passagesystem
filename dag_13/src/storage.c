#include "storage.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define STORAGE_LINE_MAX 64

static bool make_path(char *out, size_t size, const char *path, const char *suffix){

    int written = snprintf(out, size, "%s%s", path, suffix);
    return written >= 0 && (size_t)written < size;
}

static void discard_rest_of_line(FILE *file){

    int ch;
    do {
        ch = fgetc(file);
    } while (ch != '\n' && ch != EOF);
}

static void strip_newline(char *line){

    line[strcspn(line, "\r\n")] = '\0';
}


static void skip_utf8_bom(FILE *file){

    int b1 = fgetc(file);
    int b2 = fgetc(file);
    int b3 = fgetc(file);

    if (b1 == 0xEF && b2 == 0xBB && b3 == 0xBF) {
        return;
    }
    rewind(file);
}

static bool date_is_valid(const char *date){

    int month;
    int day;

    if (strlen(date) != DATE_LEN - 1) {
        return false;
    }
    for (int i = 0; i < DATE_LEN - 1; i++) {
        if (i == 4 || i == 7) {
            if (date[i] != '-') {
                return false;
            }
        } else if (!isdigit((unsigned char)date[i])) {
            return false;
        }
    }
    month = (date[5] - '0') * 10 + (date[6] - '0');
    day = (date[8] - '0') * 10 + (date[9] - '0');
    return month >= 1 && month <= 12 && day >= 1 && day <= 31;
}


static bool parse_card_line(char *line, Card *card, const char **reason){

    char *number = line;
    char *access;
    char *date;

    access = strchr(number, ';');
    if (access == NULL) {
        *reason = "saknar fält (förväntat kortnummer;behörighet;datum)";
        return false;
    }
    *access++ = '\0';

    date = strchr(access, ';');
    if (date == NULL) {
        *reason = "saknar fält (förväntat kortnummer;behörighet;datum)";
        return false;
    }
    *date++ = '\0';

    if (strchr(date, ';') != NULL) {
        *reason = "för många fält";
        return false;
    }
    if (!card_number_is_valid(number)) {
        *reason = "ogiltigt kortnummer (4-16 siffror)";
        return false;
    }
    if (strcmp(access, "1") == 0) {
        card->has_access = true;
    } else if (strcmp(access, "0") == 0) {
        card->has_access = false;
    } else {
        *reason = "behörighet måste vara 0 eller 1";
        return false;
    }
    if (!date_is_valid(date)) {
        *reason = "ogiltigt datum (ÅÅÅÅ-MM-DD)";
        return false;
    }

    strcpy(card->number, number);
    strcpy(card->added_date, date);
    return true;
}

StorageResult storage_load(CardList *list, const char *path, StorageReport *report){

    FILE *file;
    char line[STORAGE_LINE_MAX];
    size_t line_no = 0;
    size_t non_empty = 0;
    StorageReport local = {0, 0};

    errno = 0;
    file = fopen(path, "r");
    if (file == NULL) {
        return (errno == ENOENT) ? STORAGE_NOT_FOUND : STORAGE_IO_ERROR;
    }
    skip_utf8_bom(file);

    while (fgets(line, sizeof line, file) != NULL) {
        Card card;
        const char *reason = NULL;
        bool complete_line = strchr(line, '\n') != NULL || feof(file);

        line_no++;
        if (!complete_line) {
            discard_rest_of_line(file);
            non_empty++;
            local.skipped++;
            fprintf(stderr, "%s rad %zu: raden är för lång - hoppas över.\n", path, line_no);
            continue;
        }

        strip_newline(line);
        if (line[0] == '\0') {
            continue;
        }
        non_empty++;

        if (!parse_card_line(line, &card, &reason)) {
            local.skipped++;
            fprintf(stderr, "%s rad %zu: %s - hoppas över.\n", path, line_no, reason);
            continue;
        }
        if (card_list_find(list, card.number) != NULL) {
            local.skipped++;
            fprintf(stderr, "%s rad %zu: kort %s finns redan - dubbletten hoppas över.\n",
                    path, line_no, card.number);
            continue;
        }
        if (!card_list_append(list, &card)) {
            fclose(file);
            return STORAGE_NO_MEMORY;
        }
        local.loaded++;
    }

    if (ferror(file)) {
        fclose(file);
        return STORAGE_IO_ERROR;
    }
    fclose(file);

    if (report != NULL) {
        *report = local;
    }

    if (non_empty > 0 && local.loaded == 0) {
        return STORAGE_BAD_FORMAT;
    }
    return STORAGE_OK;
}


static bool replace_file(const char *source, const char *target){

#ifdef _WIN32
    return MoveFileExA(source, target,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(source, target) == 0;
#endif
}

StorageResult storage_save(const CardList *list, const char *path){

    char tmp_path[FILENAME_MAX];
    FILE *file;
    bool ok = true;

    if (!make_path(tmp_path, sizeof tmp_path, path, ".tmp")) {
        return STORAGE_IO_ERROR;
    }

    file = fopen(tmp_path, "w");
    if (file == NULL) {
        return STORAGE_IO_ERROR;
    }

    for (size_t i = 0; i < list->count && ok; i++) {
        const Card *card = &list->items[i];
        if (fprintf(file, "%s;%d;%s\n", card->number,
                    card->has_access ? 1 : 0, card->added_date) < 0) {
            ok = false;
        }
    }

    if (fclose(file) != 0) {
        ok = false;
    }

    if (!ok || !replace_file(tmp_path, path)) {
        remove(tmp_path);
        return STORAGE_IO_ERROR;
    }
    return STORAGE_OK;
}

bool storage_backup(const char *path){

    char bak_path[FILENAME_MAX];
    char buffer[512];
    size_t n;
    bool ok = true;
    FILE *in;
    FILE *out;

    if (!make_path(bak_path, sizeof bak_path, path, ".bak")) {
        return false;
    }
    in = fopen(path, "rb");
    if (in == NULL) {
        return false;
    }
    out = fopen(bak_path, "wb");
    if (out == NULL) {
        fclose(in);
        return false;
    }

    while ((n = fread(buffer, 1, sizeof buffer, in)) > 0) {
        if (fwrite(buffer, 1, n, out) != n) {
            ok = false;
            break;
        }
    }
    if (ferror(in)) {
        ok = false;
    }
    fclose(in);
    if (fclose(out) != 0) {
        ok = false;
    }
    return ok;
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
    case STORAGE_BAD_FORMAT:
        return "filen innehåller inga giltiga kort";
    default:
        return "okänt fel";
    }
}
