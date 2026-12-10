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
#define MAX_KEYBOARDS 16

struct pointer_device {
	int fd;
	int has_abs;
	int32_t abs_x_min, abs_x_max;
	int32_t abs_y_min, abs_y_max;
};

/* A keyboard is never polled: the proxy only asks it for its state bitmap, so
 * this keeps just the fd. owned says the pointer list does not also hold the
 * fd, so a device that goes away is closed exactly once. */
struct keyboard_device {
	int fd, owned;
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

/* A node counts as a keyboard for this feature when it can report at least one
 * Ctrl key: those are the only key bits a click stamp looks at. */
static int keyboard_candidate(const unsigned long *ev_bits, const unsigned long *key_bits)
{
	return BIT_IN(ev_bits, EV_KEY) &&
	       (BIT_IN(key_bits, KEY_LEFTCTRL) || BIT_IN(key_bits, KEY_RIGHTCTRL));
}

/* Keyboards join once, at startup: the same event nodes open_pointer scanned,
 * the ones with a Ctrl key kept. A node already held as a pointer (a wireless
 * combo receiver) lends the fd the pointer list has, so no node is opened
 * twice. A keyboard that will not open or probe is not fatal - without one the
 * clicks simply stay as they are. */
static size_t open_keyboards(struct pointer_device *pointers, size_t pointer_count,
			     struct keyboard_device *keys, size_t capacity)
{
	size_t count = 0;

