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

static int open_pointer(void)
{
	for (unsigned index = 0; index < 256; ++index) {
		char path[40];
		unsigned long axes[REL_MAX / WORD_BITS + 1] = {0};
		unsigned long keys[KEY_MAX / WORD_BITS + 1] = {0};

		snprintf(path, sizeof(path), "/dev/input/event%u", index);
		int fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);

		if (fd < 0)
			continue;
		if (ioctl(fd, EVIOCGBIT(EV_REL, sizeof(axes)), axes) >= 0 &&
		    ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) >= 0 &&
		    BIT_IN(axes, REL_X) && BIT_IN(axes, REL_Y) && BIT_IN(keys, BTN_LEFT))
			return fd;
		close(fd);
	}
	return -1;
}

static int pointer_event(const struct input_event *event)
{
	switch (event->type) {
	case EV_SYN: return event->code == SYN_REPORT || event->code == SYN_DROPPED;
	case EV_REL: return event->code == REL_X || event->code == REL_Y || event->code == REL_WHEEL;
	case EV_KEY: return event->code == BTN_LEFT || event->code == BTN_RIGHT;
	default: return 0;
	}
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

static void present(const struct aik_display_layout *layout, int tty, unsigned vt,
		    unsigned char *screen, const unsigned char *pixels)
{
	const struct fb_var_screeninfo *mode = &layout->mode;
	size_t stride = layout->fixed.line_length;
	size_t width = mode->xres * (mode->bits_per_pixel / 8);
	size_t offset = mode->yoffset * stride + mode->xoffset * (mode->bits_per_pixel / 8);

	for (unsigned row = 0; row < mode->yres; ++row, offset += stride) {
		if (!(row % 16) && !is_graphical_seat(tty, vt))
			break;
		memcpy(screen + offset, pixels + offset, width);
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

static int relay(int fd, int pointer, int tty, unsigned vt, pid_t child,
		 const struct aik_display_layout *layout, unsigned char *screen, const unsigned char *pixels)
{
	struct pollfd events[] = {{fd, POLLIN, 0}, {pointer, POLLIN, 0}};
	int status = 0, foreground = 0, dropped = 0;

	while (!stopping) {
		pid_t result = waitpid(child, &status, WNOHANG);

		if (result == child)
			return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
		if (result < 0 && errno != EINTR)
			return 1;
		if (poll(events, 2, 35) < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if ((events[0].revents | events[1].revents) & (POLLHUP | POLLERR | POLLNVAL))
			break;
		int active = is_graphical_seat(tty, vt);

		if (active != foreground) {
			struct input_event discard[32];

			for (unsigned reads = 0; reads < 16 && read(pointer, discard, sizeof(discard)) > 0; ++reads)
				;
			dropped = active;
			foreground = active;
		}
		if (events[0].revents & POLLIN) {
			unsigned char command;

			if (recv(fd, &command, 1, MSG_DONTWAIT) <= 0)
				break;
			if (active && command == AIK_DISPLAY_PRESENT)
				present(layout, tty, vt, screen, pixels);
		}
		if (events[1].revents & POLLIN) {
			struct input_event input[31], output[32] = {0};
			ssize_t count = read(pointer, input, sizeof(input));
			size_t used = 0;

			if (count <= 0 || !active)
				continue;
			if (dropped) {
				output[used].type = EV_SYN;
				output[used++].code = SYN_DROPPED;
			}
			for (size_t i = 0; i < (size_t)count / sizeof(input[0]); ++i)
				if (pointer_event(&input[i]))
					output[used++] = input[i];
			if (used)
				dropped = send(fd, output, used * sizeof(output[0]),
					       MSG_DONTWAIT | MSG_NOSIGNAL) < 0;
		}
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
	int pointer = open_pointer();
	int shared = memfd_create("aik-seat-pixels", MFD_CLOEXEC | MFD_ALLOW_SEALING);

	if (pointer < 0 || shared < 0 || framebuffer(fb, &layout) ||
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
	int status = relay(control[0], pointer, tty, vt, child, &layout, screen, pixels);

	if (is_graphical_seat(tty, vt)) {
		struct vt_mode reset = { .mode = VT_AUTO };
		(void)ioctl(tty, KDSETMODE, KD_TEXT);
		(void)ioctl(tty, VT_SETMODE, &reset);
	}
	return status;
}
