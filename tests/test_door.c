#include "door.h"
#include "test_util.h"

static void test_door_defaults(TestStats *s){

    Door door;

    CHECK(s, DOOR_SIGNAL_SECONDS == 3);
    door_init(&door, DOOR_SIGNAL_SECONDS);
    CHECK(s, door.lamp == LAMP_OFF);
    CHECK(s, !door.unlocked);
    CHECK(s, door.signal_seconds == 3);
}

static void test_door_open_remote(TestStats *s){

    Door door;

    door_init(&door, 0);
    door_open_remote(&door);
    CHECK(s, door.lamp == LAMP_OFF);
    CHECK(s, !door.unlocked);

    door_signal(&door, LAMP_RED, "test");
    CHECK(s, door.lamp == LAMP_OFF);
    CHECK(s, !door.unlocked);
}

void test_door(TestStats *stats){

    test_door_defaults(stats);
    test_door_open_remote(stats);
}
