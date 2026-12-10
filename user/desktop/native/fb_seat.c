/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "fb_seat.h"
#include "seat_display_protocol.h"
#include <sys/socket.h>
#include <stdlib.h>

#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/kd.h>
#include <linux/major.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <termios.h>
#include <unistd.h>

#define WORD_BITS (8 * sizeof(unsigned long))
#define HAS_BIT(array, bit) ((array)[(bit) / WORD_BITS] & (1UL << ((bit) % WORD_BITS)))

static int invalid(void)
{
	errno = EINVAL;
	return -1;
}

static int active_console(int fd)
{
	struct stat info;
	struct vt_stat state;
	int mode;

	if (fstat(fd, &info) || ioctl(fd, VT_GETSTATE, &state) ||
	    ioctl(fd, KDGETMODE, &mode))
		return -1;
	if (!S_ISCHR(info.st_mode) || major(info.st_rdev) != TTY_MAJOR ||
	    !minor(info.st_rdev) || minor(info.st_rdev) != state.v_active ||
	    tcgetsid(fd) != getsid(0) || tcgetpgrp(fd) != getpgrp() ||
	    mode != KD_TEXT)
		return invalid();
	return 0;
}

static int mouse_capabilities(int fd, int *has_rel, int *has_abs)
{
	unsigned long ev[EV_MAX / WORD_BITS + 1] = {0};
	unsigned long rel[REL_MAX / WORD_BITS + 1] = {0};
	unsigned long abs_bits[ABS_MAX / WORD_BITS + 1] = {0};
	unsigned long keys[KEY_MAX / WORD_BITS + 1] = {0};

	*has_rel = 0;
	*has_abs = 0;
	if (ioctl(fd, EVIOCGBIT(0, sizeof(ev)), ev) < 0 ||
	    !HAS_BIT(ev, EV_KEY) ||
	    ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) < 0 ||
	    !HAS_BIT(keys, BTN_LEFT))
		return invalid();
	if (HAS_BIT(ev, EV_REL) &&
	    ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel)), rel) >= 0 &&
	    HAS_BIT(rel, REL_X) && HAS_BIT(rel, REL_Y))
		*has_rel = 1;
	if (HAS_BIT(ev, EV_ABS) &&
	    ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(abs_bits)), abs_bits) >= 0 &&
	    HAS_BIT(abs_bits, ABS_X) && HAS_BIT(abs_bits, ABS_Y))
		*has_abs = 1;
	if (!*has_rel && !*has_abs)
		return invalid();
	return 0;
}

static int mouse_supported(int fd)
{
	int has_rel, has_abs;

	return mouse_capabilities(fd, &has_rel, &has_abs);
}

static void init_abs_range(struct fb_seat *s)
{
	struct input_absinfo abs_x = {0}, abs_y = {0};

	s->abs_x_min = 0;
	s->abs_x_max = AIK_DISPLAY_ABS_MAX;
	s->abs_y_min = 0;
	s->abs_y_max = AIK_DISPLAY_ABS_MAX;
	if (ioctl(s->mouse_fd, EVIOCGABS(ABS_X), &abs_x) >= 0 &&
	    abs_x.maximum > abs_x.minimum) {
		s->abs_x_min = abs_x.minimum;
		s->abs_x_max = abs_x.maximum;
	}
	if (ioctl(s->mouse_fd, EVIOCGABS(ABS_Y), &abs_y) >= 0 &&
	    abs_y.maximum > abs_y.minimum) {
		s->abs_y_min = abs_y.minimum;
		s->abs_y_max = abs_y.maximum;
	}
}

int fb_seat_list_pointer(void)
{
	char path[40], fallback[40] = {0};

	for (unsigned i = 0; i < 256; ++i) {
		snprintf(path, sizeof(path), "/dev/input/event%u", i);
		int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);

		if (fd < 0)
			continue;
		int has_rel = 0, has_abs = 0;
		int supported = !mouse_capabilities(fd, &has_rel, &has_abs);

		close(fd);
		if (!supported)
			continue;
		if (has_abs) {
			puts(path);
			return 0;
		}
		if (!fallback[0])
			snprintf(fallback, sizeof(fallback), "%s", path);
	}
	if (fallback[0]) {
		puts(fallback);
		return 0;
	}
	return 1;
}

static int open_console(const char *tty)
{
	int fd = open(tty, O_RDWR | O_CLOEXEC | O_NOFOLLOW | O_NOCTTY);
	struct stat input, device;

	if (fd >= 0)
		return fd;
	/* The authenticated text seat already passed its TTY to this user. */
	if (fstat(STDIN_FILENO, &input) || lstat(tty, &device) || !S_ISCHR(device.st_mode) ||
	    !S_ISCHR(input.st_mode) || input.st_rdev != device.st_rdev)
		return -1;
	return fcntl(STDIN_FILENO, F_DUPFD_CLOEXEC, 3);
}

