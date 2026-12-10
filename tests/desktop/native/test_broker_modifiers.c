/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_broker_modifiers.c - the seat's brokered clicks carrying Ctrl/Shift.
 *
 * The proxy stamps a 12-byte modifier packet ahead of every event batch that
 * presses a button or turns the wheel; the desktop latches the bits into
 * click_ctrl/click_shift at the press, exactly where the frame.png preview
 * latches its terminal report's bits. This test drives fb_seat_mouse() on a
 * socketpair the way the proxy drives it, no device and no framebuffer: the
 * stamp bytes, the handshake the broker sends through the real open_broker()
 * (the product source is included for it, as the console test includes its
 * proxy), the latch timing, the masking of unknown bits, the shape of the
 * packet against both input_event widths, and the untouched behaviour with an
 * old proxy that never stamps.
 */
#define _GNU_SOURCE
#include "fb_seat.h"
#include "seat_display_protocol.h"

#include "../../user/desktop/native/fb_seat.c"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>

_Static_assert(sizeof(struct aik_display_seat_caps) == 4, "the caps packet stays 4 bytes");
_Static_assert(sizeof(struct aik_display_pointer_modifiers) == 12, "the stamp stays 12 bytes");
_Static_assert(sizeof(struct input_event) == 24 || sizeof(struct input_event) == 16,
	       "input_event is 24 bytes on 64-bit and 16 on 32-bit");
_Static_assert(12 % 24 != 0 && 12 % 16 != 0,
	       "a stamp never passes for an event array on either width");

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

static int proxy_end = -1;	/* the test plays the proxy on this end */
static int desk_end = -1;	/* the seat reads its mouse_fd here */
static struct fb_seat seat;
static struct seat_mouse_report last_report;

static void new_pair(void)
{
	int pair[2];

	CHECK(socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, pair) == 0,
	      "a socketpair opens");
	close(proxy_end);
	close(desk_end);
	proxy_end = pair[0];
	desk_end = pair[1];
}

static void seat_reset(void)
{
	memset(&seat, 0, sizeof(seat));
	seat.tty_fd = seat.fb_fd = seat.signal_fd = -1;
	seat.mouse_fd = desk_end;
	seat.active = 1;
	seat.mode.xres = 1280;
	seat.mode.yres = 800;
	seat.width = 640;
	seat.height = 400;
}

static void drain_pair(void)
{
	char junk[64];

	while (proxy_end >= 0 && recv(proxy_end, junk, sizeof(junk), MSG_DONTWAIT) > 0)
		;
	while (desk_end >= 0 && recv(desk_end, junk, sizeof(junk), MSG_DONTWAIT) > 0)
		;
}

static int write_all(const void *buf, size_t len)
{
	return write(proxy_end, buf, len) == (ssize_t)len ? 0 : -1;
}

static unsigned stamps;

static int send_stamp(unsigned mods)
{
	struct aik_display_pointer_modifiers m = {
		.magic = AIK_MODS_MAGIC,
		.modifiers = mods,
		.serial = ++stamps,
	};

	return write_all(&m, sizeof(m));
}

static int send_stamp_bad_magic(unsigned mods)
{
	struct aik_display_pointer_modifiers m = {
		.magic = 0x12345678,
		.modifiers = mods,
		.serial = ++stamps,
	};

	return write_all(&m, sizeof(m));
}

static struct input_event ev_key(unsigned code, int value)
{
	return (struct input_event){ .type = EV_KEY, .code = code, .value = value };
}

static struct input_event ev_rel(unsigned code, int value)
{
	return (struct input_event){ .type = EV_REL, .code = code, .value = value };
}

static struct input_event ev_syn(unsigned short code)
{
	return (struct input_event){ .type = EV_SYN, .code = code };
}

static int send_batch(const struct input_event *events, size_t count)
{
	return write_all(events, count * sizeof(events[0]));
}

static int send_left_press(void)
{
	struct input_event batch[] = { ev_key(BTN_LEFT, 1), ev_syn(SYN_REPORT) };

	return send_batch(batch, 2);
}

