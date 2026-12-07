#ifndef CARD_LIST_H
#define CARD_LIST_H

#include <stdbool.h>
#include <stddef.h>
#include "card.h"

#define CARD_LIST_START_CAPACITY 4

typedef struct {
    Card *items;
    size_t count;
    size_t capacity;
} CardList;

bool card_list_init(CardList *list);

void card_list_free(CardList *list);

bool card_list_add(CardList *list, const char *number, bool has_access);

bool card_list_append(CardList *list, const Card *card);

void card_list_print(const CardList *list);

Card *card_list_find(const CardList *list, const char *number);

bool card_number_is_valid(const char *number);

#endif