static int pixel_layout(struct fb_seat *s)
{
	const struct fb_var_screeninfo *m = &s->mode;
	const struct fb_fix_screeninfo *f = &s->fixed;
	const struct fb_bitfield channels[] = { m->red, m->green, m->blue, m->transp };
	uint32_t used = 0;
	unsigned bytes = m->bits_per_pixel / 8;

	if (f->type != FB_TYPE_PACKED_PIXELS || f->visual != FB_VISUAL_TRUECOLOR ||
	    (m->bits_per_pixel != 16 && m->bits_per_pixel != 24 && m->bits_per_pixel != 32) ||
	    m->nonstd || m->grayscale || !m->xres || !m->yres ||
	    m->xres > 8192 || m->yres > 8192 || m->xoffset > m->xres_virtual ||
	    m->yoffset > m->yres_virtual || m->xres > m->xres_virtual - m->xoffset ||
	    m->yres > m->yres_virtual - m->yoffset || !f->line_length ||
	    (uint64_t)(m->xoffset + (uint64_t)m->xres) * bytes > f->line_length ||
	    (uint64_t)(m->yoffset + (uint64_t)m->yres) * f->line_length > f->smem_len ||
	    f->smem_len > 256U * 1024 * 1024)
		return invalid();

	for (size_t i = 0; i < sizeof(channels) / sizeof(channels[0]); ++i) {
		const struct fb_bitfield *c = &channels[i];
		uint32_t mask;

		if (!c->length && i == 3)
			continue;
		if (!c->length || c->length > 16 || c->offset >= m->bits_per_pixel ||
		    c->length > m->bits_per_pixel - c->offset || c->msb_right)
			return invalid();
		mask = ((1u << c->length) - 1) << c->offset;
		if (used & mask)
			return invalid();
		used |= mask;
	}
	return 0;
}

int fb_seat_close(struct fb_seat *s)
{
	int failed = 0;

	if (s->graphics && ioctl(s->tty_fd, KDSETMODE, KD_TEXT))
		failed = -1;
	if (s->vt_saved && ioctl(s->tty_fd, VT_SETMODE, &s->saved_vt))
		failed = -1;
	if (s->pixels)
		munmap(s->pixels, s->fixed.smem_len);
	if (s->mouse_fd >= 0)
		close(s->mouse_fd);
	if (s->fb_fd >= 0)
		close(s->fb_fd);
	if (s->tty_fd >= 0)
		close(s->tty_fd);
	if (s->signal_fd >= 0)
		close(s->signal_fd);
	if (s->mask_saved)
		sigprocmask(SIG_SETMASK, &s->saved_mask, NULL);
	return failed;
}

static int open_broker(struct fb_seat *s)
{
	struct aik_display_layout layout;
	struct stat shared;

	s->fb_fd = fcntl(AIK_DISPLAY_PIXELS_FD, F_DUPFD_CLOEXEC, 10);
	s->mouse_fd = fcntl(AIK_DISPLAY_CONTROL_FD, F_DUPFD_CLOEXEC, 10);
	close(AIK_DISPLAY_PIXELS_FD);
	close(AIK_DISPLAY_CONTROL_FD);
	if (s->fb_fd < 0 || s->mouse_fd < 0 || fstat(s->fb_fd, &shared) ||
	    !S_ISREG(shared.st_mode) ||
	    recv(s->mouse_fd, &layout, sizeof(layout), MSG_DONTWAIT | MSG_TRUNC) != sizeof(layout) ||
	    (uint64_t)shared.st_size != layout.fixed.smem_len)
		return -1;
	s->fixed = layout.fixed;
	s->mode = layout.mode;
	s->abs_x_min = 0;
	s->abs_x_max = AIK_DISPLAY_ABS_MAX;
	s->abs_y_min = 0;
	s->abs_y_max = AIK_DISPLAY_ABS_MAX;
	s->brokered = 1;
	/* Tell the proxy this desktop reads the modifier stamps. An old proxy drops
	 * the packet with every other unknown one and never stamps; a direct seat
	 * never gets here - its own devices do not carry the keyboard's bits, and
	 * the clicks stay as they were. */
	struct aik_display_seat_caps caps = {
		.cmd = AIK_DISPLAY_SEAT_CAPS,
		.version = 1,
		.wants = 1,
		.pad = 0,
	};

	(void)send(s->mouse_fd, &caps, sizeof(caps), MSG_DONTWAIT | MSG_NOSIGNAL);
	return pixel_layout(s);
}