static int send_left_release(void)
{
	struct input_event batch[] = { ev_key(BTN_LEFT, 0), ev_syn(SYN_REPORT) };

	return send_batch(batch, 2);
}

static int send_right_press(void)
{
	struct input_event batch[] = { ev_key(BTN_RIGHT, 1), ev_syn(SYN_REPORT) };

	return send_batch(batch, 2);
}

static int send_right_release(void)
{
	struct input_event batch[] = { ev_key(BTN_RIGHT, 0), ev_syn(SYN_REPORT) };

	return send_batch(batch, 2);
}

static int send_move(int dx)
{
	struct input_event batch[] = { ev_rel(REL_X, dx), ev_syn(SYN_REPORT) };

	return send_batch(batch, 2);
}

static int send_wheel(int steps)
{
	struct input_event batch[] = { ev_rel(REL_WHEEL, steps), ev_syn(SYN_REPORT) };

	return send_batch(batch, 2);
}

static int send_dropped(void)
{
	struct input_event batch[] = { ev_syn(SYN_DROPPED) };

	return send_batch(batch, 1);
}

static enum seat_event pump(void)
{
	enum seat_event event = fb_seat_mouse(&seat, &last_report);

	fflush(stdout);
	return event;
}

/* A full click: stamp first (as the proxy does), press batch, release batch,
 * one pump for each. Returns the event of the closing report and leaves the
 * latched bits on the seat for the checks. */
static enum seat_event pump_click(unsigned mods)
{
	CHECK(send_stamp(mods) == 0, "the stamp goes through");
	CHECK(pump() == SEAT_IDLE, "the stamp alone stays idle");
	CHECK(send_left_press() == 0 && send_left_release() == 0, "the batches go through");
	CHECK(pump() == SEAT_IDLE, "the press report stays idle");
	return pump();
}

/* A valid broker layout: packed 32-bit truecolor, 64x64, one 16 KiB memfd. */
#define FAKE_SMEM (64u * 256u)

static void broker_layout(struct aik_display_layout *layout)
{
	memset(layout, 0, sizeof(*layout));
	layout->fixed.type = FB_TYPE_PACKED_PIXELS;
	layout->fixed.visual = FB_VISUAL_TRUECOLOR;
	layout->fixed.line_length = 256;
	layout->fixed.smem_len = FAKE_SMEM;
	layout->mode.xres = 64;
	layout->mode.yres = 64;
	layout->mode.xres_virtual = 64;
	layout->mode.yres_virtual = 64;
	layout->mode.bits_per_pixel = 32;
	layout->mode.red = (struct fb_bitfield){ .offset = 16, .length = 8 };
	layout->mode.green = (struct fb_bitfield){ .offset = 8, .length = 8 };
	layout->mode.blue = (struct fb_bitfield){ .offset = 0, .length = 8 };
}

static int broker_fds(int *pair, int *memory)
{
	if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, pair))
		return -1;
	*memory = memfd_create("test-seat-pixels", MFD_CLOEXEC);
	if (*memory >= 0 && ftruncate(*memory, FAKE_SMEM))
		*memory = (close(*memory), -1);
	return *memory >= 0 ? 0 : (close(pair[0]), close(pair[1]), -1);
}

/* == H: the shape of the two packets. */
static void test_shape(void)
{
	struct aik_display_seat_caps caps = { .cmd = AIK_DISPLAY_SEAT_CAPS, .version = 1,
					      .wants = 1, .pad = 0 };
	const unsigned char want[] = { AIK_DISPLAY_SEAT_CAPS, 1, 1, 0 };

	printf("== H: packet shape ==\n");
	CHECK(sizeof(caps) == 4 && !memcmp(&caps, want, sizeof(want)),
	      "the handshake is the 4 bytes {3,1,1,0}: cmd, version, wants, pad");
	CHECK(AIK_MOD_SHIFT == 1 && AIK_MOD_ALT == 2 && AIK_MOD_CTRL == 4,
	      "the modifier bits are xterm-numbered: Shift=1 Alt=2 Ctrl=4");
	CHECK(AIK_MODS_MAGIC == 0x4d4b4941u, "the stamp magic spells A,I,K,M");
	CHECK(12 % sizeof(struct input_event) != 0 && 12 % 24 != 0 && 12 % 16 != 0,
	      "12 bytes never pass for an event array at 24 or 16 bytes per event");
}

