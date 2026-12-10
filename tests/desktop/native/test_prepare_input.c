/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_prepare_input.c - the terminal settings the desktop session runs on.
 *
 * On the console seat the session shares tty1's foreground process group
 * with login, the console and the seat display, and nothing on that path
 * turns a signal back into a key: one Ctrl+C typed into the window used to
 * be INTR for the whole group and took the session down. The flags are
 * decided in dsk_terminal_raw(), the one call prepare_input() applies to
 * the tty before it reads keys (the exit path restores the saved struct
 * unchanged). This test runs that call on the slave end of a pty, never on
 * a real tty: the slave is set the way the login card leaves tty1 (isig
 * icanon echo iexten ixon), and every flag is read back from the pty.
 */
#define _DEFAULT_SOURCE 1
#include "tty_raw.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <pty.h>

static size_t g_pass, g_fail;

static void check_line(int ok, const char *file, int line, const char *fmt, ...)
{
	va_list ap;

	if (ok) {
		++g_pass;
		return;
	}
	++g_fail;
	printf("FAIL %s:%d: ", file, line);
	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
	putchar('\n');
	fflush(stdout);
}

#define CHECK(cond, ...) check_line(!!(cond), __FILE__, __LINE__, __VA_ARGS__)

/* The way the login card leaves tty1, and a non-default block timing to see
 * it change. */
static void login_card_settings(struct termios *t)
{
	t->c_lflag |= ISIG | ICANON | ECHO | IEXTEN;
	t->c_iflag |= IXON | IXOFF | BRKINT;
	t->c_cc[VMIN] = 5;
	t->c_cc[VTIME] = 9;
}

/* The flags a seat session must not keep, and the block timing it needs. */
static void check_raw(const struct termios *t, const char *what)
{
	CHECK(!(t->c_lflag & ISIG), "%s: ISIG is cleared", what);
	CHECK(!(t->c_lflag & ICANON), "%s: ICANON is cleared", what);
	CHECK(!(t->c_lflag & ECHO), "%s: ECHO is cleared", what);
	CHECK(!(t->c_lflag & IEXTEN), "%s: IEXTEN is cleared", what);
	CHECK(!(t->c_iflag & IXON), "%s: IXON is cleared", what);
	CHECK(!(t->c_iflag & IXOFF), "%s: IXOFF is cleared", what);
	CHECK(!(t->c_iflag & BRKINT), "%s: BRKINT is cleared (a break would signal the group too)", what);
	CHECK(t->c_cc[VMIN] == 1, "%s: VMIN is 1", what);
	CHECK(t->c_cc[VTIME] == 0, "%s: VTIME is 0", what);
}

int main(void)
{
	struct termios saved, input, now;
	int master, slave;
	int fails;

	if (openpty(&master, &slave, NULL, NULL, NULL) != 0) {
		fputs("test_prepare_input: cannot open a pty\n", stderr);
		return 2;
	}
	if (tcgetattr(slave, &saved) != 0) {
		fputs("test_prepare_input: cannot read the pty settings\n", stderr);
		return 2;
	}
	login_card_settings(&saved);
	if (tcsetattr(slave, TCSANOW, &saved) != 0) {
		fputs("test_prepare_input: cannot set the pty settings\n", stderr);
		return 2;
	}

	/* The seat path: prepare_input calls dsk_terminal_raw with the seat on
	 * and puts the result on the tty; nothing that hands a byte to the
	 * whole process group as a signal stays on. */
	input = saved;
	dsk_terminal_raw(1, &input);
	check_raw(&input, "the seat settings");
	CHECK(tcsetattr(slave, TCSANOW, &input) == 0, "the seat settings go on the pty");
	CHECK(tcgetattr(slave, &now) == 0, "and can be read back");
	check_raw(&now, "the pty under a seat session");
	CHECK((now.c_lflag & ~saved.c_lflag) == 0, "no lflag outside the saved ones was touched");
	CHECK(now.c_cflag == saved.c_cflag, "the line flags are untouched");

	/* The exit path: the struct prepare_input saved goes back on whole. */
	CHECK(tcsetattr(slave, TCSANOW, &saved) == 0, "the exit restores the saved settings");
	CHECK(tcgetattr(slave, &now) == 0, "and they can be read back");
	CHECK(now.c_lflag == saved.c_lflag, "the exit restores the lflags");
	CHECK(now.c_iflag == saved.c_iflag, "the exit restores the iflags");
	CHECK(now.c_cflag == saved.c_cflag && now.c_ospeed == saved.c_ospeed,
	      "the exit restores the line");
	CHECK(now.c_cc[VMIN] == saved.c_cc[VMIN] && now.c_cc[VTIME] == saved.c_cc[VTIME],
	      "the exit restores the block timing");
	CHECK((now.c_lflag & ISIG) && (now.c_lflag & ICANON) && (now.c_lflag & ECHO) &&
	      (now.c_lflag & IEXTEN), "the login card's flags are all back");

	/* The preview path keeps ISIG: the terminal is its signal layer, and
	 * the signalfd of the preview handles the real signals. */
	input = saved;
	dsk_terminal_raw(0, &input);
	CHECK(input.c_lflag & ISIG, "the preview keeps ISIG");
	CHECK(!(input.c_lflag & ICANON) && !(input.c_lflag & ECHO) && !(input.c_lflag & IEXTEN),
	      "the preview still types raw");
	CHECK(!(input.c_iflag & IXON) && !(input.c_iflag & IXOFF),
	      "the preview still stops the flow keys");
	CHECK((input.c_iflag & BRKINT) == (saved.c_iflag & BRKINT) && (input.c_lflag & ISIG),
	      "the preview touches no signal flag");
	CHECK(input.c_cc[VMIN] == 1 && input.c_cc[VTIME] == 0, "the preview blocks on one byte");
	CHECK(tcsetattr(slave, TCSANOW, &input) == 0 && tcgetattr(slave, &now) == 0,
	      "the preview settings go on the pty");
	CHECK(now.c_lflag & ISIG, "ISIG is on the pty under the preview too");

	close(slave);
	close(master);
	fails = (int)g_fail;
	printf("\ntest_prepare_input: %zu checks, %zu passed, %zu failed, 0 skipped\n",
	       g_pass + g_fail, g_pass, g_fail);
	printf("test_prepare_input: %s\n", g_fail ? "FAIL" : "PASS");
	return fails ? 1 : 0;
}
