#include <stdio.h>
#include <stdlib.h>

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

int main(void){

    int choice = 0;
    int running = 1;

    while (running) {
        print_menu();
        scanf("%d", &choice);

        switch (choice) {
        case 1:
            printf("Öppna dörren - inte implementerat ännu.\n");
            break;
        case 2:
            printf("Lista kort - inte implementerat ännu.\n");
            break;
        case 3:
            printf("Lägg till kort - inte implementerat ännu.\n");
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

    printf("Programmet avslutas.\n");
    return EXIT_SUCCESS;
}