/* == B: the handshake through the real open_broker(): the hello is taken as
 * before and the caps go out as the 4 bytes above. */
static void test_handshake(void)
{
	struct aik_display_layout layout;
	unsigned char seen[16];
	int pair[2], memory;

	printf("== B: broker handshake ==\n");
	broker_layout(&layout);
	CHECK(broker_fds(pair, &memory) == 0, "the fixtures open");
	CHECK(write(pair[0], &layout, sizeof(layout)) == (ssize_t)sizeof(layout),
	      "the hello goes out first, as the proxy sends it");
	CHECK(dup2(memory, AIK_DISPLAY_PIXELS_FD) == AIK_DISPLAY_PIXELS_FD &&
	      dup2(pair[1], AIK_DISPLAY_CONTROL_FD) == AIK_DISPLAY_CONTROL_FD,
	      "the descriptors sit on 7 and 8");
	close(memory);
	seat_reset();
	seat.mouse_fd = -1;
	CHECK(open_broker(&seat) == 0, "open_broker takes the hello and succeeds");
	CHECK(seat.brokered == 1 && seat.mouse_fd >= 0, "the seat is brokered");
	CHECK(recv(pair[0], seen, sizeof(seen), MSG_DONTWAIT | MSG_TRUNC) ==
	      (ssize_t)sizeof(struct aik_display_seat_caps), "exactly 4 bytes come back");
	CHECK(seen[0] == AIK_DISPLAY_SEAT_CAPS && seen[1] == 1 && seen[2] == 1 && seen[3] == 0,
	      "the caps bytes are {3,1,1,0}");
	close(pair[0]);
	close(pair[1]);
	close(seat.mouse_fd);

	/* A hello that is not exactly the layout is refused, as before, and no
	 * caps leave a desktop that never came up. */
	broker_layout(&layout);
	CHECK(broker_fds(pair, &memory) == 0, "the second fixtures open");
	CHECK(write(pair[0], &layout, sizeof(layout) - 1) == (ssize_t)(sizeof(layout) - 1),
	      "a short hello goes out");
	CHECK(dup2(memory, AIK_DISPLAY_PIXELS_FD) == AIK_DISPLAY_PIXELS_FD &&
	      dup2(pair[1], AIK_DISPLAY_CONTROL_FD) == AIK_DISPLAY_CONTROL_FD,
	      "the descriptors sit on 7 and 8 again");
	close(memory);
	memset(&seat, 0, sizeof(seat));
	seat.mouse_fd = -1;
	CHECK(open_broker(&seat) == -1, "a short hello is refused, as before");
	CHECK(recv(pair[0], seen, sizeof(seen), MSG_DONTWAIT) < 0,
	      "no caps leave a refused desktop");
	close(pair[0]);
	close(pair[1]);
	close(seat.mouse_fd);
}

