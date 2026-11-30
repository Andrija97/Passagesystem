#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "card_list.h"
#include "door.h"
#include "input.h"

typedef struct {
    CardList cards;
    Door door;
} AccessSystem;

static void setup_console(void){

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

static void print_menu(void){

    printf("\n===== PASSAGESYSTEM =====\n");
    printf("1. Öppna dörren på distans\n");
    printf("2. Lista alla kort\n");
    printf("3. Lägg till kort\n");
    printf("4. Ändra behörighet\n");
    printf("5. Simulera kortskanning\n");
    printf("6. Avsluta\n");
}

static void add_card(CardList *cards){

    char number[CARD_NUMBER_MAX_LEN + 1];
    bool has_access;

    if (read_line("Ange kortnummer (4-16 siffror): ", number, sizeof number) != 0) {
        return;
    }
    if (!card_number_is_valid(number)) {
        printf("Ogiltigt kortnummer. Ange %d-%d siffror.\n",
               CARD_NUMBER_MIN_LEN, CARD_NUMBER_MAX_LEN);
        return;
    }
    if (card_list_find(cards, number) != NULL) {
        printf("Kort %s finns redan i registret.\n", number);
        return;
    }
    read_yes_no("Ska kortet ha behörighet direkt? (j/n): ", &has_access);

    if (!card_list_add(cards, number, has_access)) {
        printf("Kunde inte lägga till kortet (minnesfel).\n");
        return;
    }
    printf("Kort %s tillagt %s behörighet.\n", number, has_access ? "med" : "utan");
}

static void change_access(CardList *cards){

    char number[CARD_NUMBER_MAX_LEN + 1];
    bool has_access;
    Card *card;

    if (read_line("Ange kortnummer: ", number, sizeof number) != 0) {
        return;
    }
    card = card_list_find(cards, number);
    if (card == NULL) {
        printf("Kort %s finns inte i registret.\n", number);
        return;
    }

    printf("Kort %s har för närvarande %s.\n", card->number,
           card->has_access ? "BEHÖRIGHET" : "INGEN behörighet");
    read_yes_no("Ska kortet ha behörighet? (j/n): ", &has_access);

    card->has_access = has_access;
    printf("Behörigheten för kort %s är nu %s.\n", card->number,
           has_access ? "beviljad" : "återkallad");
}

static void simulate_scan(AccessSystem *sys){

    char number[CARD_NUMBER_MAX_LEN + 1];
    const Card *card;

    if (read_line("Dra kortet (ange kortnummer): ", number, sizeof number) != 0) {
        return;
    }
    if (number[0] == '\0') {
        printf("Inget kortnummer angivet.\n");
        return;
    }

    card = card_list_find(&sys->cards, number);
    if (card == NULL) {
        door_signal(&sys->door, LAMP_RED, "OKÄNT KORT - kortet finns inte i registret.");
    } else if (card->has_access) {
        door_signal(&sys->door, LAMP_GREEN, "Åtkomst beviljad - dörren är upplåst.");
    } else {
        door_signal(&sys->door, LAMP_RED, "Åtkomst nekad - kortet saknar behörighet.");
    }
}

int main(void){

    AccessSystem sys;
    int choice = 0;
    int running = 1;

    setup_console();

    door_init(&sys.door, DOOR_SIGNAL_SECONDS);

    if (!card_list_init(&sys.cards)) {
        fprintf(stderr, "Kunde inte allokera minne för kortregistret.\n");
        return EXIT_FAILURE;
    }

    while (running) {
        print_menu();
        read_int("Val: ", 1, 6, &choice);

        switch (choice) {
        case 1:
            door_open_remote(&sys.door);
            break;
        case 2:
            card_list_print(&sys.cards);
            break;
        case 3:
            add_card(&sys.cards);
            break;
        case 4:
            change_access(&sys.cards);
            break;
        case 5:
            simulate_scan(&sys);
            break;
        case 6:
            running = 0;
            break;
        default:
            break;
        }
    }

    card_list_free(&sys.cards);
    printf("Programmet avslutas.\n");
    return EXIT_SUCCESS;
}
