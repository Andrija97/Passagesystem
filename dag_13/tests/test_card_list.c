#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "card_list.h"
#include "test_util.h"

static void test_number_validation(TestStats *s){

    CHECK(s, !card_number_is_valid(""));
    CHECK(s, !card_number_is_valid("123"));
    CHECK(s, card_number_is_valid("0042"));
    CHECK(s, card_number_is_valid("1234567890123456"));
    CHECK(s, !card_number_is_valid("12345678901234567"));
    CHECK(s, !card_number_is_valid("12ab"));
    CHECK(s, !card_number_is_valid(" 0042"));
    CHECK(s, !card_number_is_valid("-123"));
    CHECK(s, !card_number_is_valid("\xC3\xA5\xC3\xA4\xC3\xB6" "1"));
}

static void test_add_find_grow(TestStats *s){

    CardList list;
    char number[8];
    bool all_added = true;

    CHECK(s, card_list_init(&list));
    CHECK(s, list.count == 0);
    CHECK(s, list.capacity == CARD_LIST_START_CAPACITY);

    for (int i = 0; i < 10; i++) {
        snprintf(number, sizeof number, "%04d", i);
        all_added = all_added && card_list_add(&list, number, i % 2 == 0);
    }
    CHECK(s, all_added);
    CHECK(s, list.count == 10);
    CHECK(s, list.capacity == 16);

    CHECK(s, card_list_find(&list, "0000") != NULL);
    CHECK(s, card_list_find(&list, "0000")->has_access);
    CHECK(s, card_list_find(&list, "0009") != NULL);
    CHECK(s, !card_list_find(&list, "0009")->has_access);
    CHECK(s, strlen(card_list_find(&list, "0003")->added_date) == 10);
    CHECK(s, card_list_find(&list, "9999") == NULL);
    CHECK(s, card_list_find(&list, "000") == NULL);

    card_list_free(&list);
    CHECK(s, list.items == NULL);
    CHECK(s, list.count == 0);
}

static void test_find_in_empty(TestStats *s){

    CardList list;

    CHECK(s, card_list_init(&list));
    CHECK(s, card_list_find(&list, "0042") == NULL);
    card_list_free(&list);
}


static void test_grow_failure_keeps_list(TestStats *s){

    CardList list;
    Card *old_items;
    size_t real_count;
    size_t real_capacity;

    CHECK(s, card_list_init(&list));
    CHECK(s, card_list_add(&list, "0042", true));
    old_items = list.items;
    real_count = list.count;
    real_capacity = list.capacity;

    list.capacity = SIZE_MAX / sizeof(Card);
    list.count = list.capacity;

    CHECK(s, !card_list_add(&list, "1111", true));
    CHECK(s, list.items == old_items);
    CHECK(s, list.capacity == SIZE_MAX / sizeof(Card));

    list.count = real_count;
    list.capacity = real_capacity;
    CHECK(s, strcmp(list.items[0].number, "0042") == 0);
    card_list_free(&list);
}


static void test_grow_size_overflow(TestStats *s){

    CardList list;
    Card *old_items;
    size_t real_capacity;
    size_t huge = SIZE_MAX / 2 / sizeof(Card) + 1;

    CHECK(s, card_list_init(&list));
    old_items = list.items;
    real_capacity = list.capacity;

    list.capacity = huge;
    list.count = huge;
    CHECK(s, !card_list_add(&list, "1111", true));
    CHECK(s, list.items == old_items);
    CHECK(s, list.capacity == huge);

    list.count = 0;
    list.capacity = real_capacity;
    card_list_free(&list);
}

static void test_append_keeps_date(TestStats *s){

    CardList list;
    Card card = {"0042", true, "2020-01-31"};

    CHECK(s, card_list_init(&list));
    CHECK(s, card_list_append(&list, &card));
    CHECK(s, strcmp(list.items[0].added_date, "2020-01-31") == 0);
    card_list_free(&list);
}

void test_card_list(TestStats *stats){

    test_number_validation(stats);
    test_add_find_grow(stats);
    test_find_in_empty(stats);
    test_grow_failure_keeps_list(stats);
    test_grow_size_overflow(stats);
    test_append_keeps_date(stats);
}
