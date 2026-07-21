#ifndef __INPUT_H__
#define __INPUT_H__

/* 应用层按钮类型（不和 linux/input.h 的 BTN_* 冲突） */
#define APP_BTN_NONE   0
#define APP_BTN_LEFT   1
#define APP_BTN_RIGHT  2

struct pos
{
	int x;
	int y;
};

/* 输入事件：包含坐标和按钮类型 */
struct input_event_data
{
	int x;
	int y;
	int button;  /* APP_BTN_NONE / APP_BTN_LEFT / APP_BTN_RIGHT */
};

struct pos Get_pos();
struct input_event_data Get_input();
void init_input();
void close_input();

#endif
