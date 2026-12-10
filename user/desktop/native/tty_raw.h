/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_NATIVE_TTY_RAW_H
#define AIK_NATIVE_TTY_RAW_H
#include <termios.h>

/* The terminal settings the desktop reads its keys on, starting from the
 * settings the tty already has: the usual raw-typing flags, and - on the
 * console-seat path, where the session shares the foreground process group
 * with login and the console and nothing turns a signal back into a key -
 * the flags that would hand a byte to the whole group as a signal. `seat`
 * selects that path; the preview keeps the terminal's own ISIG. */
void dsk_terminal_raw(int seat, struct termios *input);
#endif