int fb_seat_open(struct fb_seat *s, const char *fb, const char *tty, const char *mouse,
		 int width, int height, int fill)
{
	static const int signals[] = { SIGUSR1, SIGUSR2, SIGINT, SIGTERM, SIGHUP, SIGTSTP };
	struct stat info;
	void *mapped;
	int saved_errno;

	*s = (struct fb_seat){ .tty_fd = -1, .fb_fd = -1, .signal_fd = -1, .mouse_fd = -1 };
	s->tty_fd = open_console(tty);
	if (s->tty_fd < 0 || active_console(s->tty_fd) ||
	    ioctl(s->tty_fd, VT_GETMODE, &s->saved_vt))
		goto fail;
	if (s->saved_vt.mode != VT_AUTO) {
		errno = EBUSY;
		goto fail;
	}
	const char *broker = getenv("AIK_SEAT_DISPLAY");

	if (broker && !strcmp(broker, "broker")) {
		if (open_broker(s))
			goto fail;
	} else {
		s->fb_fd = open(fb, O_RDWR | O_CLOEXEC | O_NOFOLLOW | O_NOCTTY);
		if (s->fb_fd < 0 || fstat(s->fb_fd, &info))
			goto fail;
		if (!S_ISCHR(info.st_mode) || major(info.st_rdev) != FB_MAJOR) {
			errno = ENODEV;
			goto fail;
		}
		if (ioctl(s->fb_fd, FBIOGET_FSCREENINFO, &s->fixed) ||
		    ioctl(s->fb_fd, FBIOGET_VSCREENINFO, &s->mode) || pixel_layout(s))
			goto fail;
		s->mouse_fd = open(mouse, O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW | O_NOCTTY);
		if (s->mouse_fd < 0 || mouse_supported(s->mouse_fd))
			goto fail;
		init_abs_range(s);
	}

	mapped = mmap(NULL, s->fixed.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, s->fb_fd, 0);
	if (mapped == MAP_FAILED)
		goto fail;
	s->pixels = mapped;
	s->width = (int)s->mode.xres;
	s->height = fill ? (int)s->mode.yres : s->width * height / width;
	if (s->height > (int)s->mode.yres) {
		s->height = (int)s->mode.yres;
		s->width = s->height * width / height;
	}
	if (s->width <= 0 || s->height <= 0) {
		errno = EINVAL;
		goto fail;
	}
	s->left = ((int)s->mode.xres - s->width) / 2;
	s->top = ((int)s->mode.yres - s->height) / 2;
	s->x = (int)s->mode.xres / 2;
	s->y = (int)s->mode.yres / 2;
	s->cursor_size = s->height / 42;
	if (s->cursor_size < 24)
		s->cursor_size = 24;
	if (s->cursor_size > 48)
		s->cursor_size = 48;

	sigemptyset(&s->watch_mask);
	for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); ++i)
		sigaddset(&s->watch_mask, signals[i]);
	s->signal_fd = signalfd(-1, &s->watch_mask, SFD_CLOEXEC | SFD_NONBLOCK);
	if (s->signal_fd < 0)
		goto fail;
	return 0;

fail:
	saved_errno = errno;
	fb_seat_close(s);
	errno = saved_errno;
	return -1;
}

/* Keep the original text display during a slow or failed handshake. */
int fb_seat_activate(struct fb_seat *s)
{
	struct vt_mode managed = { .mode = VT_PROCESS, .relsig = SIGUSR1, .acqsig = SIGUSR2 };

	if (active_console(s->tty_fd) || ioctl(s->tty_fd, VT_GETMODE, &s->saved_vt))
		return -1;
	if (s->saved_vt.mode != VT_AUTO) {
		errno = EBUSY;
		return -1;
	}
	if (sigprocmask(SIG_BLOCK, &s->watch_mask, &s->saved_mask))
		return -1;
	s->mask_saved = 1;
	if (ioctl(s->tty_fd, VT_SETMODE, &managed))
		return -1;
	s->vt_saved = 1;
	if (ioctl(s->tty_fd, KDSETMODE, KD_GRAPHICS))
		return -1;
	s->graphics = 1;
	s->active = 1;
	return 0;
}

static uint32_t channel(unsigned value, struct fb_bitfield c)
{
	uint32_t range = (1u << c.length) - 1;

	return ((value * range + 127) / 255) << c.offset;
}

static uint32_t encode(const struct fb_var_screeninfo *m, unsigned char r,
		       unsigned char g, unsigned char b)
{
	uint32_t alpha = m->transp.length ? channel(255, m->transp) : 0;

	return channel(r, m->red) | channel(g, m->green) | channel(b, m->blue) | alpha;
}

static int visible(const struct fb_seat *s)
{
	struct vt_stat console;
	struct stat tty;

	if (!s->active)
		return 0;
	if (ioctl(s->tty_fd, VT_GETSTATE, &console) || fstat(s->tty_fd, &tty))
		return -1;
	return console.v_active == minor(tty.st_rdev);
}

struct cursor_point { int x, y; };

