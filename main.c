#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lcd.h"
#include "touch.h"
#include "ui.h"
#include "piano.h"
#include "album.h"
#include "shelf.h"

#define STATE_MAIN    0
#define STATE_ALBUM   1
#define STATE_PIANO   2
#define STATE_SHELF   3

static void draw_main_menu()
{
    brush_lcd(0x00000000);
    draw_bmp("piano_pic/background.bmp");
    draw_bmp("piano_pic/UI.bmp");
}

int main()
{
    open_lcd();
    init_input();

    int state = STATE_MAIN;

    struct Album album;
    album_init(&album);

    struct Piano piano;
    piano_init(&piano);

    struct Shelf shelf;
    shelf_init(&shelf);

    draw_main_menu();

    while (1)
    {
        struct input_event_data evt = Get_input();

        switch (state)
        {
        case STATE_MAIN:
            if (evt.button == APP_BTN_LEFT)
            {
                if (is_inside(evt.x, evt.y, 250, 90, 540, 160))
                {
                    state = STATE_PIANO;
                    memset(piano.key_states, 0, sizeof(piano.key_states));
                    piano_draw(&piano);
                }
                else if (is_inside(evt.x, evt.y, 260, 200, 540, 270))
                {
                    state = STATE_ALBUM;
                    album.current = 0;
                    album_draw(&album);
                }
                else if (is_inside(evt.x, evt.y, 260, 310, 535, 385))
                {
                    state = STATE_SHELF;
                    shelf.shelf_page = 0;
                    shelf.state = SHELF_STATE_SHELF;
                    shelf_draw(&shelf);
                }
            }
            break;

        case STATE_ALBUM:
            if (album_handle_event(&album, &evt) == 1)
            {
                state = STATE_MAIN;
                draw_main_menu();
            }
            break;

        case STATE_PIANO:
            if (piano_handle_event(&piano, &evt) == 1)
            {
                state = STATE_MAIN;
                memset(piano.key_states, 0, sizeof(piano.key_states));
                draw_main_menu();
            }
            break;

        case STATE_SHELF:
            if (shelf_handle_event(&shelf, &evt) == 1)
            {
                state = STATE_MAIN;
                draw_main_menu();
            }
            break;
        }
    }

    album_cleanup(&album);
    shelf_cleanup(&shelf);

    close_input();
    close_lcd();
    return 0;
}
