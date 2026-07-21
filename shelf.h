#ifndef __SHELF_H__
#define __SHELF_H__

#include "touch.h"
#include "reader.h"

#define MAX_BOOKS 50
#define BOOK_NAME_MAX 64
#define BOOK_PATH_MAX 256
#define BOOKS_PER_PAGE 8
#define SHELF_COLS 4
#define SHELF_ROWS 2

#define SHELF_STATE_SHELF  0
#define SHELF_STATE_READER 1

struct Shelf
{
    char book_names[MAX_BOOKS][BOOK_NAME_MAX];
    char book_paths[MAX_BOOKS][BOOK_PATH_MAX];
    char cover_paths[MAX_BOOKS][BOOK_PATH_MAX];
    int book_count;
    int shelf_page;
    int state;
    struct Reader reader;
    char cur_book[128];
};

void shelf_init(struct Shelf *s);
void shelf_draw(struct Shelf *s);
int shelf_handle_event(struct Shelf *s, struct input_event_data *evt);
void shelf_cleanup(struct Shelf *s);

#endif
