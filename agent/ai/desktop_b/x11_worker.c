/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "app_catalog.h"
#include "desktop/component_lease.h"
#include "x11_wire.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>

static pid_t server, application;
static int managed_app;
static char temp[] = "/tmp/aik-x11-XXXXXX";
static char authority[sizeof(temp) + sizeof("/authority")];
static volatile sig_atomic_t stopping;

static void stop_on_signal(int number)
{
	(void)number;
	stopping = 1;
}

static void terminate(pid_t pid)
{
	if (pid <= 0 || waitpid(pid, NULL, WNOHANG) != 0)
		return;
	kill(pid, SIGTERM);
	for (int i = 0; i < 15; ++i) {
		nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
		if (waitpid(pid, NULL, WNOHANG) == pid)
			return;
	}
	kill(pid, SIGKILL);
	while (waitpid(pid, NULL, 0) < 0 && errno == EINTR)
		;
}

static void cleanup(void)
{
	unlink(authority);
	rmdir(temp);
	/* The foreground child remains waitable until its group has been stopped. */
	if (managed_app && application > 0 && getpgid(application) == application) {
		kill(-application, SIGTERM);
		struct timespec remaining = { .tv_nsec = 150000000 };
		while (nanosleep(&remaining, &remaining) && errno == EINTR)
			;
		kill(-application, SIGKILL);
		while (waitpid(-application, NULL, 0) > 0 || errno == EINTR)
			;
	}
	terminate(application);
	terminate(server);
}

static int make_authority(void)
{
	/* FamilyWild and empty address/number for the private display chosen by Xvfb. */
	static const unsigned char head[] = { 255, 255, 0, 0, 0, 0, 0, 18 };
	static const char method[] = "MIT-MAGIC-COOKIE-1";
	static const unsigned char length[] = { 0, 16 };
	unsigned char cookie[16];
	FILE *file;

	if (getentropy(cookie, sizeof(cookie)) ||
	    !(file = fopen(authority, "wbx")))
		return -1;
	int ok = fwrite(head, 1, sizeof(head), file) == sizeof(head) &&
		fwrite(method, 1, sizeof(method) - 1, file) == sizeof(method) - 1 &&
		fwrite(length, 1, sizeof(length), file) == sizeof(length) &&
		fwrite(cookie, 1, sizeof(cookie), file) == sizeof(cookie);

	explicit_bzero(cookie, sizeof(cookie));
	return fclose(file) || !ok ? -1 : 0;
}

static pid_t run_child(char *const args[], int report)
{
	pid_t supervisor = getpid();
	pid_t pid = fork();

	if (pid)
		return pid;
	if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != supervisor)
		_exit(127);
	int null = open("/dev/null", O_RDWR | O_CLOEXEC);

	if (null < 0 || dup2(null, 0) < 0 || dup2(null, 1) < 0 || dup2(null, 2) < 0)
		_exit(127);
	close(null);
	if (report >= 0 && dup2(report, 3) < 0)
		_exit(127);
	if (report < 0)
		close(3);
	if (close_range(4, ~0u, 0))
		_exit(127);
	if (report >= 0) {
		char *const environment[] = { "LANG=C.UTF-8", "PATH=/usr/local/bin:/usr/bin:/bin",
			"HOME=/dev/null", "XDG_CACHE_HOME=/dev/null", NULL };

		execve(args[0], args, environment);
	} else {
		execv(args[0], args);
	}
	_exit(127);
}

static int64_t monotonic_ms(void)
{
	struct timespec time;

	if (clock_gettime(CLOCK_MONOTONIC, &time))
		return -1;
	return (int64_t)time.tv_sec * 1000 + time.tv_nsec / 1000000;
}

static int display_number(int fd, char number[8])
{
	struct pollfd wait[] = { { fd, POLLIN, 0 }, { STDIN_FILENO, 0, 0 } };
	int64_t start = monotonic_ms();
	size_t used = 0;

	if (start < 0)
		return -1;
	/* The server may write the digits and newline in separate writes. */
	while (used < 7) {
		int64_t now = monotonic_ms();

		if (now < 0 || now >= start + 10000)
			return -1;
		int ready = poll(wait, 2, (int)(start + 10000 - now));

		if (ready < 0 && errno == EINTR && !stopping)
			continue;
		if (ready <= 0 || !(wait[0].revents & POLLIN) || wait[1].revents)
			return -1;
		ssize_t bytes = read(fd, number + used, 7 - used);

		if (bytes <= 0)
			return -1;
		used += (size_t)bytes;
		if (number[used - 1] == '\n') {
			number[used - 1] = 0;
			return used > 1 && strspn(number, "0123456789") == used - 1 ? 0 : -1;
		}
	}
	return -1;
}

