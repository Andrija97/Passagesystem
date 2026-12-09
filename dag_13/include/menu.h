#ifndef MENU_H
#define MENU_H
#include "access.h"


typedef enum {
    MENU_OPEN_DOOR = 1,
    MENU_LIST_CARDS,
    MENU_ADD_CARD,
    MENU_CHANGE_ACCESS,
    MENU_SCAN_CARD,
    MENU_QUIT,
    MENU_COUNT = MENU_QUIT
} MenuChoice;


void menu_run(AccessSystem *sys);

#endif
