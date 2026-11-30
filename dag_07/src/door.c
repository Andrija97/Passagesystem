#define _POSIX_C_SOURCE 200809L

#include "door.h"

#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

static void sleep_seconds(unsigned int seconds){

#ifdef _WIN32
    Sleep(seconds * 1000u);
#else
    struct timespec ts;
    ts.tv_sec = (time_t)seconds;
    ts.tv_nsec = 0;
    nanosleep(&ts, NULL);
#endif
}

static const char *lamp_text(LampState state){

    switch (state) {
    case LAMP_GREEN:
        return "GRÖN";
    case LAMP_RED:
        return "RÖD";
    case LAMP_OFF:
    default:
        return "SLÄCKT";
    }
}

static void set_lamp(Door *door, LampState state){

    door->lamp = state;
    printf("[LAMPA: %s] ", lamp_text(state));
}

void door_init(Door *door, unsigned int signal_seconds){

    door->lamp = LAMP_OFF;
    door->unlocked = false;
    door->signal_seconds = signal_seconds;
}

void door_signal(Door *door, LampState state, const char *message){

    set_lamp(door, state);
    door->unlocked = (state == LAMP_GREEN);
    printf("%s\n", message);

    fflush(stdout);

    sleep_seconds(door->signal_seconds);

    door->unlocked = false;
    set_lamp(door, LAMP_OFF);
    printf("\n");
}

void door_open_remote(Door *door){

    door_signal(door, LAMP_GREEN, "Dörren är upplåst (fjärröppning).");
}