static Display *start_server(const char *executable)
{
	char screen[32], number[16], display[20];
	char *const args[] = {
		(char *)executable, "-displayfd", "3", "-screen", "0", screen,
		"-nolisten", "tcp", "-noreset", "-auth", authority, NULL,
	};
	int ready[2];

	if (snprintf(screen, sizeof(screen), "%dx%dx24", AIK_X11_WIDTH, AIK_X11_HEIGHT) < 0 ||
	    pipe2(ready, O_CLOEXEC))
		return NULL;
	server = run_child(args, ready[1]);
	close(ready[1]);
	int ready_number = server > 0 ? display_number(ready[0], number) : -1;

	close(ready[0]);
	if (ready_number)
		return NULL;
	snprintf(display, sizeof(display), ":%s", number);
	if (setenv("DISPLAY", display, 1))
		return NULL;
	return XOpenDisplay(display);
}

static int send_frame(const unsigned char *rgb, int extended)
{
	struct aik_x11_message update = { AIK_X11_VERSION,
		extended ? AIK_X11_FRAME_INPUT : AIK_X11_FRAME, AIK_X11_WIDTH, AIK_X11_HEIGHT };
	struct iovec iov = { &update, sizeof(update) };
	union {
		struct cmsghdr align;
		char data[CMSG_SPACE(sizeof(int))];
	} control = {0};
	struct msghdr message = { .msg_iov = &iov, .msg_iovlen = 1,
		.msg_control = control.data, .msg_controllen = sizeof(control.data) };
	struct cmsghdr *rights = CMSG_FIRSTHDR(&message);
	int fd = memfd_create("aik-x11-frame", MFD_CLOEXEC | MFD_ALLOW_SEALING);
	int rc = -1;

	if (fd < 0)
		return -1;
	if (write(fd, rgb, AIK_X11_BYTES) != AIK_X11_BYTES || fcntl(fd, F_ADD_SEALS,
	    F_SEAL_SEAL | F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_WRITE))
		goto done;
	rights->cmsg_level = SOL_SOCKET;
	rights->cmsg_type = SCM_RIGHTS;
	rights->cmsg_len = CMSG_LEN(sizeof(fd));
	memcpy(CMSG_DATA(rights), &fd, sizeof(fd));
	if (sendmsg(STDOUT_FILENO, &message, MSG_DONTWAIT | MSG_NOSIGNAL) == sizeof(update))
		rc = 1;
	else if (errno == EAGAIN || errno == EINTR)
		rc = 0;
done:
	close(fd);
	return rc;
}

static unsigned channel(unsigned long pixel, unsigned long mask)
{
	if (!mask)
		return 0;
	unsigned shift = (unsigned)__builtin_ctzl(mask);

	return (unsigned)(((pixel & mask) >> shift) * 255 / (mask >> shift));
}

static int render(Display *display, unsigned char *rgb)
{
	XImage *image = XGetImage(display, DefaultRootWindow(display), 0, 0, AIK_X11_WIDTH,
				  AIK_X11_HEIGHT, AllPlanes, ZPixmap);

	if (!image)
		return -1;
	for (int y = 0; y < AIK_X11_HEIGHT; ++y)
		for (int x = 0; x < AIK_X11_WIDTH; ++x) {
			unsigned long pixel = XGetPixel(image, x, y);

			*rgb++ = (unsigned char)channel(pixel, image->red_mask);
			*rgb++ = (unsigned char)channel(pixel, image->green_mask);
			*rgb++ = (unsigned char)channel(pixel, image->blue_mask);
		}
	XDestroyImage(image);
	return 0;
}

static KeySym key_symbol(unsigned key, int extended)
{
	static const KeySym special[] = {
		XK_BackSpace, XK_Delete, XK_Up, XK_Down, XK_Left, XK_Right,
		XK_Home, XK_End, XK_Page_Up, XK_Page_Down, XK_Insert,
	};

	if (key == 9 || key == 13)
		return key == 9 ? XK_Tab : XK_Return;
	if (key >= ' ' && key <= '~')
		return key;
	if (extended && key >= AIK_X11_BACKSPACE && key <= AIK_X11_INSERT)
		return special[key - AIK_X11_BACKSPACE];
	return NoSymbol;
}

