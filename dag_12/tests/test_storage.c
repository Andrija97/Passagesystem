#include <stdio.h>
#include <string.h>
#include "card_list.h"
#include "storage.h"
#include "test_util.h"

static StorageResult load_text(const char *text, CardList *list, StorageReport *report){

    test_write_file(TEST_TMP_FILE, text);
    card_list_init(list);
    return storage_load(list, TEST_TMP_FILE, report);
}

static void test_roundtrip(TestStats *s){

    CardList out;
    CardList in;
    Card a = {"0042", true, "2026-11-10"};
    Card b = {"1234567890123456", false, "2026-01-31"};
    StorageReport rep = {0, 0};

    card_list_init(&out);
    card_list_append(&out, &a);
    card_list_append(&out, &b);
    CHECK(s, storage_save(&out, TEST_TMP_FILE) == STORAGE_OK);
    CHECK(s, storage_save(&out, TEST_TMP_FILE) == STORAGE_OK);

    card_list_init(&in);
    CHECK(s, storage_load(&in, TEST_TMP_FILE, &rep) == STORAGE_OK);
    CHECK(s, rep.loaded == 2 && rep.skipped == 0);
    CHECK(s, in.count == 2);
    CHECK(s, strcmp(in.items[0].number, "0042") == 0);
    CHECK(s, in.items[0].has_access);
    CHECK(s, strcmp(in.items[1].number, "1234567890123456") == 0);
    CHECK(s, !in.items[1].has_access);
    CHECK(s, strcmp(in.items[1].added_date, "2026-01-31") == 0);

    card_list_free(&in);
    card_list_free(&out);
}

static void test_save_empty_then_load(TestStats *s){

    CardList list;
    StorageReport rep = {0, 0};

    card_list_init(&list);
    CHECK(s, storage_save(&list, TEST_TMP_FILE) == STORAGE_OK);
    CHECK(s, storage_load(&list, TEST_TMP_FILE, &rep) == STORAGE_OK);
    CHECK(s, list.count == 0);
    card_list_free(&list);
}

static void test_not_found(TestStats *s){

    CardList list;

    card_list_init(&list);
    CHECK(s, storage_load(&list, "finns_inte_123.txt", NULL) == STORAGE_NOT_FOUND);
    card_list_free(&list);
}

static void test_invalid_lines(TestStats *s){

    CardList list;
    StorageReport rep = {0, 0};
    const char *text =
        "0042;1;2026-11-10\n"
        "12ab;1;2026-11-10\n"
        "0042;0;2026-11-11\n"
        "5555;7;2026-11-10\n"
        "6666;1;2026-13-01\n"
        "\n"
        "9999;1\n"
        "8888;1;2026-11-12;x\n"
        "3333;0;2026-11-12\r\n";

    CHECK(s, load_text(text, &list, &rep) == STORAGE_OK);
    CHECK(s, rep.loaded == 2);
    CHECK(s, rep.skipped == 6);
    CHECK(s, list.count == 2);
    CHECK(s, list.items[0].has_access);
    CHECK(s, strcmp(list.items[1].number, "3333") == 0);
    card_list_free(&list);
}

static void test_bom_and_bad_format(TestStats *s){

    CardList list;
    StorageReport rep = {0, 0};

    CHECK(s, load_text("\xEF\xBB\xBF" "0042;1;2026-11-10\n", &list, &rep) == STORAGE_OK);
    CHECK(s, rep.loaded == 1 && rep.skipped == 0);
    card_list_free(&list);

    CHECK(s, load_text("inte ett register\n", &list, &rep) == STORAGE_BAD_FORMAT);
    CHECK(s, list.count == 0);
    card_list_free(&list);

    CHECK(s, load_text("", &list, &rep) == STORAGE_OK);
    card_list_free(&list);
}

static void test_backup(TestStats *s){

    char buffer[64];
    char bak[64];

    test_write_file(TEST_TMP_FILE, "0042;1;2026-11-10\n");
    snprintf(bak, sizeof bak, "%s.bak", TEST_TMP_FILE);
    CHECK(s, storage_backup(TEST_TMP_FILE));
    test_read_file(bak, buffer, sizeof buffer);
    CHECK(s, strcmp(buffer, "0042;1;2026-11-10\n") == 0);
    remove(bak);
}

void test_storage(TestStats *stats){

    test_roundtrip(stats);
    test_save_empty_then_load(stats);
    test_not_found(stats);
    test_invalid_lines(stats);
    test_bom_and_bad_format(stats);
    test_backup(stats);
}
