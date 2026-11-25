#include <stdio.h>
#include <stdlib.h>

#include "card_list.h"

static void print_menu(void){

    printf("\n===== PASSAGESYSTEM =====\n");
    printf("1. Öppna dörren på distans\n");
    printf("2. Lista alla kort\n");
    printf("3. Lägg till kort\n");
    printf("4. Ändra behörighet\n");
    printf("5. Simulera kortskanning\n");
    printf("6. Avsluta\n");
    printf("Val: ");
}

static void add_card(CardList *cards){

    char number[CARD_NUMBER_MAX_LEN + 1];

    printf("Ange kortnummer: ");
    scanf("%16s", number);

    if (!card_list_add(cards, number, false)) {
        printf("Kunde inte lägga till kortet (minnesfel).\n");
        return;
    }
    printf("Kort %s tillagt (utan behörighet).\n", number);
}

int main(void){

    CardList cards;
    int choice = 0;
    int running = 1;

    if (!card_list_init(&cards)) {
        fprintf(stderr, "Kunde inte allokera minne för kortregistret.\n");
        return EXIT_FAILURE;
    }

    while (running) {
        print_menu();
        scanf("%d", &choice);

        switch (choice) {
        case 1:
            printf("Öppna dörren - inte implementerat ännu.\n");
            break;
        case 2:
            card_list_print(&cards);
            break;
        case 3:
            add_card(&cards);
            break;
        case 4:
            printf("Ändra behörighet - inte implementerat ännu.\n");
            break;
        case 5:
            printf("Simulera kortskanning - inte implementerat ännu.\n");
            break;
        case 6:
            running = 0;
            break;
        default:
            printf("Ogiltigt val, välj 1-6.\n");
            break;
        }
    }

    card_list_free(&cards);
    printf("Programmet avslutas.\n");
    return EXIT_SUCCESS;
}
