/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "seat_display_protocol.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input.h>
#include <linux/kd.h>
#include <linux/major.h>
#include <linux/vt.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

#define LAUNCHER "/usr/local/libexec/aikernel/desktop-seat"
#define WORD_BITS (sizeof(unsigned long) * CHAR_BIT)
#define BIT_IN(array, bit) ((array)[(bit) / WORD_BITS] & (1UL << ((bit) % WORD_BITS)))
#define MAX_POINTERS 16

struct pointer_device {
	int fd;
	int has_abs;
	int32_t abs_x_min, abs_x_max;
	int32_t abs_y_min, abs_y_max;
};

static volatile sig_atomic_t stopping;

static void stop(int sig)
{
	(void)sig;
	stopping = 1;
}

static int is_graphical_seat(int fd, unsigned vt)
{
	struct vt_stat state;
	int mode;

	return !ioctl(fd, VT_GETSTATE, &state) && state.v_active == vt &&
	       !ioctl(fd, KDGETMODE, &mode) && mode == KD_GRAPHICS;
}

static size_t open_pointer(struct pointer_device *devices, size_t capacity)
{
	size_t count = 0;

	for (unsigned index = 0; index < 256 && count < capacity; ++index) {
		char path[40];
		unsigned long ev[EV_MAX / WORD_BITS + 1] = {0};
		unsigned long rel[REL_MAX / WORD_BITS + 1] = {0};
		unsigned long abs_bits[ABS_MAX / WORD_BITS + 1] = {0};
		unsigned long keys[KEY_MAX / WORD_BITS + 1] = {0};
		int has_rel = 0, has_abs = 0;

		snprintf(path, sizeof(path), "/dev/input/event%u", index);
		int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);

		if (fd < 0)
			continue;
		if (ioctl(fd, EVIOCGBIT(0, sizeof(ev)), ev) >= 0 &&
		    BIT_IN(ev, EV_KEY) &&
		    ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) >= 0 &&
		    BIT_IN(keys, BTN_LEFT)) {
			if (BIT_IN(ev, EV_REL) &&
			    ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel)), rel) >= 0 &&
			    BIT_IN(rel, REL_X) && BIT_IN(rel, REL_Y))
				has_rel = 1;
			if (BIT_IN(ev, EV_ABS) &&
			    ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(abs_bits)), abs_bits) >= 0 &&
			    BIT_IN(abs_bits, ABS_X) && BIT_IN(abs_bits, ABS_Y))
				has_abs = 1;
		}
		if (!has_rel && !has_abs) {
			close(fd);
			continue;
		}
		struct pointer_device dev = {
			.fd = fd,
			.has_abs = has_abs,
			.abs_x_min = 0,
			.abs_x_max = AIK_DISPLAY_ABS_MAX,
			.abs_y_min = 0,
			.abs_y_max = AIK_DISPLAY_ABS_MAX,
		};
		if (has_abs) {
			struct input_absinfo abs_x = {0}, abs_y = {0};

			if (ioctl(fd, EVIOCGABS(ABS_X), &abs_x) >= 0 &&
			    abs_x.maximum > abs_x.minimum) {
				dev.abs_x_min = abs_x.minimum;
				dev.abs_x_max = abs_x.maximum;
			}
			if (ioctl(fd, EVIOCGABS(ABS_Y), &abs_y) >= 0 &&
			    abs_y.maximum > abs_y.minimum) {
				dev.abs_y_min = abs_y.minimum;
				dev.abs_y_max = abs_y.maximum;
			}
		}
		devices[count++] = dev;
	}
	return count;
}

static int pointer_event(const struct input_event *event)
{
	switch (event->type) {
	case EV_SYN: return event->code == SYN_REPORT || event->code == SYN_DROPPED;
	case EV_REL: return event->code == REL_X || event->code == REL_Y || event->code == REL_WHEEL;
	case EV_ABS: return event->code == ABS_X || event->code == ABS_Y;
	case EV_KEY: return event->code == BTN_LEFT || event->code == BTN_RIGHT;
	default: return 0;
	}
}

static int32_t normalize_abs(int32_t value, int32_t min, int32_t max)
{
	if (max <= min || value <= min)
		return 0;
	if (value >= max)
		return AIK_DISPLAY_ABS_MAX;
	int64_t span = (int64_t)max - (int64_t)min;
	int64_t pos = (int64_t)value - (int64_t)min;

	return (int32_t)((pos * AIK_DISPLAY_ABS_MAX + span / 2) / span);
}