static void tap_key(Display *display, KeySym symbol)
{
	KeyCode key = XKeysymToKeycode(display, symbol);
	XKeyEvent lookup = { .display = display, .keycode = key };
	KeyCode shift = 0;

	if (!key)
		return;
	if (XLookupKeysym(&lookup, 0) != symbol) {
		if (XLookupKeysym(&lookup, 1) != symbol || !(shift = XKeysymToKeycode(display, XK_Shift_L)))
			return;
		XTestFakeKeyEvent(display, shift, True, CurrentTime);
	}
	XTestFakeKeyEvent(display, key, True, CurrentTime);
	XTestFakeKeyEvent(display, key, False, CurrentTime);
	if (shift)
		XTestFakeKeyEvent(display, shift, False, CurrentTime);
}

static void pointer_buttons(Display *display, unsigned *held, unsigned next)
{
	unsigned changed = *held ^ next;

	if (changed & AIK_X11_LEFT)
		XTestFakeButtonEvent(display, 1, !!(next & AIK_X11_LEFT), CurrentTime);
	if (changed & AIK_X11_RIGHT)
		XTestFakeButtonEvent(display, 3, !!(next & AIK_X11_RIGHT), CurrentTime);
	*held = next;
}

static int input(Display *display, int extended, unsigned *held)
{
	struct aik_x11_message event;
	ssize_t bytes = recv(STDIN_FILENO, &event, sizeof(event), MSG_TRUNC | MSG_DONTWAIT);

	if (bytes < 0 && (errno == EAGAIN || errno == EINTR))
		return 0;
	if (bytes != sizeof(event) || event.version != AIK_X11_VERSION)
		return -1;
	if (event.event == AIK_X11_KEY) {
		KeySym symbol = key_symbol(event.x, extended);

		if (event.y || symbol == NoSymbol)
			return -1;
		tap_key(display, symbol);
		return 1;
	}
	if (extended && event.event == AIK_X11_RELEASE && !event.x && !event.y) {
		pointer_buttons(display, held, 0);
		return 1;
	}

	unsigned x = event.x, buttons = 0;

	if (extended && event.event == AIK_X11_POINTER) {
		buttons = x >> AIK_X11_BUTTON_SHIFT;
		x &= AIK_X11_COORD_MASK;
	}
	if (x >= AIK_X11_WIDTH || event.y >= AIK_X11_HEIGHT || buttons & ~(AIK_X11_LEFT | AIK_X11_RIGHT))
		return -1;
	if (extended && event.event == AIK_X11_POINTER) {
		XTestFakeMotionEvent(display, 0, (int)x, (int)event.y, CurrentTime);
		pointer_buttons(display, held, buttons);
		return 1;
	}
	if (event.event != AIK_X11_CLICK &&
	    (!extended || (event.event != AIK_X11_SCROLL_UP && event.event != AIK_X11_SCROLL_DOWN)))
		return -1;
	unsigned button = event.event == AIK_X11_CLICK ? 1 : event.event == AIK_X11_SCROLL_UP ? 4 : 5;

	XTestFakeMotionEvent(display, 0, (int)x, (int)event.y, CurrentTime);
	XTestFakeButtonEvent(display, button, True, CurrentTime);
	XTestFakeButtonEvent(display, button, False, CurrentTime);
	return 1;
}

static int focus_window(Display *display)
{
	Window root = DefaultRootWindow(display), parent, result, *children = NULL;
	unsigned count = 0;
	int focused = 0;

	if (XQueryTree(display, root, &result, &parent, &children, &count) && count) {
		XWindowAttributes info;
		Window window = children[count - 1];

		if (XGetWindowAttributes(display, window, &info) && info.map_state == IsViewable) {
			XSetInputFocus(display, window, RevertToParent, CurrentTime);
			focused = 1;
		}
	}
	if (children)
		XFree(children);
	return focused;
}

