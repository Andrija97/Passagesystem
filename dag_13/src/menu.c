#include "menu.h"
#include <stdio.h>
#include "input.h"
#include "storage.h"

static void print_menu(void){

    printf("\n===== PASSAGESYSTEM =====\n");
    printf("%d. Öppna dörren på distans\n", MENU_OPEN_DOOR);
    printf("%d. Lista alla kort\n", MENU_LIST_CARDS);
    printf("%d. Lägg till kort\n", MENU_ADD_CARD);
    printf("%d. Ändra behörighet\n", MENU_CHANGE_ACCESS);
    printf("%d. Simulera kortskanning\n", MENU_SCAN_CARD);
    printf("%d. Avsluta\n", MENU_QUIT);
}

static void save_cards(const AccessSystem *sys){

    StorageResult result = storage_save(&sys->cards, sys->data_path);

    if (result != STORAGE_OK) {
        printf("VARNING: Kunde inte spara till %s (%s). Ändringen finns bara i minnet.\n",
               sys->data_path, storage_result_text(result));
    }
}


static bool read_card_number(const char *prompt, char *number, size_t size){

    InputResult result = read_line(prompt, number, size);

    if (result == INPUT_TOO_LONG) {
        printf("För långt kortnummer. Ange högst %d siffror.\n", CARD_NUMBER_MAX_LEN);
        return false;
    }
    return result == INPUT_OK;
}

static bool cmd_add_card(CardList *cards){

    char number[CARD_NUMBER_MAX_LEN + 1];
    bool has_access;

    if (!read_card_number("Ange kortnummer (4-16 siffror): ", number, sizeof number)) {
        return false;
    }
    if (!card_number_is_valid(number)) {
        printf("Ogiltigt kortnummer. Ange %d-%d siffror.\n",
               CARD_NUMBER_MIN_LEN, CARD_NUMBER_MAX_LEN);
        return false;
    }
    if (card_list_find(cards, number) != NULL) {
        printf("Kort %s finns redan i registret.\n", number);
        return false;
    }
    if (read_yes_no("Ska kortet ha behörighet direkt? (j/n): ", &has_access) != INPUT_OK) {
        return false;
    }
    if (!card_list_add(cards, number, has_access)) {
        printf("Kunde inte lägga till kortet (minnesfel).\n");
        return false;
    }
    printf("Kort %s tillagt %s behörighet.\n", number, has_access ? "med" : "utan");
    return true;
}

static bool cmd_change_access(CardList *cards){

    char number[CARD_NUMBER_MAX_LEN + 1];
    bool has_access;
    Card *card;

    if (!read_card_number("Ange kortnummer: ", number, sizeof number)) {
        return false;
    }
    card = card_list_find(cards, number);
    if (card == NULL) {
        printf("Kort %s finns inte i registret.\n", number);
        return false;
    }

    printf("Kort %s har för närvarande %s.\n", card->number,
           card->has_access ? "BEHÖRIGHET" : "INGEN behörighet");
    if (read_yes_no("Ska kortet ha behörighet? (j/n): ", &has_access) != INPUT_OK) {
        return false;
    }
    if (card->has_access == has_access) {
        printf("Ingen ändring - kortet har redan den behörigheten.\n");
        return false;
    }

    card->has_access = has_access;
    printf("Behörigheten för kort %s är nu %s.\n", card->number,
           has_access ? "beviljad" : "återkallad");
    return true;
}

static void cmd_scan_card(AccessSystem *sys){

    char number[CARD_NUMBER_MAX_LEN + 1];

    if (!read_card_number("Dra kortet (ange kortnummer): ", number, sizeof number)) {
        return;
    }
    if (number[0] == '\0') {
        printf("Inget kortnummer angivet.\n");
        return;
    }
    access_scan(sys, number);
}

void menu_run(AccessSystem *sys){

    int choice = 0;
    bool running = true;

    while (running) {
        print_menu();
        if (read_int("Val: ", 1, MENU_COUNT, &choice) == INPUT_EOF) {
            printf("\nInmatningen tog slut.\n");
            break;
        }

        switch ((MenuChoice)choice) {
        case MENU_OPEN_DOOR:
            door_open_remote(&sys->door);
            break;
        case MENU_LIST_CARDS:
            card_list_print(&sys->cards);
            break;
        case MENU_ADD_CARD:
            if (cmd_add_card(&sys->cards)) {
                save_cards(sys);
            }
            break;
        case MENU_CHANGE_ACCESS:
            if (cmd_change_access(&sys->cards)) {
                save_cards(sys);
            }
            break;
        case MENU_SCAN_CARD:
            cmd_scan_card(sys);
            break;
        case MENU_QUIT:
            running = false;
            break;
        }
    }
}
