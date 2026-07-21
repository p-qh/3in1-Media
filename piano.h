#ifndef __PIANO_H__
#define __PIANO_H__

#include "touch.h"

#define PIANO_KEYS 12

struct Piano
{
    int key_states[PIANO_KEYS];
    int key_x[PIANO_KEYS];
    int key_y;
    int key_w;
    int key_h;
};

void piano_init(struct Piano *p);
void piano_draw(struct Piano *p);
int piano_handle_event(struct Piano *p, struct input_event_data *evt);

#endif
