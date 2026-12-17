#include <stdio.h>
#include <string.h>
#include "card.h"
#include "input.h"
#include "test_util.h"

static bool stdin_from(const char *text){

    test_write_file(TEST_TMP_FILE, text);
    return freopen(TEST_TMP_FILE, "r", stdin) != NULL;
}

static void test_card_number_lengths(TestStats *s){

    char number[CARD_NUMBER_MAX_LEN + 1];

    CHECK(s, stdin_from("0042\n"));
    CHECK(s, read_line("", number, sizeof number) == INPUT_OK);
    CHECK(s, strcmp(number, "0042") == 0);

    CHECK(s, stdin_from("1234567890123456\n"));
    CHECK(s, read_line("", number, sizeof number) == INPUT_OK);
    CHECK(s, strcmp(number, "1234567890123456") == 0);

    CHECK(s, stdin_from("12345678901234567\n0042\n"));
    CHECK(s, read_line("", number, sizeof number) == INPUT_TOO_LONG);
    CHECK(s, read_line("", number, sizeof number) == INPUT_OK);
    CHECK(s, strcmp(number, "0042") == 0);
}

static void test_read_int(TestStats *s){

    int value = 0;

    CHECK(s, stdin_from("a\n99\n\n3\n"));
    CHECK(s, read_int("", 1, 6, &value) == INPUT_OK);
    CHECK(s, value == 3);

    CHECK(s, stdin_from("1\n6\n"));
    CHECK(s, read_int("", 1, 6, &value) == INPUT_OK && value == 1);
    CHECK(s, read_int("", 1, 6, &value) == INPUT_OK && value == 6);

    CHECK(s, stdin_from("3abc\n0\n7\n2\n"));
    CHECK(s, read_int("", 1, 6, &value) == INPUT_OK && value == 2);

    CHECK(s, stdin_from(""));
    CHECK(s, read_int("", 1, 6, &value) == INPUT_EOF);
}

static void test_read_yes_no(TestStats *s){

    bool answer = false;

    CHECK(s, stdin_from("x\nja\nJ\n"));
    CHECK(s, read_yes_no("", &answer) == INPUT_OK && answer);

    CHECK(s, stdin_from("n\n"));
    CHECK(s, read_yes_no("", &answer) == INPUT_OK && !answer);

    CHECK(s, stdin_from(""));
    CHECK(s, read_yes_no("", &answer) == INPUT_EOF);
}

void test_input(TestStats *stats){

    test_card_number_lengths(stats);
    test_read_int(stats);
    test_read_yes_no(stats);
}
