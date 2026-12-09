#include "card_list.h"
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

bool card_list_init(CardList *list){

    list->count = 0;
    list->items = malloc(CARD_LIST_START_CAPACITY * sizeof(Card));
    if (list->items == NULL) {
        list->capacity = 0;
        return false;
    }
    list->capacity = CARD_LIST_START_CAPACITY;
    return true;
}

void card_list_free(CardList *list){

    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

static void get_today(char *buffer, size_t size){

    time_t now = time(NULL);
    struct tm *local = localtime(&now);

    if (local == NULL || strftime(buffer, size, "%Y-%m-%d", local) == 0) {
        snprintf(buffer, size, "0000-00-00");
    }
}


static bool ensure_capacity(CardList *list){

    size_t new_capacity;
    Card *new_items;

    if (list->count < list->capacity) {
        return true;
    }

    if (list->capacity == 0) {
        new_capacity = CARD_LIST_START_CAPACITY;
    } else if (list->capacity > SIZE_MAX / 2 / sizeof(Card)) {
        return false;
    } else {
        new_capacity = list->capacity * 2;
    }

    new_items = realloc(list->items, new_capacity * sizeof(Card));
    if (new_items == NULL) {
        return false;
    }

    list->items = new_items;
    list->capacity = new_capacity;
    return true;
}

bool card_list_append(CardList *list, const Card *card){

    if (!ensure_capacity(list)) {
        return false;
    }
    list->items[list->count] = *card;
    list->count++;
    return true;
}

bool card_list_add(CardList *list, const char *number, bool has_access){

    Card card;

    strncpy(card.number, number, CARD_NUMBER_MAX_LEN);
    card.number[CARD_NUMBER_MAX_LEN] = '\0';
    card.has_access = has_access;
    get_today(card.added_date, sizeof card.added_date);
    return card_list_append(list, &card);
}

void card_list_print(const CardList *list){

    if (list->count == 0) {
        printf("Inga kort registrerade.\n");
        return;
    }

    printf("%-18s %-12s %s\n", "Kortnummer", "Behörighet", "Tillagd");
    for (size_t i = 0; i < list->count; i++) {
        printf("%-18s %-12s %s\n",
               list->items[i].number,
               list->items[i].has_access ? "Ja" : "Nej",
               list->items[i].added_date);
    }
    printf("Totalt %zu kort.\n", list->count);
}

Card *card_list_find(const CardList *list, const char *number){

    for (size_t i = 0; i < list->count; i++) {
        if (strcmp(list->items[i].number, number) == 0) {
            return &list->items[i];
        }
    }
    return NULL;
}

bool card_number_is_valid(const char *number){

    size_t len = strlen(number);

    if (len < CARD_NUMBER_MIN_LEN || len > CARD_NUMBER_MAX_LEN) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        if (!isdigit((unsigned char)number[i])) {
            return false;
        }
    }
    return true;
}
