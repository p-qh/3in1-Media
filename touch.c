#include "touch.h"
#include "lcd.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <linux/input.h>

/* LCD模拟器位置设备（窗口内相对坐标） */
static int pos_fd = -1;
/* 真实鼠标设备（仅用于检测 BTN_LEFT / BTN_RIGHT），可能为 -1 */
static int btn_fd = -1;

void init_input()
{
	/* 位置设备：/dev/ubuntu_event，提供 LCD 窗口内的坐标 */
	pos_fd = open("/dev/ubuntu_event", O_RDWR);
	if (pos_fd == -1)
	{
		perror("open /dev/ubuntu_event");
	}
	else
	{
		/* /dev/ubuntu_event 已打开 */
	}

	/* 扫描 /dev/input/event0~event5 寻找鼠标设备（用于区分左右键） */
	for (int i = 0; i < 6; i++)
	{
		char path[64];
		sprintf(path, "/dev/input/event%d", i);
		int fd = open(path, O_RDONLY);
		if (fd == -1)
			continue;

		char name[256] = {0};
		if (ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) == -1)
		{
			close(fd);
			continue;
		}

		if (strstr(name, "Mouse") || strstr(name, "mouse"))
		{
			btn_fd = fd;
			return;  /* 找到即停止 */
		}
		close(fd);
	}

	btn_fd = -1;
}

void close_input()
{
	if (pos_fd != -1) { close(pos_fd); pos_fd = -1; }
	if (btn_fd != -1) { close(btn_fd); btn_fd = -1; }
}

struct pos Get_pos()
{
	struct pos p = {-1, -1};
	if (pos_fd == -1) return p;

	struct input_event ev;
	int flag = 0;

	while (1)
	{
		if (read(pos_fd, &ev, sizeof(ev)) < (ssize_t)sizeof(ev))
			continue;

		if (ev.type == EV_ABS && ev.code == ABS_X)
		{
			flag = 1;
			p.x = ev.value;
		}
		else if (ev.type == EV_ABS && ev.code == ABS_Y)
		{
			p.y = ev.value;
			if (flag)
			{
				flag = 0;
				break;
			}
		}
	}
	return p;
}

/* 获取一次有效点击：
 *   - 以坐标事件（X+Y 到齐）为触发点，保证坐标是最新的
 *   - 仅在按键按下的上升沿后返回一次点击事件
 *   - 每次按下只返回一次，释放后可再次点击
 *   - 坐标来自 /dev/ubuntu_event，按键可来自两个设备之一
 */
struct input_event_data Get_input()
{
	struct input_event_data evt = {-1, -1, APP_BTN_NONE};
	if (pos_fd == -1)
		return evt;

	static int cur_x = -1, cur_y = -1;
	static int got_x = 0, got_y = 0;
	static int btn_pressed = 0;
	static int wait_for_coord = 0;
	static int pending_btn = APP_BTN_NONE;

	struct input_event ev;
	int maxfd = pos_fd;
	if (btn_fd > maxfd) maxfd = btn_fd;

	while (1)
	{
		fd_set rfds;
		FD_ZERO(&rfds);
		FD_SET(pos_fd, &rfds);
		if (btn_fd != -1)
			FD_SET(btn_fd, &rfds);

		int ret = select(maxfd + 1, &rfds, NULL, NULL, NULL);
		if (ret <= 0) continue;

		/* 读取真实鼠标设备：仅用于检测按键状态 */
		if (btn_fd != -1 && FD_ISSET(btn_fd, &rfds))
		{
			if (read(btn_fd, &ev, sizeof(ev)) == sizeof(ev))
			{
				if (ev.type == EV_KEY)
				{
					if (ev.value == 1 && !btn_pressed)
					{
						btn_pressed = 1;
						wait_for_coord = 1;
						pending_btn = (ev.code == BTN_RIGHT) ? APP_BTN_RIGHT : APP_BTN_LEFT;
					}
					else if (ev.value == 0)
					{
						btn_pressed = 0;
						wait_for_coord = 0;
						pending_btn = APP_BTN_NONE;
					}
				}
			}
		}

		/* 读取位置设备：更新坐标，坐标到齐时若有待返回的点击则返回 */
		if (FD_ISSET(pos_fd, &rfds))
		{
			if (read(pos_fd, &ev, sizeof(ev)) == sizeof(ev))
			{
				if (ev.type == EV_ABS && ev.code == ABS_X)
				{
					cur_x = ev.value;
					got_x = 1;
				}
				else if (ev.type == EV_ABS && ev.code == ABS_Y)
				{
					cur_y = ev.value;
					got_y = 1;
				}
				else if (ev.type == EV_KEY)
				{
					if (ev.value == 1 && !btn_pressed)
					{
						btn_pressed = 1;
						wait_for_coord = 1;
						pending_btn = (ev.code == BTN_RIGHT) ? APP_BTN_RIGHT : APP_BTN_LEFT;
					}
					else if (ev.value == 0)
					{
						btn_pressed = 0;
						wait_for_coord = 0;
						pending_btn = APP_BTN_NONE;
					}
				}

				/* X 和 Y 都收到了，检查是否有待返回的点击 */
				if (got_x && got_y)
				{
					got_x = 0;
					got_y = 0;
					if (wait_for_coord && pending_btn != APP_BTN_NONE)
					{
						wait_for_coord = 0;
						evt.x = cur_x;
						evt.y = cur_y;
						evt.button = pending_btn;
						return evt;
					}
				}
			}
		}
	}
}