static int inside(const struct cursor_point *points, size_t count, int x, int y)
{
	int hit = 0;

	for (size_t i = 0, previous = count - 1; i < count; previous = i++) {
		int ax = points[previous].x * 16, ay = points[previous].y * 16;
		int bx = points[i].x * 16, by = points[i].y * 16;

		if ((ay > y) != (by > y)) {
			int cross = (bx - ax) * (y - ay) - (x - ax) * (by - ay);

			hit ^= (by > ay) ? cross > 0 : cross < 0;
		}
	}
	return hit;
}

static int cursor_contains(enum desktop_pointer kind, int x, int y)
{
	static const struct cursor_point arrow[] = {
		{1, 1}, {18, 15}, {12, 15}, {16, 21}, {13, 23}, {9, 17}, {4, 22},
	};
	static const struct cursor_point hand[] = {
		{8, 2}, {11, 2}, {12, 10}, {13, 6}, {16, 7}, {17, 9}, {19, 9},
		{21, 11}, {21, 17}, {18, 22}, {9, 22}, {3, 13}, {4, 11}, {8, 14},
	};
	static const struct cursor_point fist[] = {
		{4, 8}, {7, 5}, {11, 6}, {13, 4}, {18, 5}, {21, 9},
		{21, 16}, {19, 21}, {8, 21}, {4, 16},
	};
	static const struct cursor_point resize[] = {
		{3, 3}, {11, 3}, {8, 6}, {18, 16}, {21, 13}, {21, 21},
		{13, 21}, {16, 18}, {6, 8}, {3, 11},
	};
	switch (kind) {
	case DESKTOP_POINTER_ARROW: return inside(arrow, sizeof(arrow) / sizeof(arrow[0]), x, y);
	case DESKTOP_POINTER_GRAB: return inside(hand, sizeof(hand) / sizeof(hand[0]), x, y);
	case DESKTOP_POINTER_GRABBING: return inside(fist, sizeof(fist) / sizeof(fist[0]), x, y);
	case DESKTOP_POINTER_RESIZE: return inside(resize, sizeof(resize) / sizeof(resize[0]), x, y);
	case DESKTOP_POINTER_TEXT:
		return (x >= 11 * 16 && x < 13 * 16 && y >= 3 * 16 && y < 21 * 16) ||
		       (x >= 7 * 16 && x < 17 * 16 &&
			((y >= 3 * 16 && y < 5 * 16) || (y >= 19 * 16 && y < 21 * 16)));
	case DESKTOP_POINTER_BLOCKED: {
		int dx = x - 12 * 16, dy = y - 12 * 16;
		int distance = dx * dx + dy * dy;

		return distance <= 144 * 144 &&
		       (distance >= 112 * 112 || (dx - dy >= -21 && dx - dy <= 21));
	}
	}
	return 0;
}

static void cache_pointer(struct fb_seat *s)
{
	int size = s->cursor_size;

	if (s->pointer_cache_ready && s->pointer_cached == s->pointer)
		return;
	for (int y = 0; y < size; ++y)
		for (int x = 0; x < size; ++x) {
			int coverage = 0;

			for (int j = 0; j < 4; ++j)
				for (int i = 0; i < 4; ++i)
					coverage += cursor_contains(s->pointer, (x * 8 + i * 2 + 1) * 48 / size,
								    (y * 8 + j * 2 + 1) * 48 / size);
			s->pointer_cover[y * size + x] = (unsigned char)coverage;
		}
	s->pointer_cached = s->pointer;
	s->pointer_cache_ready = 1;
}

static unsigned cover_at(const struct fb_seat *s, int x, int y)
{
	int size = s->cursor_size;

	return x < 0 || y < 0 || x >= size || y >= size ? 0 : s->pointer_cover[y * size + x];
}

static int pointer_offset(const struct fb_seat *s, enum desktop_pointer kind)
{
	return kind == DESKTOP_POINTER_ARROW ? s->cursor_size / 24 : s->cursor_size / 2;
}