/* == L: the latch. */
static void test_latch(void)
{
	printf("== L: the latch at the press ==\n");
	new_pair();

	/* Ctrl: latched at the press, before the release. */
	stamps = 0;
	seat_reset();
	CHECK(send_stamp(AIK_MOD_CTRL) == 0 && pump() == SEAT_IDLE, "the Ctrl stamp is idle");
	CHECK(seat.kb_mods == AIK_MOD_CTRL, "the stamp sits in kb_mods");
	CHECK(send_left_press() == 0 && pump() == SEAT_IDLE, "the press report is idle");
	CHECK(seat.click_ctrl == 1 && seat.click_shift == 0,
	      "Ctrl is latched at the press, not at the release");
	CHECK(send_left_release() == 0 && pump() == SEAT_CLICK, "the release clicks");
	CHECK(seat.click_ctrl == 1 && seat.click_shift == 0, "the click carries Ctrl");
	CHECK(last_report.up == SEAT_LEFT && last_report.down == 0,
	      "the closing report names the left button's release");

	/* Shift. */
	seat_reset();
	CHECK(pump_click(AIK_MOD_SHIFT) == SEAT_CLICK, "a shifted click clicks");
	CHECK(seat.click_shift == 1 && seat.click_ctrl == 0, "the click carries Shift");

	/* Ctrl+Shift together. */
	seat_reset();
	CHECK(pump_click(AIK_MOD_CTRL | AIK_MOD_SHIFT) == SEAT_CLICK, "a chorded click clicks");
	CHECK(seat.click_ctrl == 1 && seat.click_shift == 1, "the click carries both");

	/* A stamp with no bit at all clears what the click before held. */
	seat_reset();
	CHECK(pump_click(AIK_MOD_CTRL) == SEAT_CLICK && seat.click_ctrl == 1,
	      "first click carries Ctrl");
	CHECK(send_stamp(0) == 0 && pump() == SEAT_IDLE, "the empty stamp is idle");
	CHECK(seat.kb_mods == 0, "the empty stamp clears kb_mods");
	CHECK(pump_click(0) == SEAT_CLICK, "the plain click clicks");
	CHECK(seat.click_ctrl == 0 && seat.click_shift == 0,
	      "the Ctrl of the click before does not stick to the plain click");

	/* Unknown bits are masked; the three known ones stay. */
	seat_reset();
	CHECK(send_stamp(AIK_MOD_CTRL | 0x80u | 0x80000000u) == 0 && pump() == SEAT_IDLE,
	      "a stamp with unknown bits is idle");
	CHECK(seat.kb_mods == AIK_MOD_CTRL, "only the known bit survives the mask");
	CHECK(send_left_press() == 0 && send_left_release() == 0, "the batches go through");
	CHECK(pump() == SEAT_IDLE, "the press report stays idle");
	CHECK(pump() == SEAT_CLICK, "the click still clicks");
	CHECK(seat.click_ctrl == 1 && seat.click_shift == 0, "and carries exactly Ctrl");

	/* An old proxy never stamps: the same stream stays at zero. */
	seat_reset();
	CHECK(send_left_press() == 0 && pump() == SEAT_IDLE, "the old press is idle");
	CHECK(seat.click_ctrl == 0 && seat.click_shift == 0, "nothing latched on the press");
	CHECK(send_left_release() == 0 && pump() == SEAT_CLICK, "the old stream clicks");
	CHECK(seat.click_ctrl == 0 && seat.click_shift == 0 && last_report.up == SEAT_LEFT &&
	      last_report.down == 0, "an unstamped click is what it always was");

	/* The latch happens at the press: a stamp in mid-drag leaves it alone. */
	seat_reset();
	CHECK(send_stamp(AIK_MOD_CTRL) == 0 && pump() == SEAT_IDLE, "the Ctrl stamp is idle");
	CHECK(send_left_press() == 0 && pump() == SEAT_IDLE && seat.click_ctrl == 1,
	      "the press latches Ctrl");
	CHECK(send_stamp(0) == 0 && pump() == SEAT_IDLE && seat.kb_mods == 0,
	      "the modifiers lift in mid-drag");
	CHECK(send_move(10) == 0 && pump() == SEAT_POINTER, "the move reports the pointer");
	CHECK(send_left_release() == 0 && pump() == SEAT_DRAG, "the release is a drag");
	CHECK(seat.click_ctrl == 1 && seat.click_shift == 0,
	      "the latch is what the press saw, not what the drag saw");

	/* The wheel is stamped too; it updates the bits, clicks stay out of it. */
	seat_reset();
	CHECK(send_stamp(AIK_MOD_CTRL) == 0 && pump() == SEAT_IDLE, "the stamp before a wheel");
	CHECK(send_wheel(1) == 0 && pump() == SEAT_IDLE, "the wheel report is idle");
	CHECK(seat.kb_mods == AIK_MOD_CTRL && last_report.wheel == 1,
	      "the wheel carries the bits in kb_mods and the report");
	CHECK(seat.click_ctrl == 0 && seat.click_shift == 0, "the wheel latches nothing");

	/* The right button never touches the latch, as in the preview. */
	seat_reset();
	CHECK(send_stamp(AIK_MOD_CTRL | AIK_MOD_SHIFT) == 0 && pump() == SEAT_IDLE,
	      "the stamp before a right click");
	CHECK(send_right_press() == 0 && pump() == SEAT_IDLE, "the right press is idle");
	CHECK(send_right_release() == 0 && pump() == SEAT_CONTEXT, "the right release contexts");
	CHECK(seat.click_ctrl == 0 && seat.click_shift == 0,
	      "the right click leaves the left button's latch at zero");
	drain_pair();
}

