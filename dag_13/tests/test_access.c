#include <string.h>
#include "access.h"
#include "test_util.h"

static void test_access_decisions(TestStats *s){

    CardList list;

    CHECK(s, card_list_init(&list));
    CHECK(s, card_list_add(&list, "0042", true));
    CHECK(s, card_list_add(&list, "1111", false));

    CHECK(s, access_check(&list, "0042") == ACCESS_GRANTED);
    CHECK(s, access_check(&list, "1111") == ACCESS_DENIED);
    CHECK(s, access_check(&list, "9999") == ACCESS_UNKNOWN_CARD);
    CHECK(s, access_check(&list, "42") == ACCESS_UNKNOWN_CARD);

    CHECK(s, access_lamp(ACCESS_GRANTED) == LAMP_GREEN);
    CHECK(s, access_lamp(ACCESS_DENIED) == LAMP_RED);
    CHECK(s, access_lamp(ACCESS_UNKNOWN_CARD) == LAMP_RED);
    CHECK(s, strstr(access_message(ACCESS_UNKNOWN_CARD), "OKÄNT KORT") != NULL);

    card_list_free(&list);
}

static void test_access_after_change(TestStats *s){

    CardList list;

    CHECK(s, card_list_init(&list));
    CHECK(s, card_list_add(&list, "0042", true));
    card_list_find(&list, "0042")->has_access = false;
    CHECK(s, access_check(&list, "0042") == ACCESS_DENIED);
    card_list_find(&list, "0042")->has_access = true;
    CHECK(s, access_check(&list, "0042") == ACCESS_GRANTED);
    CHECK(s, list.count == 1);
    card_list_free(&list);
}

static void test_access_scan_door(TestStats *s){

    AccessSystem sys;

    CHECK(s, card_list_init(&sys.cards));
    CHECK(s, card_list_add(&sys.cards, "0042", true));
    door_init(&sys.door, 0);
    sys.data_path = TEST_TMP_FILE;

    CHECK(s, access_scan(&sys, "0042") == ACCESS_GRANTED);
    CHECK(s, sys.door.lamp == LAMP_OFF);
    CHECK(s, !sys.door.unlocked);
    CHECK(s, access_scan(&sys, "9999") == ACCESS_UNKNOWN_CARD);
    CHECK(s, sys.door.lamp == LAMP_OFF);

    card_list_free(&sys.cards);
}

void test_access(TestStats *stats){

    test_access_decisions(stats);
    test_access_after_change(stats);
    test_access_scan_door(stats);
}
