#ifndef ACCESS_H
#define ACCESS_H

#include <stdbool.h>
#include "card_list.h"
#include "door.h"

typedef struct {
    CardList cards;
    Door door;
    const char *data_path;
} AccessSystem;

typedef enum {
    ACCESS_GRANTED,
    ACCESS_DENIED,
    ACCESS_UNKNOWN_CARD
} AccessDecision;

AccessDecision access_check(const CardList *cards, const char *number);

LampState access_lamp(AccessDecision decision);
const char *access_message(AccessDecision decision);

AccessDecision access_scan(AccessSystem *sys, const char *number);

#endif