/* == R: what a reset keeps and what it drops. */
static void test_reset(void)
{
	printf("== R: SYN_DROPPED ==\n");
	new_pair();
	seat_reset();
	CHECK(send_stamp(AIK_MOD_CTRL) == 0 && pump() == SEAT_IDLE, "the Ctrl stamp is idle");
	CHECK(send_left_press() == 0 && pump() == SEAT_IDLE && seat.pressed == 1,
	      "the press holds");
	CHECK(send_stamp(AIK_MOD_SHIFT) == 0 && pump() == SEAT_IDLE && seat.kb_mods == AIK_MOD_SHIFT,
	      "the next stamp updates the bits");
	CHECK(send_dropped() == 0 && pump() == SEAT_POINTER, "the dropped report points");
	CHECK(seat.pressed == 0 && seat.click == 0 && last_report.reset == 1,
	      "the dropped reset drops the press");
	CHECK(seat.kb_mods == AIK_MOD_SHIFT, "the reset keeps the absolute bits");
	CHECK(send_left_release() == 0 && pump() == SEAT_IDLE,
	      "the release after a reset is no ghost click");
	CHECK(seat.click == 0 && last_report.up == 0, "nothing clicked after the reset");
	drain_pair();
}

/* == E: the stream survives what it was not made of. */
static void test_errors(void)
{
	char junk[13];

	printf("== E: resilience ==\n");
	new_pair();
	seat_reset();
	CHECK(send_stamp_bad_magic(AIK_MOD_CTRL) == 0 && pump() == SEAT_IDLE,
	      "a 12-byte packet with a wrong magic is idle, not fatal");
	CHECK(seat.kb_mods == 0, "a wrong magic changes no bit");
	CHECK(send_stamp(AIK_MOD_CTRL) == 0 && pump() == SEAT_IDLE && seat.kb_mods == AIK_MOD_CTRL,
	      "the stream takes a good stamp right after");

	memset(junk, 0x5a, sizeof(junk));
	seat_reset();
	CHECK(write_all(junk, sizeof(junk)) == 0 && pump() == SEAT_IDLE,
	      "a 13-byte packet is dropped, not fatal");
	CHECK(pump() == SEAT_IDLE, "an empty stream stays idle");
	CHECK(pump_click(AIK_MOD_SHIFT) == SEAT_CLICK && seat.click_shift == 1,
	      "the stream clicks normally after the junk");

	/* A stamp does not disturb the events queued behind it. */
	seat_reset();
	CHECK(send_stamp(AIK_MOD_CTRL) == 0 && send_left_press() == 0 && send_left_release() == 0,
	      "the stamp and both batches go out together");
	CHECK(pump() == SEAT_IDLE && pump() == SEAT_IDLE && pump() == SEAT_CLICK,
	      "stamp, press, click arrive in order");
	drain_pair();

	/* An end of stream is still an error: the broker is gone. */
	seat_reset();
	close(proxy_end);
	proxy_end = -1;
	CHECK(pump() == SEAT_ERROR, "an end of stream is the error it always was");
	close(desk_end);
	desk_end = -1;
	seat.mouse_fd = -1;
}

int main(void)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	printf("==== test_broker_modifiers ====\n");
	test_shape();
	test_handshake();
	test_latch();
	test_reset();
	test_errors();
	close(proxy_end);
	close(desk_end);
	printf("test_broker_modifiers: %zu checks, %zu passed, %zu failed, 0 skipped\n",
	       g_pass + g_fail, g_pass, g_fail);
	printf("test_broker_modifiers: %s\n", g_fail ? "FAIL" : "PASS");
	return g_fail ? 1 : 0;
}