static void paint_pointer(struct fb_seat *s, const struct surface *frame,
			  int hotspot_x, int hotspot_y, enum desktop_pointer kind, int restore)
{
	const struct fb_var_screeninfo *m = &s->mode;
	unsigned bytes = m->bits_per_pixel / 8;
	int offset = pointer_offset(s, kind);
	int left = hotspot_x - offset, top = hotspot_y - offset;
	int size = s->cursor_size;

	if (!restore)
		cache_pointer(s);
	for (int y = top < 0 ? 0 : top; y < top + size && y < (int)m->yres; ++y) {
		unsigned char *row = s->pixels + (size_t)(y + m->yoffset) * s->fixed.line_length +
			(size_t)m->xoffset * bytes;

		for (int x = left < 0 ? 0 : left; x < left + size && x < (int)m->xres; ++x) {
			const unsigned char *rgb = (const unsigned char[]){0, 0, 0};
			unsigned opacity = 0, fill = 0;

			if (x >= s->left && x < s->left + s->width &&
			    y >= s->top && y < s->top + s->height) {
				size_t sx = (x - s->left) * frame->width / s->width;
				size_t sy = (y - s->top) * frame->height / s->height;

				rgb = frame->rgb + (sy * frame->width + sx) * 3;
			}
			if (!restore) {
				int ux = x - left, uy = y - top;

				fill = cover_at(s, ux, uy);
				opacity = fill;
				for (int j = -1; j <= 1; ++j)
					for (int i = -1; i <= 1; ++i) {
						unsigned adjacent = cover_at(s, ux + i, uy + j);

						if (adjacent > opacity)
							opacity = adjacent;
					}
				if (!opacity)
					continue;
			}
			unsigned border = opacity - fill, background = 16 - opacity;
			const unsigned char *ink = s->pointer_amber ?
				(const unsigned char[]){255, 205, 104} : (const unsigned char[]){247, 252, 254};
			uint32_t pixel = encode(m, (ink[0] * fill + 23 * border + rgb[0] * background) / 16,
						(ink[1] * fill + 34 * border + rgb[1] * background) / 16,
						(ink[2] * fill + 39 * border + rgb[2] * background) / 16);

			memcpy(row + (size_t)x * bytes, &pixel, bytes);
		}
	}
}

struct fb_rect {
	uint32_t x, y, w, h;
};

static struct fb_rect pointer_bounds(const struct fb_seat *s, int hotspot_x, int hotspot_y,
				     enum desktop_pointer kind)
{
	int offset = pointer_offset(s, kind);
	int x0 = hotspot_x - offset;
	int y0 = hotspot_y - offset;
	int x1 = x0 + s->cursor_size;
	int y1 = y0 + s->cursor_size;
	int max_x = (int)s->mode.xres;
	int max_y = (int)s->mode.yres;

	if (x0 < 0)
		x0 = 0;
	if (y0 < 0)
		y0 = 0;
	if (x1 > max_x)
		x1 = max_x;
	if (y1 > max_y)
		y1 = max_y;
	if (x0 >= x1 || y0 >= y1)
		return (struct fb_rect){0, 0, 0, 0};
	return (struct fb_rect){
		.x = (uint32_t)x0,
		.y = (uint32_t)y0,
		.w = (uint32_t)(x1 - x0),
		.h = (uint32_t)(y1 - y0),
	};
}

static struct fb_rect rect_union(struct fb_rect a, struct fb_rect b)
{
	if (!a.w || !a.h)
		return b;
	if (!b.w || !b.h)
		return a;
	uint32_t x0 = a.x < b.x ? a.x : b.x;
	uint32_t y0 = a.y < b.y ? a.y : b.y;
	uint32_t ax1 = a.x + a.w, bx1 = b.x + b.w;
	uint32_t ay1 = a.y + a.h, by1 = b.y + b.h;
	uint32_t x1 = ax1 > bx1 ? ax1 : bx1;
	uint32_t y1 = ay1 > by1 ? ay1 : by1;

	return (struct fb_rect){
		.x = x0,
		.y = y0,
		.w = x1 - x0,
		.h = y1 - y0,
	};
}

static int rects_overlap(struct fb_rect a, struct fb_rect b)
{
	if (!a.w || !a.h || !b.w || !b.h)
		return 0;
	return a.x < b.x + b.w && b.x < a.x + a.w &&
	       a.y < b.y + b.h && b.y < a.y + a.h;
}

static void publish_broker_rect(const struct fb_seat *s, uint32_t x, uint32_t y,
				uint32_t w, uint32_t h)
{
	if (!s->brokered)
		return;
	struct aik_display_present_rect msg = {
		.cmd = AIK_DISPLAY_PRESENT_RECT,
		.pad = {0, 0, 0},
		.x = x,
		.y = y,
		.w = w,
		.h = h,
	};

	(void)send(s->mouse_fd, &msg, sizeof(msg), MSG_DONTWAIT | MSG_NOSIGNAL);
}

static void publish_broker_frame(const struct fb_seat *s)
{
	publish_broker_rect(s, 0, 0, 0, 0);
}

static void draw_pointer(struct fb_seat *s, const struct surface *frame)
{
	paint_pointer(s, frame, s->x, s->y, s->pointer, 0);
	s->cursor_x = s->x;
	s->cursor_y = s->y;
	s->pointer_drawn = s->pointer;
	s->pointer_amber_drawn = s->pointer_amber;
	s->cursor_drawn = 1;
}

