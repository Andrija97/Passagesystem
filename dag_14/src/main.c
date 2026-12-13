#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "access.h"
#include "menu.h"
#include "storage.h"

static void setup_console(void){

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

static bool load_cards(AccessSystem *sys){

    StorageReport report = {0, 0};
    StorageResult result = storage_load(&sys->cards, sys->data_path, &report);

    switch (result) {
    case STORAGE_OK:
        printf("Kortregister: %s (%zu kort inlästa)\n", sys->data_path, report.loaded);
        if (report.skipped > 0) {
            printf("VARNING: %zu felaktiga rader hoppades över (se ovan).\n", report.skipped);
            if (storage_backup(sys->data_path)) {
                printf("Originalfilen har sparats som %s.bak.\n", sys->data_path);
            } else {
                printf("VARNING: Kunde inte skapa säkerhetskopia av %s.\n", sys->data_path);
            }
        }
        return true;
    case STORAGE_NOT_FOUND:
        printf("Kortregister: %s (ny fil skapas när första kortet läggs till)\n",
               sys->data_path);
        return true;
    case STORAGE_BAD_FORMAT:
        fprintf(stderr, "%s innehåller inga giltiga kort. Är det rätt fil?\n"
                        "Programmet avslutas för att inte skriva över filen.\n",
                sys->data_path);
        return false;
    default:
        fprintf(stderr, "Kunde inte läsa %s: %s.\n", sys->data_path,
                storage_result_text(result));
        return false;
    }
}

int main(int argc, char *argv[]){

    AccessSystem sys;

    setup_console();

    sys.data_path = (argc > 1) ? argv[1] : STORAGE_DEFAULT_PATH;
    door_init(&sys.door, DOOR_SIGNAL_SECONDS);

    if (!card_list_init(&sys.cards)) {
        fprintf(stderr, "Kunde inte allokera minne för kortregistret.\n");
        return EXIT_FAILURE;
    }
    if (!load_cards(&sys)) {
        card_list_free(&sys.cards);
        return EXIT_FAILURE;
    }

    menu_run(&sys);

    card_list_free(&sys.cards);
    printf("Programmet avslutas.\n");
    return EXIT_SUCCESS;
}
