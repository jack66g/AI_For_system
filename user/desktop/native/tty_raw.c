/* SPDX-License-Identifier: GPL-2.0 */
#include "tty_raw.h"

void dsk_terminal_raw(int seat, struct termios *input)
{
	input->c_lflag &= ~(ICANON | ECHO | IEXTEN);
	input->c_iflag &= ~(IXON | IXOFF);
	if (seat) {
		/* The seat path has no layer that turns a signal back into a
		 * key, and the session shares the console's foreground process
		 * group: with ISIG left on, one Ctrl+C, Ctrl+Z or Ctrl+\ of
		 * the window is INTR, SIGTSTP or SIGQUIT for login and the
		 * console too, and the whole session dies. These bytes are
		 * keys like any other here, the desktop has no quit or
		 * suspend of its own, and the exit restores the tty whole.
		 * BRKINT is the one input flag besides ISIG that signals the
		 * group, on a break condition no keyboard sends. The preview
		 * keeps ISIG: the terminal is its signal layer. */
		input->c_lflag &= ~ISIG;
		input->c_iflag &= ~BRKINT;
	}
	input->c_cc[VMIN] = 1;
	input->c_cc[VTIME] = 0;
}