static void blit_frame_rect(const struct fb_seat *s, const struct surface *frame,
			    int x0, int y0, int x1, int y1)
{
	const struct fb_var_screeninfo *m = &s->mode;
	unsigned bytes = m->bits_per_pixel / 8;
	uint32_t black = encode(m, 0, 0, 0);
	int fast32 = m->bits_per_pixel == 32 &&
		     m->red.length == 8 && m->green.length == 8 && m->blue.length == 8;
	uint32_t alpha = m->transp.length ? channel(255, m->transp) : 0;
	unsigned rshift = m->red.offset, gshift = m->green.offset, bshift = m->blue.offset;
	int col_start = x0 > s->left ? x0 - s->left : 0;
	int col_end = x1 < s->left + s->width ? x1 - s->left : s->width;
	size_t columns[8192];

	for (int x = col_start; x < col_end; ++x)
		columns[x] = (size_t)((int64_t)x * frame->width / s->width) * 3;

	for (int y = y0; y < y1; ++y) {
		unsigned char *row = s->pixels + (size_t)(y + m->yoffset) * s->fixed.line_length +
			(size_t)m->xoffset * bytes;
		const unsigned char *source = y >= s->top && y < s->top + s->height ?
			frame->rgb + (size_t)((int64_t)(y - s->top) * frame->height / s->height) *
				(size_t)frame->width * 3 :
			NULL;

		if (fast32) {
			for (int x = x0; x < x1; ++x) {
				uint32_t pixel = black;

				if (source && x >= s->left && x < s->left + s->width) {
					const unsigned char *rgb = source + columns[x - s->left];

					pixel = ((uint32_t)rgb[0] << rshift) |
						((uint32_t)rgb[1] << gshift) |
						((uint32_t)rgb[2] << bshift) | alpha;
				}
				memcpy(row + (size_t)x * 4, &pixel, 4);
			}
		} else {
			for (int x = x0; x < x1; ++x) {
				uint32_t pixel = black;

				if (source && x >= s->left && x < s->left + s->width) {
					const unsigned char *rgb = source + columns[x - s->left];

					pixel = encode(m, rgb[0], rgb[1], rgb[2]);
				}
				memcpy(row + (size_t)x * bytes, &pixel, bytes);
			}
		}
	}
}

int fb_seat_pointer(struct fb_seat *s, const struct surface *frame)
{
	if (!s->cursor_drawn)
		return fb_seat_present(s, frame);
	int rc = visible(s);

	if (rc <= 0)
		return rc;
	if (s->x == s->cursor_x && s->y == s->cursor_y &&
	    s->pointer == s->pointer_drawn && s->pointer_amber == s->pointer_amber_drawn)
		return 0;
	struct fb_rect old_rect = pointer_bounds(s, s->cursor_x, s->cursor_y, s->pointer_drawn);
	struct fb_rect new_rect = pointer_bounds(s, s->x, s->y, s->pointer);
	struct fb_rect dirty = rect_union(old_rect, new_rect);

	paint_pointer(s, frame, s->cursor_x, s->cursor_y, s->pointer_drawn, 1);
	draw_pointer(s, frame);
	if (dirty.w && dirty.h)
		publish_broker_rect(s, dirty.x, dirty.y, dirty.w, dirty.h);
	return 0;
}

int fb_seat_present_rect(struct fb_seat *s, const struct surface *frame,
			 int x, int y, int w, int h)
{
	if (!s->cursor_drawn || w <= 0 || h <= 0 || frame->width <= 0 || frame->height <= 0)
		return fb_seat_present(s, frame);
	int rc = visible(s);

	if (rc <= 0) {
		s->cursor_drawn = 0;
		return rc;
	}
	int64_t cx0 = x < 0 ? 0 : x;
	int64_t cy0 = y < 0 ? 0 : y;
	int64_t cx1 = (int64_t)x + w;
	int64_t cy1 = (int64_t)y + h;

	if (cx1 > frame->width)
		cx1 = frame->width;
	if (cy1 > frame->height)
		cy1 = frame->height;
	if (cx0 >= cx1 || cy0 >= cy1)
		return fb_seat_pointer(s, frame);

	int fx0 = s->left + (int)(cx0 * s->width / frame->width);
	int fy0 = s->top + (int)(cy0 * s->height / frame->height);
	int fx1 = s->left + (int)((cx1 * s->width + frame->width - 1) / frame->width);
	int fy1 = s->top + (int)((cy1 * s->height + frame->height - 1) / frame->height);

	if (fx0 < 0)
		fx0 = 0;
	if (fy0 < 0)
		fy0 = 0;
	if (fx1 > (int)s->mode.xres)
		fx1 = (int)s->mode.xres;
	if (fy1 > (int)s->mode.yres)
		fy1 = (int)s->mode.yres;
	if (fx0 >= fx1 || fy0 >= fy1)
		return fb_seat_pointer(s, frame);

	int pointer_changed = s->x != s->cursor_x || s->y != s->cursor_y ||
			      s->pointer != s->pointer_drawn ||
			      s->pointer_amber != s->pointer_amber_drawn;
	struct fb_rect frame_dirty = {
		.x = (uint32_t)fx0,
		.y = (uint32_t)fy0,
		.w = (uint32_t)(fx1 - fx0),
		.h = (uint32_t)(fy1 - fy0),
	};
	struct fb_rect old_rect = pointer_bounds(s, s->cursor_x, s->cursor_y, s->pointer_drawn);
	struct fb_rect new_rect = pointer_bounds(s, s->x, s->y, s->pointer);
	struct fb_rect dirty = frame_dirty;

	if (pointer_changed) {
		paint_pointer(s, frame, s->cursor_x, s->cursor_y, s->pointer_drawn, 1);
		dirty = rect_union(dirty, old_rect);
	}
	blit_frame_rect(s, frame, fx0, fy0, fx1, fy1);
	if (pointer_changed || rects_overlap(frame_dirty, new_rect)) {
		draw_pointer(s, frame);
		dirty = rect_union(dirty, new_rect);
	}
	if (dirty.w && dirty.h)
		publish_broker_rect(s, dirty.x, dirty.y, dirty.w, dirty.h);
	return 0;
}

