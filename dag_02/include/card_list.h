#ifndef CARD_LIST_H
#define CARD_LIST_H
#define CARD_LIST_START_CAPACITY 4
#include <stdbool.h>
#include <stddef.h>
#include "card.h"


typedef struct {
    Card *items;
    size_t count;
    size_t capacity;
} CardList;


bool card_list_init(CardList *list);


void card_list_free(CardList *list);


bool card_list_add(CardList *list, const char *number, bool has_access);


void card_list_print(const CardList *list);

#endif
