#ifndef __ALBUM_H__
#define __ALBUM_H__

#include "touch.h"

#define MAX_ALBUM_IMAGES 64

struct Album
{
    char *images[MAX_ALBUM_IMAGES];
    int count;
    int current;
};

void album_init(struct Album *a);
void album_draw(struct Album *a);
int album_handle_event(struct Album *a, struct input_event_data *evt);
void album_cleanup(struct Album *a);

#endif