int fb_seat_present(struct fb_seat *s, const struct surface *frame)
{
	int rc = visible(s);

	if (rc <= 0) {
		s->cursor_drawn = 0;
		return rc;
	}
	blit_frame_rect(s, frame, 0, 0, (int)s->mode.xres, (int)s->mode.yres);
	draw_pointer(s, frame);
	publish_broker_frame(s);
	return 0;
}

enum seat_event fb_seat_signal(struct fb_seat *s)
{
	struct signalfd_siginfo signal;
	ssize_t n = read(s->signal_fd, &signal, sizeof(signal));

	if (n < 0 && (errno == EINTR || errno == EAGAIN))
		return SEAT_IDLE;
	if (n != (ssize_t)sizeof(signal))
		return SEAT_ERROR;
	if (signal.ssi_signo == SIGUSR1) {
		s->active = s->pressed = s->click = s->right_pressed = s->right_click = 0;
		s->mouse_report = (struct seat_mouse_report){0};
		s->cursor_drawn = 0;
		return ioctl(s->tty_fd, VT_RELDISP, 1) ? SEAT_ERROR : SEAT_IDLE;
	}
	if (signal.ssi_signo == SIGUSR2) {
		if (ioctl(s->tty_fd, VT_RELDISP, VT_ACKACQ))
			return SEAT_ERROR;
		s->active = 1;
		return SEAT_POINTER;
	}
	return SEAT_EXIT;
}

static int move_axis(int value, int delta, unsigned limit)
{
	int64_t next = (int64_t)value + delta;

	if (next < 0)
		return 0;
	if (next >= limit)
		return (int)limit - 1;
	return (int)next;
}

static int map_abs_axis(int32_t value, int32_t min, int32_t max, unsigned limit)
{
	if (!limit)
		return 0;
	if (limit == 1 || max <= min || value <= min)
		return 0;
	if (value >= max)
		return (int)limit - 1;
	int64_t span = (int64_t)max - (int64_t)min;
	int64_t pos = (int64_t)value - (int64_t)min;
	int64_t mapped = (pos * (int64_t)(limit - 1) + span / 2) / span;

	if (mapped < 0)
		return 0;
	if (mapped >= (int64_t)limit)
		return (int)limit - 1;
	return (int)mapped;
}

int fb_seat_mouse_pending(const struct fb_seat *s)
{
	return s->mouse_at < s->mouse_count;
}