static int framebuffer(int fd, struct aik_display_layout *layout)
{
	struct stat info;
	struct fb_var_screeninfo *mode = &layout->mode;
	struct fb_fix_screeninfo *fixed = &layout->fixed;

	if (fd < 0 || fstat(fd, &info) || !S_ISCHR(info.st_mode) || major(info.st_rdev) != FB_MAJOR ||
	    ioctl(fd, FBIOGET_FSCREENINFO, fixed) || ioctl(fd, FBIOGET_VSCREENINFO, mode))
		return -1;
	fixed->smem_start = 0;
	fixed->mmio_start = 0;
	if (fixed->type != FB_TYPE_PACKED_PIXELS || fixed->visual != FB_VISUAL_TRUECOLOR ||
	    (mode->bits_per_pixel != 16 && mode->bits_per_pixel != 24 && mode->bits_per_pixel != 32) ||
	    !mode->xres || !mode->yres || mode->xres > 8192 || mode->yres > 8192 ||
	    !fixed->smem_len || fixed->smem_len > AIK_DISPLAY_LIMIT ||
	    (mode->xoffset + (uint64_t)mode->xres) * (mode->bits_per_pixel / 8) > fixed->line_length ||
	    (mode->yoffset + (uint64_t)mode->yres) * fixed->line_length > fixed->smem_len)
		return -1;
	return 0;
}

static int clip_rect(const struct fb_var_screeninfo *mode,
		     uint32_t rx, uint32_t ry, uint32_t rw, uint32_t rh,
		     uint32_t *x0, uint32_t *y0, uint32_t *x1, uint32_t *y1)
{
	if (!rw || !rh || rx >= mode->xres || ry >= mode->yres)
		return 0;
	*x0 = rx;
	*y0 = ry;
	*x1 = rw > mode->xres - rx ? mode->xres : rx + rw;
	*y1 = rh > mode->yres - ry ? mode->yres : ry + rh;
	return *x0 < *x1 && *y0 < *y1;
}

static void present(const struct aik_display_layout *layout, int tty, unsigned vt,
		    unsigned char *screen, const unsigned char *pixels,
		    uint32_t rx, uint32_t ry, uint32_t rw, uint32_t rh)
{
	const struct fb_var_screeninfo *mode = &layout->mode;
	uint32_t x0, y0, x1, y1;

	if (!rw || !rh) {
		x0 = 0;
		y0 = 0;
		x1 = mode->xres;
		y1 = mode->yres;
	} else if (!clip_rect(mode, rx, ry, rw, rh, &x0, &y0, &x1, &y1)) {
		return;
	}
	if (!is_graphical_seat(tty, vt))
		return;

	size_t bpp = mode->bits_per_pixel / 8;
	size_t stride = layout->fixed.line_length;
	size_t row_bytes = (size_t)(x1 - x0) * bpp;
	size_t offset = ((size_t)mode->yoffset + y0) * stride +
			((size_t)mode->xoffset + x0) * bpp;
	uint32_t rows = y1 - y0;

	for (uint32_t row = 0; row < rows; ++row, offset += stride) {
		if (row && !(row % 64) && !is_graphical_seat(tty, vt))
			break;
		memcpy(screen + offset, pixels + offset, row_bytes);
	}
}

static int inherit(int fd, int number)
{
	int copy = fcntl(fd, F_DUPFD_CLOEXEC, 10);

	if (copy < 0)
		return -1;
	int result = dup3(copy, number, 0);

	close(copy);
	return result;
}

static void launch(const struct passwd *account, const char *tty, int pixels, int control)
{
	char uid[32], gid[32];
	char *const args[] = { "/usr/bin/setpriv", "--reuid", uid, "--regid", gid, "--init-groups",
			       "--inh-caps=-all", LAUNCHER, (char *)tty, NULL };

	snprintf(uid, sizeof(uid), "%lu", (unsigned long)account->pw_uid);
	snprintf(gid, sizeof(gid), "%lu", (unsigned long)account->pw_gid);
	if (inherit(pixels, AIK_DISPLAY_PIXELS_FD) < 0 || inherit(control, AIK_DISPLAY_CONTROL_FD) < 0 ||
	    setenv("HOME", account->pw_dir, 1) || setenv("USER", account->pw_name, 1) ||
	    setenv("LOGNAME", account->pw_name, 1) || setenv("AIK_SEAT_DISPLAY", "broker", 1) ||
	    setenv("OCC_NETCFG_TOOLS", "1", 1) || setenv("OCC_READ_TOOLS", "1", 1) ||
	    setenv("OCC_RECALL_TOOL", "1", 1))
		_exit(3);
	execv(args[0], args);
	_exit(3);
}