static int loop(Display *display, int extended)
{
	unsigned char *rgb = malloc(AIK_X11_BYTES), *previous = malloc(AIK_X11_BYTES);
	int have_frame = 0, rc = -1;
	int64_t start = monotonic_ms(), paint_at = start, last_paint = start;
	unsigned held = 0;

	if (rgb && previous && start >= 0) {
		while (!stopping) {
			siginfo_t info = {0};

			if (waitid(P_PID, (id_t)application, &info, WEXITED | WNOHANG | WNOWAIT) || info.si_pid)
				break;
			int64_t now = monotonic_ms();

			if (now < 0 || (!have_frame && now - start >= 6000))
				break;
			struct pollfd pipe = { STDIN_FILENO, POLLIN, 0 };
			int polled = poll(&pipe, 1, paint_at > now ? (int)(paint_at - now) : 0);

			if (polled < 0 && errno == EINTR)
				continue;
			if (polled < 0 || pipe.revents & (POLLHUP | POLLERR | POLLNVAL))
				break;
			if (pipe.revents & POLLIN) {
				int received = 1;

				for (int i = 0; i < 64 && received > 0; ++i)
					received = input(display, extended, &held);
				if (received < 0)
					break;
				XFlush(display);
				if (paint_at > last_paint + 35)
					paint_at = last_paint + 35;
			}
			now = monotonic_ms();
			if (now < 0)
				break;
			if (now < paint_at)
				continue;
			last_paint = now;
			paint_at = now + 180;
			if (!have_frame && !focus_window(display))
				continue;
			if (render(display, rgb))
				break;
			if (!have_frame || memcmp(rgb, previous, AIK_X11_BYTES)) {
				int sent = send_frame(rgb, extended);

				if (sent < 0)
					break;
				if (sent) {
					memcpy(previous, rgb, AIK_X11_BYTES);
					have_frame = 1;
				}
			}
		}
		rc = have_frame ? 0 : -1;
	}
	free(rgb);
	free(previous);
	return rc;
}

static int ignore_window_race(Display *display, XErrorEvent *error)
{
	(void)display;
	(void)error;
	return 0;
}

int main(int argc, char **argv)
{
	char *const clock[] = { "/usr/bin/xclock", "-geometry", "640x400+0+0", "-update", "1", NULL };
	char *const message[] = { "/usr/bin/xmessage", "-geometry", "330x148+158+112", "-buttons", "OK:0",
		"-default", "OK", "AIKernel compatible window input test", NULL };
	const char *executable = argc >= 3 ? argv[2] : "/usr/bin/Xvfb";

	const char *request = getenv(AIK_X11_INPUT_ENV);
	int extended = request && !strcmp(request, "1");

	managed_app = argc == 5 && !strcmp(argv[1], "desktop");
	if (geteuid() == 0 || argc < 2 || executable[0] != '/' ||
	    (!managed_app && (argc > 3 || (strcmp(argv[1], "clock") && strcmp(argv[1], "message")))) ||
	    desktop_named_lease("desktop-x11", "aik-x11-compat") ||
	    !mkdtemp(temp))
		return 1;
	snprintf(authority, sizeof(authority), "%s/authority", temp);
	atexit(cleanup);
	umask(0077);
	struct sigaction action = { .sa_handler = stop_on_signal };

	sigemptyset(&action.sa_mask);
	if (sigaction(SIGTERM, &action, NULL) || sigaction(SIGINT, &action, NULL) ||
	    (!managed_app && (clearenv() || setenv("LANG", "C.UTF-8", 1) ||
			      setenv("HOME", "/dev/null", 1) || setenv("XDG_CACHE_HOME", "/dev/null", 1))) ||
	    (managed_app && prctl(PR_SET_CHILD_SUBREAPER, 1)) ||
	    setenv("PATH", "/usr/local/bin:/usr/bin:/bin", 1) ||
	    setenv("DBUS_SESSION_BUS_ADDRESS", "disabled:", 1) ||
	    setenv("XAUTHORITY", authority, 1) || make_authority())
		return 1;
	Display *display = start_server(executable);

	if (!display)
		return 1;
	int event, error, major, minor;

	XSetErrorHandler(ignore_window_race);
	if (!XTestQueryExtension(display, &event, &error, &major, &minor) ||
	    fcntl(ConnectionNumber(display), F_SETFD, FD_CLOEXEC)) {
		XCloseDisplay(display);
		return 1;
	}
	application = managed_app ? app_catalog_launch_private(argv[3], argv[4]) :
		run_child(!strcmp(argv[1], "clock") ? clock : message, -1);
	int rc = application > 0 ? loop(display, extended) : -1;

	XCloseDisplay(display);
	return rc ? 1 : 0;
}
