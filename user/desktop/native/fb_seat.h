/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_FB_SEAT_H
#define AIK_DESKTOP_FB_SEAT_H

#include "surface.h"

#include <linux/fb.h>
#include <linux/input.h>
#include <linux/vt.h>
#include <signal.h>
#include <stdint.h>

enum seat_event { SEAT_IDLE, SEAT_POINTER, SEAT_CLICK, SEAT_DRAG, SEAT_CONTEXT, SEAT_EXIT, SEAT_ERROR };

enum seat_button { SEAT_LEFT = 1, SEAT_RIGHT = 2 };

struct seat_mouse_report {
	unsigned down, up;
	int moved, wheel, reset;
};

struct fb_seat {
	int tty_fd, fb_fd, signal_fd, mouse_fd;
	int active, graphics, vt_saved, mask_saved, brokered;
	struct vt_mode saved_vt;
	sigset_t watch_mask, saved_mask;
	struct fb_var_screeninfo mode;
	struct fb_fix_screeninfo fixed;
	unsigned char *pixels;
	int x, y, left, top, width, height;
	int cursor_drawn, cursor_x, cursor_y, cursor_size;
	enum desktop_pointer pointer, pointer_drawn, pointer_cached;
	int pointer_amber, pointer_amber_drawn;
	int pointer_cache_ready;
	unsigned char pointer_cover[48 * 48];
	int32_t abs_x_min, abs_x_max;
	int32_t abs_y_min, abs_y_max;
	int pressed, click, dropped, hit_x, hit_y;
	int down_x, down_y, from_x, from_y, dragged, drag_cancelled;
	int right_pressed, right_click;
	/* Ctrl and Shift held with the last press of the left button, where they
	 * are known: the preview reads them off the terminal's report, and in
	 * broker mode the proxy stamps the keyboard's bits ahead of every batch
	 * that presses a button or turns the wheel, so the press can latch them. */
	int click_ctrl, click_shift;
	/* The bits of the latest stamp from the proxy (broker mode only; 0 until
	 * one arrives, unknown bits masked off when it does). */
	unsigned kb_mods;
	struct input_event mouse_events[32];
	size_t mouse_at, mouse_count;
	struct seat_mouse_report mouse_report;
};

int fb_seat_open(struct fb_seat *seat, const char *fb, const char *tty, const char *mouse,
		 int width, int height, int fill);
int fb_seat_activate(struct fb_seat *seat);
int fb_seat_close(struct fb_seat *seat);
int fb_seat_present(struct fb_seat *seat, const struct surface *frame);
int fb_seat_present_rect(struct fb_seat *seat, const struct surface *frame,
			 int x, int y, int w, int h);
int fb_seat_pointer(struct fb_seat *seat, const struct surface *frame);
int fb_seat_list_pointer(void);
enum seat_event fb_seat_signal(struct fb_seat *seat);
enum seat_event fb_seat_mouse(struct fb_seat *seat, struct seat_mouse_report *);
int fb_seat_mouse_pending(const struct fb_seat *seat);
int fb_seat_map(const struct fb_seat *s, const struct surface *frame, int px, int py,
		int *x, int *y);

#endif