enum seat_event fb_seat_mouse(struct fb_seat *s, struct seat_mouse_report *report)
{
	*report = (struct seat_mouse_report){0};
	if (!fb_seat_mouse_pending(s)) {
		ssize_t n = read(s->mouse_fd, s->mouse_events, sizeof(s->mouse_events));

		if (n < 0 && (errno == EINTR || errno == EAGAIN))
			return SEAT_IDLE;
		if (n <= 0)
			return SEAT_ERROR;
		/* The modifier stamp a handshaken proxy puts ahead of a batch that
		 * presses or wheels. 12 bytes satisfy no event array check (24 or 16
		 * per event), so it is told apart before that one. Only the three
		 * known bits are kept, whatever a future proxy adds. A packet of any
		 * other shape this desktop does not know is dropped without error:
		 * the seat never dies on a length the stream was not made of. */
		if ((size_t)n == sizeof(struct aik_display_pointer_modifiers)) {
			const struct aik_display_pointer_modifiers *stamp =
				(const struct aik_display_pointer_modifiers *)s->mouse_events;

			if (stamp->magic == AIK_MODS_MAGIC)
				s->kb_mods = stamp->modifiers &
					(AIK_MOD_SHIFT | AIK_MOD_ALT | AIK_MOD_CTRL);
			return SEAT_IDLE;
		}
		if ((size_t)n % sizeof(s->mouse_events[0]))
			return SEAT_IDLE;
		s->mouse_at = 0;
		s->mouse_count = (size_t)n / sizeof(s->mouse_events[0]);
	}
	while (fb_seat_mouse_pending(s)) {
		const struct input_event *ev = &s->mouse_events[s->mouse_at++];

		if (!s->active)
			continue;
		if (ev->type == EV_SYN && ev->code == SYN_DROPPED) {
			s->dropped = 1;
			s->pressed = s->click = s->right_pressed = s->right_click = 0;
			s->mouse_report = (struct seat_mouse_report){0};
			report->reset = 1;
			return SEAT_POINTER;
		} else if (ev->type == EV_SYN && ev->code == SYN_REPORT) {
			if (!s->dropped && (s->mouse_report.down & SEAT_LEFT)) {
				s->down_x = s->x;
				s->down_y = s->y;
			}
			enum seat_event result = s->mouse_report.moved ? SEAT_POINTER : SEAT_IDLE;
			int threshold = (int)s->width / 160 + 1;
			int dx = s->x - s->down_x, dy = s->y - s->down_y;

			if ((s->pressed || s->click) &&
			    (dx >= threshold || dx <= -threshold || dy >= threshold || dy <= -threshold))
				s->dragged = 1;
			if (!s->dropped && (s->click || s->right_click)) {
				s->hit_x = s->x;
				s->hit_y = s->y;
				s->from_x = s->down_x;
				s->from_y = s->down_y;
				if (s->click)
					result = s->drag_cancelled ? SEAT_POINTER : s->dragged ? SEAT_DRAG : SEAT_CLICK;
				else if (!s->pressed)
					result = SEAT_CONTEXT;
			}
			*report = s->mouse_report;
			s->mouse_report = (struct seat_mouse_report){0};
			s->dropped = s->click = s->right_click = 0;
			return result;
		} else if (!s->dropped && ev->type == EV_REL) {
			int old_x = s->x, old_y = s->y;

			if (ev->code == REL_X)
				s->x = move_axis(s->x, ev->value, s->mode.xres);
			if (ev->code == REL_Y)
				s->y = move_axis(s->y, ev->value, s->mode.yres);
			if (ev->code == REL_WHEEL) {
				int64_t wheel = (int64_t)s->mouse_report.wheel + ev->value;

				s->mouse_report.wheel = wheel < -16 ? -16 : wheel > 16 ? 16 : (int)wheel;
			}
			s->mouse_report.moved |= s->x != old_x || s->y != old_y;
		} else if (!s->dropped && ev->type == EV_ABS) {
			int old_x = s->x, old_y = s->y;

			if (ev->code == ABS_X)
				s->x = map_abs_axis(ev->value, s->abs_x_min, s->abs_x_max, s->mode.xres);
			if (ev->code == ABS_Y)
				s->y = map_abs_axis(ev->value, s->abs_y_min, s->abs_y_max, s->mode.yres);
			s->mouse_report.moved |= s->x != old_x || s->y != old_y;
		} else if (!s->dropped && ev->type == EV_KEY && ev->code == BTN_LEFT) {
			if (ev->value == 0 && s->pressed) {
				s->click = 1;
				s->mouse_report.up |= SEAT_LEFT;
			}
			if (ev->value == 1 && !s->pressed) {
				/* Latch what the keyboard held at the press, the same
				 * moment the preview latches its report's bits; a
				 * change while the drag runs leaves these alone. The
				 * right button does not touch them. */
				s->click_ctrl = (s->kb_mods & AIK_MOD_CTRL) != 0;
				s->click_shift = (s->kb_mods & AIK_MOD_SHIFT) != 0;
				s->mouse_report.down |= SEAT_LEFT;
				s->down_x = s->x;
				s->down_y = s->y;
				s->dragged = s->drag_cancelled = 0;
			}
			if (ev->value != 2)
				s->pressed = ev->value == 1;
		} else if (!s->dropped && ev->type == EV_KEY && ev->code == BTN_RIGHT) {
			if (ev->value == 0 && s->right_pressed) {
				s->right_click = 1;
				s->mouse_report.up |= SEAT_RIGHT;
			}
			if (ev->value == 1 && !s->right_pressed)
				s->mouse_report.down |= SEAT_RIGHT;
			if (ev->value != 2)
				s->right_pressed = ev->value == 1;
		}
	}
	return SEAT_IDLE;
}

int fb_seat_map(const struct fb_seat *s, const struct surface *frame, int px, int py, int *x, int *y)
{
	if (px < s->left || px >= s->left + s->width || py < s->top || py >= s->top + s->height)
		return 0;
	*x = (px - s->left) * frame->width / s->width;
	*y = (py - s->top) * frame->height / s->height;
	return 1;
}
