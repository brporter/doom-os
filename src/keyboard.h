#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

#define KEY_BUFFER_SIZE 128

typedef struct {
    uint8_t key;
    uint8_t pressed;  /* 1 = pressed, 0 = released */
} key_event_t;

void keyboard_init(void);
int keyboard_get_event(key_event_t *event);

#endif