	for (unsigned index = 0; index < 256 && count < capacity; ++index) {
		char path[40];
		unsigned long ev_bits[EV_MAX / WORD_BITS + 1] = {0};
		unsigned long key_bits[KEY_MAX / WORD_BITS + 1] = {0};
		struct stat node, held;
		struct keyboard_device dev = { .fd = -1, .owned = 1 };
		int fd, lent = 0;

		snprintf(path, sizeof(path), "/dev/input/event%u", index);
		fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
		if (fd < 0)
			continue;
		if (ioctl(fd, EVIOCGBIT(0, sizeof(ev_bits)), ev_bits) < 0 ||
		    ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits) < 0 ||
		    !keyboard_candidate(ev_bits, key_bits) || fstat(fd, &node)) {
			close(fd);
			continue;
		}
		for (size_t p = 0; p < pointer_count && !lent; ++p) {
			if (pointers[p].fd >= 0 && !fstat(pointers[p].fd, &held) &&
			    held.st_rdev == node.st_rdev) {
				close(fd);
				dev.fd = pointers[p].fd;
				dev.owned = 0;
				lent = 1;
			}
		}
		if (!lent)
			dev.fd = fd;
		keys[count++] = dev;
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

/* A key value is (type << 8) | value, type 1 being a function key F(value). Only F200-F255
 * are taken, and they are empty by default. */
#define KEYMAP_FN 0x0100
#define FUNC_FIRST 200
#define FUNC_LAST 255
#define KEYMAP_STRING_MAX 512

/* One keymap entry: keymap table (modifier mask) and keycode -> a sequence the desktop knows. */
struct combo_key {
	unsigned char table, key;
	const char *text;
};

/*
 * The built-in keymap translates the Shift and Ctrl chords into the same bytes as the
 * unmodified keys, so the desktop (aik_input_parse_sequence) cannot tell Shift+arrow from
 * arrow, or Ctrl+Enter from Enter. Before the desktop starts, the entries below are pointed
 * at function slots holding the sequences it does know; the old values go back when it exits.
 * The keymap and the function strings are shared by the whole machine, not kept per VT:
 * while the desktop session is up, the other consoles (tty2, say) report the same strings
 * for these chords. That is accepted.
 */
static const struct combo_key combo_keys[] = {
	{ 4, 28, "\x1b[13;5u" },
	{ 5, 28, "\x1b[13;5u" },
	{ 4, 96, "\x1b[13;5u" },
	{ 5, 96, "\x1b[13;5u" },
	{ 1, 105, "\x1b[1;2D" },
	{ 1, 106, "\x1b[1;2C" },
	{ 1, 102, "\x1b[1;2H" },
	{ 1, 107, "\x1b[1;2F" },
	{ 1, 15, "\x1b[Z" },
	/* The desktop does not know a shifted up or down key: report them unshifted, so they
	 * are at least not dead (Shift+Down is 0x020b by default, which scrolls the console back
	 * and gives the desktop nothing). */
	{ 1, 103, "\x1b[A" },
	{ 1, 104, "\x1b[B" },
};
#define COMBO_COUNT (sizeof(combo_keys) / sizeof(combo_keys[0]))

/*
 * Console keymap access: in the product it is ioctl on /dev/ttyN, the unit test passes a fake.
 * All four functions return 0 or -1.
 */
struct keymap_io {
	int (*get_entry)(void *ctx, unsigned char table, unsigned char key, unsigned short *value);
	int (*set_entry)(void *ctx, unsigned char table, unsigned char key, unsigned short value);
	int (*get_string)(void *ctx, unsigned char func, char *text, size_t size);
	int (*set_string)(void *ctx, unsigned char func, const char *text);
};

/* No request completes halfway: one interrupted by a signal (no SA_RESTART) is retried. */
static int kbd_ioctl(int fd, unsigned long request, void *arg)
{
	while (ioctl(fd, request, arg)) {
		if (errno != EINTR)
			return -1;
	}
	return 0;
}

static int kbd_get_entry(void *ctx, unsigned char table, unsigned char key, unsigned short *value)
{
	struct kbentry entry = { .kb_table = table, .kb_index = key };

	if (kbd_ioctl(*(int *)ctx, KDGKBENT, &entry))
		return -1;
	*value = entry.kb_value;
	return 0;
}

static int kbd_set_entry(void *ctx, unsigned char table, unsigned char key, unsigned short value)
{
	struct kbentry entry = { .kb_table = table, .kb_index = key, .kb_value = value };

	return kbd_ioctl(*(int *)ctx, KDSKBENT, &entry);
}

static int kbd_get_string(void *ctx, unsigned char func, char *text, size_t size)
{
	struct kbsentry entry = { .kb_func = func };

	if (!size || kbd_ioctl(*(int *)ctx, KDGKBSENT, &entry))
		return -1;
	memcpy(text, entry.kb_string, size - 1);
	text[size - 1] = '\0';
	return 0;
}

static int kbd_set_string(void *ctx, unsigned char func, const char *text)
{
	struct kbsentry entry = { .kb_func = func };
	size_t length = strlen(text) + 1;

	if (length > sizeof(entry.kb_string))
		return -1;
	memcpy(entry.kb_string, text, length);
	return kbd_ioctl(*(int *)ctx, KDSKBSENT, &entry);
}

static const struct keymap_io console_keymap = {
	.get_entry = kbd_get_entry,
	.set_entry = kbd_set_entry,
	.get_string = kbd_get_string,
	.set_string = kbd_set_string,
};

/*
 * The installation log. saved is the value found before the install, restore the value
 * written back once the desktop exits.
 * Slots: func 0 means no free slot was found, and the entries that use it are skipped;
 * reused means the old string was already ours (a previous proxy never got to restore it).
 */
struct combo_slot {
	unsigned char func, reused;
	const char *text;
};

struct combo_cell {
	unsigned char table, key;
	unsigned short saved, restore;
};

struct combo_keymap {
	const struct keymap_io *io;
	void *ctx;
	size_t slot_count, cell_count;
	int skipped;		/* entries skipped for want of a free slot */
	int error;		/* errno of the ioctl that failed */
	struct combo_slot slots[COMBO_COUNT];
	struct combo_cell cells[COMBO_COUNT];
};

/* Is the value one of this feature's own keys, F200-F255? */
static int combo_own(unsigned short value)
{
	return (value & 0xff00) == KEYMAP_FN && (value & 0xff) >= FUNC_FIRST;
}

static struct combo_slot *combo_slot(struct combo_keymap *state, const char *text)
{
	for (size_t i = 0; i < state->slot_count; ++i) {
		if (!strcmp(state->slots[i].text, text))
			return &state->slots[i];
	}
	return NULL;
}

/*
 * Write the logged changes back, in reverse order: the entries leave the function slots
 * first, then the slots are cleared.
 * exiting = 0: the install failed halfway, put back what was there before it (saved).
 * exiting = 1: the desktop has exited, write restore. Every change is attempted before
 * returning; -1 means something was not written back.
 */
static int combo_restore(struct combo_keymap *state, int exiting)
{
	const struct keymap_io *io = state->io;
	int failed = 0;

	while (state->cell_count) {
		const struct combo_cell *cell = &state->cells[--state->cell_count];

		if (io->set_entry(state->ctx, cell->table, cell->key,
				  exiting ? cell->restore : cell->saved))
			failed = 1;
	}
	while (state->slot_count) {
		const struct combo_slot *slot = &state->slots[--state->slot_count];

		/* A used slot was empty or already ours; ours is written back as empty on exit. */
		if (slot->func && io->set_string(state->ctx, slot->func,
						 exiting || !slot->reused ? "" : slot->text))
			failed = 1;
	}
	return failed ? -1 : 0;
}

/*
 * Returns 1 when installed: combo_restore(state, 1) is due once the desktop exits. Returns 0
 * when not installed and the console is as it was (an ioctl failure has already undone the
 * changes made; entries without a free slot are skipped).
 */
static int combo_install(struct combo_keymap *state, const struct keymap_io *io, void *ctx)
{
	memset(state, 0, sizeof(*state));
	state->io = io;
	state->ctx = ctx;

	/* Each distinct string takes one function slot: the first empty one from F200 on. */
	for (size_t i = 0; i < COMBO_COUNT; ++i) {
		const char *text = combo_keys[i].text;
		struct combo_slot slot = { .text = text };
		char current[KEYMAP_STRING_MAX];
		unsigned func;

		if (combo_slot(state, text))
			continue;
		for (func = FUNC_FIRST; func <= FUNC_LAST; ++func) {
			if (io->get_string(ctx, (unsigned char)func, current, sizeof(current)))
				goto failed;
			/* Empty by default, or already ours from a proxy that did not restore it. */
			if (!current[0] || !strcmp(current, text))
				break;
		}
		if (func > FUNC_LAST) {
			state->slots[state->slot_count++] = slot;
			continue;
		}
		slot.func = (unsigned char)func;
		slot.reused = current[0] != '\0';
		if (io->set_string(ctx, slot.func, text))
			goto failed;
		state->slots[state->slot_count++] = slot;
	}

	/* Point the entries at the slots and log their old values. */
	for (size_t i = 0; i < COMBO_COUNT; ++i) {
		const struct combo_key *key = &combo_keys[i];
		const struct combo_slot *slot = combo_slot(state, key->text);
		struct combo_cell cell = { .table = key->table, .key = key->key };

		if (!slot->func) {
			state->skipped++;
			continue;
		}
		if (io->get_entry(ctx, cell.table, cell.key, &cell.saved))
			goto failed;
		cell.restore = cell.saved;
		/* Already our own key (a previous proxy was SIGKILLed): on exit do not write it
		 * back as the default, write the same keycode from table 0 instead. */
		if (combo_own(cell.saved) && io->get_entry(ctx, 0, cell.key, &cell.restore))
			goto failed;
		if (io->set_entry(ctx, cell.table, cell.key, KEYMAP_FN | slot->func))
			goto failed;
		state->cells[state->cell_count++] = cell;
	}
	return state->cell_count != 0;

failed:
	state->error = errno;
	combo_restore(state, 0);
	return 0;
}

/*
 * Returns 1 when installed: combo_restore(state, 1) is due once the desktop exits. Returns 0
 * when the console was left alone or is back as it was: the desktop starts as before, with
 * at most one line on stderr (no user data).
 */
static int combo_setup(struct combo_keymap *state, int *tty)
{
	int on = combo_install(state, &console_keymap, tty);

	if (state->error)
		fprintf(stderr, "aik-seat-display: keymap: combo keys not installed (%s)\n",
			strerror(state->error));
	else if (state->skipped)
		fprintf(stderr, "aik-seat-display: keymap: %d of %zu combo keys skipped"
			" (function slots full)\n", state->skipped, COMBO_COUNT);
	return on;
}

/*
 * The console's switching (VT_SETMODE) belongs to a program while it runs. The text session
 * that may have run on this console before (fbterm) leaves it pointing at a process that no
 * longer exists, and the desktop then refuses the seat with "Device or resource busy" until
 * the machine restarts. This session is the foreground one on the console (checked above), so
 * the switching is nobody's to keep: take it back before the desktop starts. Returns 0, or -1
 * with errno.
 */
static int take_switching(int tty)
{
	struct vt_mode automatic = { .mode = VT_AUTO };

	return kbd_ioctl(tty, VT_SETMODE, &automatic);
}

/* Keyboard state access: in the product it is the EVIOCGKEY bitmap of an evdev
 * node - a snapshot of which keys are held, not the event stream, and it does
 * not consume the queue. The unit test passes a fake. Returns 0 or -1. */
struct kb_io {
	int (*get_key_state)(void *ctx, int fd, unsigned char *bits, size_t size);
};

static int kbd_get_key_state(void *ctx, int fd, unsigned char *bits, size_t size)
{
	(void)ctx;
	return ioctl(fd, EVIOCGKEY(size), bits) < 0 ? -1 : 0;
}

static const struct kb_io keyboard_state = { .get_key_state = kbd_get_key_state };

/* Which of the stamp's bits the keys held right now give, over every keyboard
 * still alive. A keyboard whose ioctl fails has gone away: it leaves the
 * rotation here, its fd closed only when the pointer list does not also hold
 * it. Without any keyboard the stamp is 0, which reads as today. */
static unsigned seat_modifiers_snapshot(struct keyboard_device *keys, size_t *count,
					const struct kb_io *io, void *ctx)
{
	unsigned char bits[(KEY_MAX + 7) / 8];
	unsigned mods = 0;
	size_t live = 0;

	for (size_t i = 0; i < *count; ++i) {
		struct keyboard_device key = keys[i];

		if (io->get_key_state(ctx, key.fd, bits, sizeof(bits))) {
			if (key.owned)
				close(key.fd);
			continue;
		}
		if ((bits[KEY_LEFTCTRL / 8] & 1u << (KEY_LEFTCTRL % 8)) ||
		    (bits[KEY_RIGHTCTRL / 8] & 1u << (KEY_RIGHTCTRL % 8)))
			mods |= AIK_MOD_CTRL;
		if ((bits[KEY_LEFTSHIFT / 8] & 1u << (KEY_LEFTSHIFT % 8)) ||
		    (bits[KEY_RIGHTSHIFT / 8] & 1u << (KEY_RIGHTSHIFT % 8)))
			mods |= AIK_MOD_SHIFT;
		if ((bits[KEY_LEFTALT / 8] & 1u << (KEY_LEFTALT % 8)) ||
		    (bits[KEY_RIGHTALT / 8] & 1u << (KEY_RIGHTALT % 8)))
			mods |= AIK_MOD_ALT;
		keys[live++] = key;
	}
	*count = live;
	return mods;
}

/* The desktop's capability declaration: a fixed 4-byte packet, nothing else.
 * The recv runs with MSG_TRUNC, so a longer packet a future desktop may send
 * reads back at the receive size and only the exact shape of today passes.
 * Returns 1 when the pointer reports are to carry a modifier stamp. */
static int seat_caps_request(const void *msg, ssize_t n)
{
	const struct aik_display_seat_caps *caps = msg;

	return n == (ssize_t)sizeof(*caps) && caps->cmd == AIK_DISPLAY_SEAT_CAPS &&
	       caps->version >= 1 && (caps->wants & 1);
}

/* Only a batch that presses a button or turns the wheel carries a stamp: the
 * desktop latches at the press, so pure motion has nothing to stamp. A press
 * with no modifier held still gets one, or the Ctrl of the click before would
 * stick to the plain click after it. */
static int batch_needs_mods(const struct input_event *events, size_t used)
{
	for (size_t i = 0; i < used; ++i) {
		const struct input_event *ev = &events[i];

		if ((ev->type == EV_KEY && ev->value == 1 &&
		     (ev->code == BTN_LEFT || ev->code == BTN_RIGHT)) ||
		    (ev->type == EV_REL && ev->code == REL_WHEEL))
			return 1;
	}
	return 0;
}

/* A batch goes out as the stamp first, when the desktop asked for one and the
 * batch presses or wheels (a stamp with no bit goes out too, or the Ctrl of
 * the click before would stick to the plain click after), then the events
 * themselves. A stamp that did not go through means the desktop takes the
 * press with the bits of an older stamp: the return marks the next batch for
 * a SYN_DROPPED head, and the next press stamps again. Returns dropped's new
 * value: a failed send keeps the drop cycle on, a successful one ends it. */
static int send_batch(int fd, const struct input_event *output, size_t used, int stamp_mods,
		      struct keyboard_device *keys, size_t *key_count, unsigned *serial,
		      const struct kb_io *io, void *ctx)
{
	if (stamp_mods && batch_needs_mods(output, used)) {
		struct aik_display_pointer_modifiers stamp = {
			.magic = AIK_MODS_MAGIC,
			.modifiers = seat_modifiers_snapshot(keys, key_count, io, ctx),
			.serial = ++*serial,
		};

		if (send(fd, &stamp, sizeof(stamp), MSG_DONTWAIT | MSG_NOSIGNAL) < 0)
			return 1;
	}
	return send(fd, output, used * sizeof(output[0]), MSG_DONTWAIT | MSG_NOSIGNAL) < 0;
}

static int relay(int fd, struct pointer_device *pointers, size_t pointer_count,
		 struct keyboard_device *keys, size_t key_count,
		 int tty, unsigned vt, pid_t child,
		 const struct aik_display_layout *layout, unsigned char *screen,
		 const unsigned char *pixels)
{
	struct pollfd events[1 + MAX_POINTERS];
	int status = 0, foreground = 0, dropped = 0, stamp_mods = 0;
	unsigned mods_serial = 0;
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
				/* The desktop declares itself right after it starts, while
				 * the console may still be in text mode: the declaration is
				 * read before the active test. */
				if (seat_caps_request(&msg, n)) {
					stamp_mods = 1;
					continue;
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
				dropped = send_batch(fd, output, used, stamp_mods, keys,
						     &key_count, &mods_serial, &keyboard_state,
						     NULL);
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
	struct keyboard_device keys[MAX_KEYBOARDS];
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
	size_t key_count = open_keyboards(pointers, pointer_count, keys, MAX_KEYBOARDS);

	/* No keyboard is not fatal: without one the stamp is 0 and the clicks carry
	 * no modifiers, as before this existed. */
	if (!key_count)
		fprintf(stderr, "aik-seat-display: keyboard: no keyboard with a Ctrl key"
			" found, clicks stay without modifiers\n");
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
	if (take_switching(tty))
		return 3;
	pid_t child = fork();

	if (!child)
		launch(account, argv[1], shared, control[1]);
	if (child < 0)
		return 3;
	close(control[1]);
	/* Touch the keymap only once the desktop is really starting (fork succeeded); every
	 * return path of relay() passes through the restore below. */
	struct combo_keymap combos;
	int combos_on = combo_setup(&combos, &tty);
	int status = relay(control[0], pointers, pointer_count, keys, key_count,
			   tty, vt, child, &layout, screen, pixels);

	if (combos_on && combo_restore(&combos, 1))
		fprintf(stderr, "aik-seat-display: keymap: combo keys not fully restored\n");
	if (is_graphical_seat(tty, vt)) {
		struct vt_mode reset = { .mode = VT_AUTO };
		(void)ioctl(tty, KDSETMODE, KD_TEXT);
		(void)ioctl(tty, VT_SETMODE, &reset);
	}
	return status;
}
