#ifndef CARD_H
#define CARD_H

#include <stdbool.h>

#define CARD_NUMBER_MIN_LEN 4
#define CARD_NUMBER_MAX_LEN 16

#define DATE_LEN 11

typedef struct {
    char number[CARD_NUMBER_MAX_LEN + 1];
    bool has_access;
    char added_date[DATE_LEN];
} Card;

#endif
