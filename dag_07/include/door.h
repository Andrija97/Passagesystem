#ifndef DOOR_H
#define DOOR_H

#include <stdbool.h>

#define DOOR_SIGNAL_SECONDS 3

typedef enum {
    LAMP_OFF,
    LAMP_GREEN,
    LAMP_RED
} LampState;

typedef struct {
    LampState lamp;
    bool unlocked;
    unsigned int signal_seconds;
} Door;

void door_init(Door *door, unsigned int signal_seconds);

void door_open_remote(Door *door);

void door_signal(Door *door, LampState state, const char *message);

#endif
