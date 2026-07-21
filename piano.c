#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "piano.h"
#include "lcd.h"
#include "ui.h"

static char *piano_notes[] = {
    "piano_notes/d1.mp3",
    "piano_notes/d2.mp3",
    "piano_notes/d3.mp3",
    "piano_notes/d4.mp3",
    "piano_notes/d5.mp3",
    "piano_notes/d6.mp3",
    "piano_notes/d7.mp3",
    "piano_notes/d8.mp3",
    "piano_notes/d9.mp3",
    "piano_notes/d10.mp3",
    "piano_notes/d11.mp3",
    "piano_notes/d12.mp3"
};

static void play_audio(char *filename)
{
    char cmd[512];
    snprintf(cmd, sizeof(cmd),
        "mpg123 -q \"%s\" &>/dev/null || madplay -q \"%s\" &>/dev/null &",
        filename, filename);
    system(cmd);
}

void piano_init(struct Piano *p)
{
    memset(p->key_states, 0, sizeof(p->key_states));
    get_bmp_size("piano_pic/key_off.bmp", &p->key_w, &p->key_h);
    int total_gap = LCD_WIDTH - PIANO_KEYS * p->key_w;
    int gap = total_gap / (PIANO_KEYS - 1);
    for (int i = 0; i < PIANO_KEYS; i++)
        p->key_x[i] = i * (p->key_w + gap);

    int bar_h, tmp_w;
    get_bmp_size("piano_pic/bar.bmp", &tmp_w, &bar_h);
    int logo_w, logo_h;
    get_bmp_size("piano_pic/logo.bmp", &logo_w, &logo_h);
    int available_h = (LCD_HEIGHT - logo_h) - bar_h;
    p->key_y = bar_h + (available_h - p->key_h) / 2;
}

void piano_draw(struct Piano *p)
{
    brush_lcd(0x00000000);
    draw_bmp("piano_pic/bar.bmp");
    int logo_w, logo_h;
    get_bmp_size("piano_pic/logo.bmp", &logo_w, &logo_h);
    draw_bmp_at("piano_pic/logo.bmp", 0, LCD_HEIGHT - logo_h);
    for (int i = 0; i < PIANO_KEYS; i++)
    {
        if (p->key_states[i])
            draw_bmp_at("piano_pic/key_on.bmp", p->key_x[i], p->key_y);
        else
            draw_bmp_at("piano_pic/key_off.bmp", p->key_x[i], p->key_y);
    }
    draw_back_button(LCD_WIDTH - 100, LCD_HEIGHT - 60, 80, 40, 0x000000);
}

int piano_handle_event(struct Piano *p, struct input_event_data *evt)
{
    if (evt->button == APP_BTN_LEFT)
    {
        if (is_inside(evt->x, evt->y,
            LCD_WIDTH - 100, LCD_HEIGHT - 60,
            LCD_WIDTH - 100 + 80, LCD_HEIGHT - 60 + 40))
        {
            return 1;
        }

        for (int i = 0; i < PIANO_KEYS; i++)
        {
            if (is_inside(evt->x, evt->y,
                p->key_x[i], p->key_y,
                p->key_x[i] + p->key_w - 1, p->key_y + p->key_h - 1))
            {
                draw_bmp_at("piano_pic/key_on.bmp", p->key_x[i], p->key_y);
                play_audio(piano_notes[i]);
                usleep(200000);
                draw_bmp_at("piano_pic/key_off.bmp", p->key_x[i], p->key_y);
                break;
            }
        }
    }
    return 0;
}
