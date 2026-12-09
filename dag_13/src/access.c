#include "access.h"

AccessDecision access_check(const CardList *cards, const char *number){

    const Card *card = card_list_find(cards, number);

    if (card == NULL) {
        return ACCESS_UNKNOWN_CARD;
    }
    return card->has_access ? ACCESS_GRANTED : ACCESS_DENIED;
}

LampState access_lamp(AccessDecision decision){

    return (decision == ACCESS_GRANTED) ? LAMP_GREEN : LAMP_RED;
}

const char *access_message(AccessDecision decision){

    switch (decision) {
    case ACCESS_GRANTED:
        return "Åtkomst beviljad - dörren är upplåst.";
    case ACCESS_DENIED:
        return "Åtkomst nekad - kortet saknar behörighet.";
    case ACCESS_UNKNOWN_CARD:
    default:
        return "OKÄNT KORT - kortet finns inte i registret.";
    }
}

AccessDecision access_scan(AccessSystem *sys, const char *number){

    AccessDecision decision = access_check(&sys->cards, number);

    door_signal(&sys->door, access_lamp(decision), access_message(decision));
    return decision;
}