static int relay(int fd, struct pointer_device *pointers, size_t pointer_count,
		 int tty, unsigned vt, pid_t child,
		 const struct aik_display_layout *layout, unsigned char *screen,
		 const unsigned char *pixels)
{
	struct pollfd events[1 + MAX_POINTERS];
	int status = 0, foreground = 0, dropped = 0;
	size_t live_pointers = pointer_count;

	events[0] = (struct pollfd){ .fd = fd, .events = POLLIN, .revents = 0 };
	for (size_t p = 0; p < pointer_count; ++p)
		events[1 + p] = (struct pollfd){ .fd = pointers[p].fd, .events = POLLIN, .revents = 0 };

	while (!stopping) {
		pid_t result = waitpid(child, &status, WNOHANG);

		if (result == child)
			return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
		if (result < 0 && errno != EINTR)
			return 1;
		if (poll(events, (nfds_t)(1 + pointer_count), 35) < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (events[0].revents & (POLLHUP | POLLERR | POLLNVAL))
			break;
		for (size_t p = 0; p < pointer_count; ++p) {
			if (pointers[p].fd >= 0 &&
			    (events[1 + p].revents & (POLLHUP | POLLERR | POLLNVAL))) {
				close(pointers[p].fd);
				pointers[p].fd = -1;
				events[1 + p].fd = -1;
				--live_pointers;
			}
		}
		if (!live_pointers)
			break;

		int active = is_graphical_seat(tty, vt);

		if (active != foreground) {
			struct input_event discard[32];

			for (size_t p = 0; p < pointer_count; ++p) {
				if (pointers[p].fd < 0)
					continue;
				for (unsigned reads = 0; reads < 16 &&
				     read(pointers[p].fd, discard, sizeof(discard)) > 0; ++reads)
					;
			}
			dropped = active;
			foreground = active;
		}
		if (events[0].revents & POLLIN) {
			int need_full = 0, has_rect = 0, peer_closed = 0;
			uint32_t ux0 = 0, uy0 = 0, ux1 = 0, uy1 = 0;

			for (unsigned batch = 0; batch < 32; ++batch) {
				union {
					unsigned char cmd;
					struct aik_display_present_rect rect;
				} msg;
				ssize_t n = recv(fd, &msg, sizeof(msg), MSG_DONTWAIT | MSG_TRUNC);

				if (n < 0) {
					if (errno == EAGAIN || errno == EINTR)
						break;
					peer_closed = 1;
					break;
				}
				if (n == 0) {
					peer_closed = 1;
					break;
				}
				if (!active)
					continue;
				if (n == 1 && msg.cmd == AIK_DISPLAY_PRESENT) {
					need_full = 1;
				} else if (n == (ssize_t)sizeof(msg.rect) &&
					   (msg.rect.cmd == AIK_DISPLAY_PRESENT_RECT ||
					    msg.rect.cmd == AIK_DISPLAY_PRESENT)) {
					if (!msg.rect.w || !msg.rect.h) {
						need_full = 1;
					} else if (!need_full) {
						uint32_t cx0, cy0, cx1, cy1;

						if (clip_rect(&layout->mode, msg.rect.x, msg.rect.y,
							      msg.rect.w, msg.rect.h,
							      &cx0, &cy0, &cx1, &cy1)) {
							if (!has_rect) {
								ux0 = cx0;
								uy0 = cy0;
								ux1 = cx1;
								uy1 = cy1;
								has_rect = 1;
							} else {
								if (cx0 < ux0)
									ux0 = cx0;
								if (cy0 < uy0)
									uy0 = cy0;
								if (cx1 > ux1)
									ux1 = cx1;
								if (cy1 > uy1)
									uy1 = cy1;
							}
						}
					}
				}
			}
			if (peer_closed)
				break;
			if (active) {
				if (need_full)
					present(layout, tty, vt, screen, pixels, 0, 0, 0, 0);
				else if (has_rect)
					present(layout, tty, vt, screen, pixels,
						ux0, uy0, ux1 - ux0, uy1 - uy0);
			}
		}
		for (size_t p = 0; p < pointer_count; ++p) {
			if (pointers[p].fd < 0 || !(events[1 + p].revents & POLLIN))
				continue;
			struct input_event input[31], output[32] = {0};
			ssize_t count = read(pointers[p].fd, input, sizeof(input));
			size_t used = 0;

			if (count < 0) {
				if (errno == EAGAIN || errno == EINTR)
					continue;
				close(pointers[p].fd);
				pointers[p].fd = -1;
				events[1 + p].fd = -1;
				--live_pointers;
				continue;
			}
			if (count == 0) {
				close(pointers[p].fd);
				pointers[p].fd = -1;
				events[1 + p].fd = -1;
				--live_pointers;
				continue;
			}
			if (!active)
				continue;
			if (dropped) {
				output[used].type = EV_SYN;
				output[used++].code = SYN_DROPPED;
			}
			for (size_t i = 0; i < (size_t)count / sizeof(input[0]); ++i) {
				if (!pointer_event(&input[i]))
					continue;
				struct input_event ev = input[i];

				if (ev.type == EV_ABS) {
					if (!pointers[p].has_abs)
						continue;
					if (ev.code == ABS_X)
						ev.value = normalize_abs(ev.value,
									 pointers[p].abs_x_min,
									 pointers[p].abs_x_max);
					else if (ev.code == ABS_Y)
						ev.value = normalize_abs(ev.value,
									 pointers[p].abs_y_min,
									 pointers[p].abs_y_max);
				}
				output[used++] = ev;
			}
			if (used)
				dropped = send(fd, output, used * sizeof(output[0]),
					       MSG_DONTWAIT | MSG_NOSIGNAL) < 0;
		}
		if (!live_pointers)
			break;
	}
	kill(child, SIGTERM);
	for (unsigned attempt = 0; attempt < 20; ++attempt) {
		if (waitpid(child, &status, WNOHANG) == child)
			return 1;
		usleep(10000);
	}
	kill(child, SIGKILL);
	while (waitpid(child, &status, 0) < 0 && errno == EINTR)
		;
	return 1;
}

int main(int argc, char **argv)
{
	struct aik_display_layout layout;
	struct sigaction action = { .sa_handler = stop };
	struct vt_stat active;
	struct pointer_device pointers[MAX_POINTERS];
	pid_t parent = getppid();
	int control[2], mode;
	unsigned vt;

	if (argc != 3 || getuid() || geteuid() || parent < 2 || strlen(argv[1]) != 9 ||
	    strncmp(argv[1], "/dev/tty", 8) || argv[1][8] < '1' || argv[1][8] > '3')
		return 3;
	vt = (unsigned)(argv[1][8] - '0');
	struct passwd *account = getpwnam(argv[2]);
	int tty = open(argv[1], O_RDWR | O_NOFOLLOW | O_CLOEXEC | O_NOCTTY);

	if (!account || !account->pw_uid || tty < 0 || tcgetsid(tty) != getsid(0) ||
	    tcgetpgrp(tty) != getpgrp() || ioctl(tty, VT_GETSTATE, &active) || active.v_active != vt ||
	    ioctl(tty, KDGETMODE, &mode) || mode != KD_TEXT)
		return 3;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGTERM, &action, NULL) || sigaction(SIGHUP, &action, NULL) ||
	    sigaction(SIGINT, &action, NULL) || prctl(PR_SET_PDEATHSIG, SIGTERM) || parent != getppid())
		return 3;
	int fb = open("/dev/fb0", O_RDWR | O_NOFOLLOW | O_CLOEXEC);
	size_t pointer_count = open_pointer(pointers, MAX_POINTERS);
	int shared = memfd_create("aik-seat-pixels", MFD_CLOEXEC | MFD_ALLOW_SEALING);

	if (!pointer_count || shared < 0 || framebuffer(fb, &layout) ||
	    ftruncate(shared, layout.fixed.smem_len) ||
	    fcntl(shared, F_ADD_SEALS, F_SEAL_GROW | F_SEAL_SHRINK | F_SEAL_SEAL) ||
	    socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, control))
		return 3;
	unsigned char *screen = mmap(NULL, layout.fixed.smem_len, PROT_WRITE, MAP_SHARED, fb, 0);
	const unsigned char *pixels = mmap(NULL, layout.fixed.smem_len, PROT_READ, MAP_SHARED, shared, 0);

	if (screen == MAP_FAILED || pixels == MAP_FAILED ||
	    send(control[0], &layout, sizeof(layout), MSG_NOSIGNAL) != sizeof(layout))
		return 3;
	pid_t child = fork();

	if (!child)
		launch(account, argv[1], shared, control[1]);
	if (child < 0)
		return 3;
	close(control[1]);
	int status = relay(control[0], pointers, pointer_count, tty, vt, child, &layout, screen, pixels);

	if (is_graphical_seat(tty, vt)) {
		struct vt_mode reset = { .mode = VT_AUTO };
		(void)ioctl(tty, KDSETMODE, KD_TEXT);
		(void)ioctl(tty, VT_SETMODE, &reset);
	}
	return status;
}
