#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include "album.h"
#include "lcd.h"
#include "ui.h"

static int load_album_images(char *images[], int max_count)
{
    int count = 0;
    DIR *dir = opendir("pic");
    if (dir == NULL)
    {
        perror("opendir pic error");
        return 0;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && count < max_count)
    {
        char *name = entry->d_name;
        int len = strlen(name);
        if (len > 4 && strcasecmp(name + len - 4, ".bmp") == 0)
        {
            char *path = (char *)malloc(len + 8);
            if (path == NULL) continue;
            snprintf(path, len + 8, "pic/%s", name);
            images[count++] = path;
        }
    }
    closedir(dir);
    return count;
}

void album_init(struct Album *a)
{
    a->count = load_album_images(a->images, MAX_ALBUM_IMAGES);
    a->current = 0;
    if (a->count == 0)
        printf("Warning: No BMP images found in pic/\n");
}

void album_draw(struct Album *a)
{
    if (a->count <= 0) return;
    brush_lcd(0x00000000);
    draw_bmp(a->images[a->current]);
    draw_back_button(LCD_WIDTH - 100, LCD_HEIGHT - 60, 80, 40, COLOR_BAR);
}

int album_handle_event(struct Album *a, struct input_event_data *evt)
{
    if (a->count == 0)
    {
        if (evt->button == APP_BTN_LEFT)
            return 1;
        return 0;
    }

    if (evt->button == APP_BTN_LEFT)
    {
        if (is_inside(evt->x, evt->y,
            LCD_WIDTH - 100, LCD_HEIGHT - 60,
            LCD_WIDTH - 100 + 80, LCD_HEIGHT - 60 + 40))
        {
            return 1;
        }

        a->current = (a->current + 1) % a->count;
        album_draw(a);
        return 0;
    }
    return 0;
}

void album_cleanup(struct Album *a)
{
    for (int i = 0; i < a->count; i++)
    {
        if (a->images[i])
            free(a->images[i]);
    }
    a->count = 0;
}
