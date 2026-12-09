/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_wallpaper_pick.c - tests for the wallpaper pictures of the user's own
 * (user/desktop/native/wallpaper_pick.c and wallpaper_pick_jpeg.c).
 *
 * Usage: test_wallpaper_pick <root>
 *
 * PNG and BMP pictures are made here and read back. JPEG and WebP files are
 * kept below in base64, written once with Pillow, so that the decoders are
 * held against what other software produces; each carries four quarters of a
 * colour (red, green, blue, light grey). The canvas state that keeps a picture
 * is exercised on a database of its own below <root>, which is removed at
 * exit. The exit status is non-zero when any check fails.
 */
#define _POSIX_C_SOURCE 200809L
#include "wallpaper_pick.h"
#include "sqlite3.h"
#include <png.h>

#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char root_dir[PATH_MAX];
static size_t g_pass, g_fail, g_skip;

/* -------------------------------------------------------------------------
 * Check framework
 * ------------------------------------------------------------------------- */

static void die(const char *format, ...)
{
	va_list ap;

	va_start(ap, format);
	vfprintf(stderr, format, ap);
	va_end(ap);
	fputc('\n', stderr);
	exit(2);
}

static void check_line(int ok, const char *file, int line, const char *format, ...)
{
	va_list ap;

	if (ok) {
		++g_pass;
		return;
	}
	++g_fail;
	printf("FAIL %s:%d: ", file, line);
	va_start(ap, format);
	vprintf(format, ap);
	va_end(ap);
	putchar('\n');
	fflush(stdout);
}

#define CHECK(condition, ...) check_line(!!(condition), __FILE__, __LINE__, __VA_ARGS__)
#define CHECK_I(got, want, what) \
	check_line((long long)(got) == (long long)(want), __FILE__, __LINE__, \
		   "%s: got %lld, want %lld", (what), (long long)(got), (long long)(want))
/* The same, with the reason the decoder gave said after `what`. */
#define CHECK_RC(got, want, ...) \
	check_line((long long)(got) == (long long)(want), __FILE__, __LINE__, __VA_ARGS__)

static void check_str(const char *got, const char *want, const char *file, int line, const char *what)
{
	check_line(got && want && !strcmp(got, want), file, line, "%s: got \"%s\", want \"%s\"",
		   what, got ? got : "(null)", want ? want : "(null)");
}

#define CHECK_STR(got, want, what) check_str((got), (want), __FILE__, __LINE__, (what))

/* The colour of the pixel at (x, y) is `red`, `green`, `blue`, at most `tolerance` off each. */
static int colour_at(const struct wallpaper_picture *picture, int x, int y, int red, int green, int blue, int tolerance)
{
	const unsigned char *at;

	if (x < 0 || y < 0 || x >= picture->width || y >= picture->height)
		return 0;
	at = picture->rgb + 3 * ((size_t)y * (size_t)picture->width + (size_t)x);
	return abs(at[0] - red) <= tolerance && abs(at[1] - green) <= tolerance && abs(at[2] - blue) <= tolerance;
}

static int is_utf8(const char *text)
{
	const unsigned char *at = (const unsigned char *)text;

	while (*at) {
		int extra;
		unsigned value;

		if (*at < 0x80) {
			++at;
			continue;
		}
		if ((*at & 0xe0) == 0xc0) {
			extra = 1;
			value = *at & 0x1fu;
		} else if ((*at & 0xf0) == 0xe0) {
			extra = 2;
			value = *at & 0x0fu;
		} else if ((*at & 0xf8) == 0xf0) {
			extra = 3;
			value = *at & 0x07u;
		} else {
			return 0;
		}
		++at;
		for (int i = 0; i < extra; ++i, ++at) {
			if ((*at & 0xc0) != 0x80)
				return 0;
			value = (value << 6) | (unsigned)(*at & 0x3f);
		}
		if ((extra == 1 && value < 0x80) || (extra == 2 && value < 0x800) || (extra == 3 && value < 0x10000))
			return 0;
	}
	return 1;
}

static void rm_rf(const char *path)
{
	DIR *directory = opendir(path);
	struct dirent *entry;

	if (!directory)
		return;
	while ((entry = readdir(directory))) {
		char child[PATH_MAX];
		struct stat st;

		if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
			continue;
		if (snprintf(child, sizeof(child), "%s/%s", path, entry->d_name) >= (int)sizeof(child))
			continue;
		if (lstat(child, &st) == 0 && S_ISDIR(st.st_mode))
			rm_rf(child);
		else
			unlink(child);
	}
	closedir(directory);
	rmdir(path);
}

/* The path of `name` below the root of this run. */
static const char *under(const char *name)
{
	static char path[PATH_MAX];

	if (snprintf(path, sizeof(path), "%s/%s", root_dir, name) >= (int)sizeof(path))
		die("a path below %s does not fit", root_dir);
	return path;
}

static void write_file(const char *path, const void *data, size_t size)
{
	FILE *file = fopen(path, "wb");

	if (!file)
		die("cannot write %s: %s", path, strerror(errno));
	if (size && fwrite(data, 1, size, file) != size)
		die("cannot write %s", path);
	fclose(file);
}

/* -------------------------------------------------------------------------
 * Pictures made here
 * ------------------------------------------------------------------------- */

/* A PNG of `width` by `height` pixels (RGB, or RGBA when `alpha` is set), the way libpng writes it. */
static unsigned char *png_of(const unsigned char *pixels, int width, int height, int alpha, size_t *size)
{
	png_image image = { .version = PNG_IMAGE_VERSION, .width = (png_uint_32)width,
			    .height = (png_uint_32)height, .format = alpha ? PNG_FORMAT_RGBA : PNG_FORMAT_RGB };
	png_alloc_size_t bytes = 0;
	unsigned char *png;

	*size = 0;
	(void)png_image_write_to_memory(&image, NULL, &bytes, 0, pixels, 0, NULL);
	if (!bytes)
		return NULL;
	png = malloc(bytes);
	if (!png || !png_image_write_to_memory(&image, png, &bytes, 0, pixels, 0, NULL)) {
		free(png);
		png_image_free(&image);
		return NULL;
	}
	png_image_free(&image);
	*size = (size_t)bytes;
	return png;
}

static void put32(unsigned char *at, uint32_t value)
{
	for (int i = 0; i < 4; ++i)
		at[i] = (unsigned char)(value >> (8 * i));
}

static void put16(unsigned char *at, uint16_t value)
{
	at[0] = (unsigned char)value;
	at[1] = (unsigned char)(value >> 8);
}

/* A BMP with the 40-byte header. `bits` is 24 (rows bottom up), 32 (rows
 * from the top, with the four masks of BI_BITFIELDS) or 8 (a palette of
 * `colours` entries after the header). `pixels` is RGB from the top left. */
static size_t bmp_of(unsigned char *out, int width, int height, int bits, const unsigned char *pixels,
		     const unsigned char palette[][3], int colours, const unsigned char *alpha)
{
	int stride = (width * bits + 31) / 32 * 4, offset = 54 + (bits == 8 ? colours * 4 : bits == 32 ? 16 : 0);
	size_t size = (size_t)offset + (size_t)stride * (size_t)height;

	memset(out, 0, size);
	out[0] = 'B';
	out[1] = 'M';
	put32(out + 2, (uint32_t)size);
	put32(out + 10, (uint32_t)offset);
	put32(out + 14, 40);
	put32(out + 18, (uint32_t)width);
	put32(out + 22, bits == 32 ? (uint32_t)-(int32_t)height : (uint32_t)height);
	put16(out + 26, 1);
	put16(out + 28, (uint16_t)bits);
	put32(out + 30, bits == 32 ? 3 : 0);
	put32(out + 46, bits == 8 ? (uint32_t)colours : 0);
	if (bits == 32) {
		/* Red, green, blue and the transparency, each eight bits. */
		put32(out + 54, 0x00ff0000u);
		put32(out + 58, 0x0000ff00u);
		put32(out + 62, 0x000000ffu);
		put32(out + 66, 0xff000000u);
	}
	for (int i = 0; i < colours; ++i) {
		out[54 + 4 * i] = palette[i][2];
		out[55 + 4 * i] = palette[i][1];
		out[56 + 4 * i] = palette[i][0];
	}
	for (int y = 0; y < height; ++y) {
		const unsigned char *from = pixels + 3 * (size_t)y * (size_t)width;
		unsigned char *to = out + offset + (size_t)(bits == 24 ? height - 1 - y : y) * (size_t)stride;

		for (int x = 0; x < width; ++x, from += 3) {
			if (bits == 24) {
				to[3 * x] = from[2];
				to[3 * x + 1] = from[1];
				to[3 * x + 2] = from[0];
			} else if (bits == 32) {
				to[4 * x] = from[2];
				to[4 * x + 1] = from[1];
				to[4 * x + 2] = from[0];
				to[4 * x + 3] = alpha ? alpha[(size_t)y * (size_t)width + (size_t)x] : 255;
			} else {
				to[x] = from[2] ? 1 : 0;
			}
		}
	}
	return size;
}

/* -------------------------------------------------------------------------
 * Pictures written by other software, in base64
 * ------------------------------------------------------------------------- */

static const char *const quarter_jpeg[] = {
	"/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAMCAgICAgMCAgIDAwMDBAYEBAQEBAgGBgUGCQgKCgkICQkKDA8MCgsOCwkJDREN",
	"Dg8QEBEQCgwSExIQEw8QEBD/2wBDAQMDAwQDBAgEBAgQCwkLEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQ",
	"EBAQEBAQEBAQEBAQEBD/wAARCAAoAEADASIAAhEBAxEB/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAA",
	"AgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6",
	"Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXG",
	"x8jJytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/8QAHwEAAwEBAQEBAQEBAQAAAAAAAAECAwQFBgcICQoL/8QAtREA",
	"AgECBAQDBAcFBAQAAQJ3AAECAxEEBSExBhJBUQdhcRMiMoEIFEKRobHBCSMzUvAVYnLRChYkNOEl8RcYGRomJygpKjU2Nzg5",
	"OkNERUZHSElKU1RVVldYWVpjZGVmZ2hpanN0dXZ3eHl6goOEhYaHiImKkpOUlZaXmJmaoqOkpaanqKmqsrO0tba3uLm6wsPE",
	"xcbHyMnK0tPU1dbX2Nna4uPk5ebn6Onq8vP09fb3+Pn6/9oADAMBAAIRAxEAPwDySiiivy8/vAKKKKAPcKKKK+cP8VwooooA",
	"+cv+Eo/6cf8AyL/9aj/hKP8Apx/8i/8A1qwqK/0F/wCIPcF/9AX/AJUq/wDyw/sb/iMPGn/Qb/5Tpf8Ays3f+Eo/6cf/ACL/",
	"APWo/wCEo/6cf/Iv/wBasKij/iD3Bf8A0Bf+VKv/AMsD/iMPGn/Qb/5Tpf8Ays/S7/hkz/qf/wDylf8A26j/AIZM/wCp/wD/",
	"AClf/bq+hKK/lD/VrK/+fX/k0v8AM+D/ANROH/8AoH/8nn/8kfPf/DJn/U//APlK/wDt1H/DJn/U/wD/AJSv/t1fQlFH+rWV",
	"/wDPr/yaX+Yf6icP/wDQP/5PP/5I/E2iiiv76OAKKKKAP2yooor+Ij70KKKKAP/Z",
};

static const char *const grey_jpeg[] = {
	"/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAIBAQEBAQIBAQECAgICAgQDAgICAgUEBAMEBgUGBgYFBgYGBwkIBgcJBwYGCAsI",
	"CQoKCgoKBggLDAsKDAkKCgr/wAALCAAYACgBAREA/8QAHwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgED",
	"AwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1FhByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RF",
	"RkdISUpTVFVWV1hZWmNkZWZnaGlqc3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJ",
	"ytLT1NXW19jZ2uHi4+Tl5ufo6erx8vP09fb3+Pn6/9oACAEBAAA/APxh+CWm/wCp+X0r7A+CWm/6n5fSvsD4Jab/AKn5fSvs",
	"D4Jab/qfl9K+wPglpv8Aqfl9K/kf+CWm/wCp+X0r7A+CWm/6n5fSvsD4Jab/AKn5fSvsD4Jab/qfl9K+wPglpv8Aqfl9K/kf",
	"+CWm/wCp+X0r7A+CWm/6n5fSvsD4Jab/AKn5fSvsD4Jab/qfl9K+oNK+IHgT4G/CvxB8a/ilrf8AZfhjwf4fvNb8R6n9lln+",
	"yWFpA89xN5cKvJJsijdtqKzNjCgkgV//2Q==",
};

static const char *const progressive_jpeg[] = {
	"/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAMCAgMCAgMDAwMEAwMEBQgFBQQEBQoHBwYIDAoMDAsKCwsNDhIQDQ4RDgsLEBYQ",
	"ERMUFRUVDA8XGBYUGBIUFRT/2wBDAQMEBAUEBQkFBQkUDQsNFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQUFBQU",
	"FBQUFBQUFBQUFBQUFBT/wgARCAAoAEADASIAAhEBAxEB/8QAGAABAAMBAAAAAAAAAAAAAAAAAAQHCAb/xAAZAQEBAAMBAAAA",
	"AAAAAAAAAAAABwQFCAb/2gAMAwEAAhADEAAAAeRHl7wB3A1vFYFcoDoOxz0AaXWEk+hr1YQxML7jgbZER34H/8QAFxABAQEB",
	"AAAAAAAAAAAAAAAAABQWQP/aAAgBAQABBQLgqVKlTJsmybJ8P//EAB8RAAADCQAAAAAAAAAAAAAAAACh0QECBAUVFiBSU//a",
	"AAgBAwEBPwHC5Jr1J1Bck16k6gpMFobVFJgtDauP/8QAHxEAAAMJAAAAAAAAAAAAAAAAAAIEBRQWIFJTobHR/9oACAECAQE/",
	"AZIbZVrJuiG2VaybocU9Ow4p6dy//8QAGhAAAQUBAAAAAAAAAAAAAAAAADI0oaPhQP/aAAgBAQAGPwLgTImRMiZHVejqvR1X",
	"o6r3h//EABQQAQAAAAAAAAAAAAAAAAAAAFD/2gAIAQEAAT8hIAAzMz//2gAMAwEAAgADAAAAEPPPvjDPvv8A/wA8/8QAFBEB",
	"AAAAAAAAAAAAAAAAAAAAMP/aAAgBAwEBPxBDTSiv/8QAGBEAAwEBAAAAAAAAAAAAAAAAASDR8AD/2gAIAQIBAT8QY03A12Bp",
	"f//EABcQAAMBAAAAAAAAAAAAAAAAAADw8UD/2gAIAQEAAT8QwLAsCwLGW7u//9k=",
};

static const char *const lossless_webp[] = {
	"UklGRkYAAABXRUJQVlA4TDkAAAAvP8AJAB8gECAm7Dh0akhIQBjo/wnJA4EAUeZFpCsT8x93ByYEIgEST3rSkyY6MaL/E1A8",
	"+jIM+gIA",
};

/* The same quarters, with every other pixel fully see-through, saved with loss. */
static const char *const see_through_webp[] = {
	"UklGRkgBAABXRUJQVlA4WAoAAAAQAAAAPwAAJwAAQUxQSBsAAAABDzD/ERFCSECsdNJPXYzoP8EkTbUdQzTuOgEAVlA4IAYB",
	"AACQCACdASpAACgAPo06l0elI6IhMrtoAKARiWIvvvf8db/t/AFLVCQGjPWEeKfkr+M3JHeAH9A/FW7/7tA/VVmf02ADsTHL",
	"wOtY6gPWAAD+6zb+gSHLHb/qC0kBDqH7UWqsRqfDpv/xW/xW/xW/8ToD4fflWTPMEEnxrQsJ+QAy8xwlgzXLs69W73k0FyBI",
	"xqS29N+f7V4MgMPUfLJ/4GR//5+P/wg7//we7Zss6bIaH7Hw60NcspmjPSX3mWFlBN3mP+/TNE93K9dZUHDulimolSq3VGj9",
	"2//pOeMd0ollr8kgQ225QrdOlSmfwGlrntV+IiNNtutrIL052yiEyZu3HMgQAAAA",
};

/* Base64 text into bytes. Returns the number of bytes, or 0 when it does not fit. */
static size_t unbase64(const char *const *lines, size_t count, unsigned char *out, size_t cap)
{
	static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	uint32_t held = 0;
	int bits = 0;
	size_t size = 0;

	for (size_t i = 0; i < count; ++i)
		for (const char *at = lines[i]; *at && *at != '='; ++at) {
			const char *found = strchr(alphabet, *at);

			if (!found || size + 1 > cap)
				return 0;
			held = (held << 6) | (uint32_t)(found - alphabet);
			bits += 6;
			if (bits >= 8) {
				bits -= 8;
				out[size++] = (unsigned char)(held >> bits);
			}
		}
	return size;
}

/* -------------------------------------------------------------------------
 * PNG
 * ------------------------------------------------------------------------- */

static void test_png(void)
{
	static const unsigned char rgb[18] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 10, 20, 30, 200, 100, 50, 1, 2, 3 };
	static const unsigned char rgba[16] = { 240, 10, 10, 255, 10, 240, 10, 0, 10, 10, 240, 128, 90, 90, 90, 0 };
	struct wallpaper_picture picture;
	unsigned char *png;
	char reason[256] = "";
	size_t size;

	printf("== PNG\n");
	png = png_of(rgb, 3, 2, 0, &size);
	CHECK(png != NULL, "a PNG of 3 by 2 could be written");
	if (!png)
		return;
	memset(&picture, 0xab, sizeof(picture));
	CHECK_I(wallpaper_pick_read_png(png, size, &picture, reason, sizeof(reason)), 0, "RGB PNG is read");
	CHECK_I(picture.width, 3, "width of the RGB PNG");
	CHECK_I(picture.height, 2, "height of the RGB PNG");
	CHECK(colour_at(&picture, 0, 0, 255, 0, 0, 0), "the first pixel is red");
	CHECK(colour_at(&picture, 2, 1, 1, 2, 3, 0), "the last pixel is kept exactly");
	CHECK(colour_at(&picture, 1, 1, 200, 100, 50, 0), "a colour in the middle is kept exactly");
	wallpaper_picture_clear(&picture);

	/* What has no colour of its own shows the colour behind the wallpaper. */
	CHECK_I(wallpaper_pick_read_png(png, size / 2, &picture, reason, sizeof(reason)), -1, "half a PNG is refused");
	CHECK(reason[0] && strstr(reason, "PNG"), "the refusal names PNG: %s", reason);
	CHECK(picture.rgb == NULL, "a refused picture has no pixels");
	free(png);

	png = png_of(rgba, 2, 2, 1, &size);
	CHECK(png != NULL, "a PNG with transparency could be written");
	if (!png)
		return;
	CHECK_I(wallpaper_pick_read_png(png, size, &picture, reason, sizeof(reason)), 0, "RGBA PNG is read");
	CHECK(colour_at(&picture, 0, 0, 240, 10, 10, 0), "an opaque pixel is kept exactly");
	CHECK(colour_at(&picture, 1, 0, 0x17, 0x32, 0x39, 0), "a clear pixel shows the colour behind the wallpaper");
	CHECK(colour_at(&picture, 1, 1, 0x17, 0x32, 0x39, 0), "a clear pixel of the grey colour shows the colour behind too");
	CHECK(colour_at(&picture, 0, 1, (10 * 128 + 0x17 * 127 + 127) / 255, (10 * 128 + 0x32 * 127 + 127) / 255,
			(240 * 128 + 0x39 * 127 + 127) / 255, 1), "a half-clear pixel is laid over the colour behind");
	wallpaper_picture_clear(&picture);
	free(png);

	CHECK_I(wallpaper_pick_read_png((const unsigned char *)"not a png at all", 16, &picture, reason, sizeof(reason)), -1,
		"text is not a PNG");
	CHECK(reason[0] != '\0', "the refusal says why");
	CHECK_I(wallpaper_pick_read_png(NULL, 0, &picture, reason, sizeof(reason)), -1, "nothing is not a PNG");
	CHECK(picture.rgb == NULL && picture.width == 0 && picture.height == 0, "nothing was left in the picture");
}

/* -------------------------------------------------------------------------
 * BMP
 * ------------------------------------------------------------------------- */

static void test_bmp(void)
{
	static const unsigned char pixels[18] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 250, 250, 250, 0, 0, 0, 128, 128, 128 };
	static const unsigned char square[12] = { 255, 0, 0, 0, 255, 0, 90, 90, 90, 0, 0, 255 };
	static const unsigned char alpha[4] = { 255, 128, 0, 255 };
	/* Three by two pixels: the fixture maker reads every pixel of the size
	 * it is given, so the buffer must hold all six even when the case ends
	 * in a refusal that never looks at them. */
	static const unsigned char thin[18] = { 255, 0, 0, 0, 255, 0, 0, 0, 255,
						20, 200, 20, 20, 200, 20, 20, 200, 20 };
	static const unsigned char palette[2][3] = { { 255, 0, 0 }, { 0, 0, 255 } };
	static const unsigned char indexed[12] = { 255, 0, 0, 0, 0, 255, 255, 0, 0, 0, 0, 255 };
	unsigned char bytes[512];
	struct wallpaper_picture picture;
	char reason[256] = "";
	size_t size;

	printf("== BMP\n");
	memset(&picture, 0xab, sizeof(picture));
	size = bmp_of(bytes, 3, 2, 24, pixels, NULL, 0, NULL);
	CHECK(size == 54 + 24, "a 3 by 2 BMP of 24 bits has rows padded to four bytes: %zu bytes", size);
	CHECK_I(wallpaper_pick_read_bmp(bytes, size, &picture, reason, sizeof(reason)), 0, "24-bit BMP is read");
	CHECK_I(picture.width, 3, "width of the BMP");
	CHECK_I(picture.height, 2, "height of the BMP");
	CHECK(colour_at(&picture, 0, 0, 255, 0, 0, 0), "the top left pixel is red (the rows are stored bottom up)");
	CHECK(colour_at(&picture, 2, 0, 0, 0, 255, 0), "the top right pixel is blue");
	CHECK(colour_at(&picture, 0, 1, 250, 250, 250, 0), "the bottom left pixel is white");
	CHECK(colour_at(&picture, 2, 1, 128, 128, 128, 0), "the bottom right pixel is grey");
	wallpaper_picture_clear(&picture);
	/* Without its last row the file is refused rather than read past. */
	CHECK_I(wallpaper_pick_read_bmp(bytes, size - 9, &picture, reason, sizeof(reason)), -1, "a BMP without its last row is refused");
	CHECK(strstr(reason, "BMP") != NULL, "the refusal names BMP: %s", reason);
	CHECK(picture.rgb == NULL, "nothing was left in the picture");

	memset(&picture, 0xab, sizeof(picture));
	size = bmp_of(bytes, 2, 2, 32, square, NULL, 0, alpha);
	CHECK(size == 70 + 16, "a 2 by 2 BMP of 32 bits has the four masks before its pixels: %zu bytes", size);
	CHECK_I(wallpaper_pick_read_bmp(bytes, size, &picture, reason, sizeof(reason)), 0, "32-bit BMP with masks is read");
	CHECK(colour_at(&picture, 0, 0, 255, 0, 0, 0), "the first row stored is the top row");
	CHECK(colour_at(&picture, 1, 1, 0, 0, 255, 0), "the last row stored is the bottom row");
	CHECK(colour_at(&picture, 1, 0, (0 * 128 + 0x17 * 127 + 127) / 255, (255 * 128 + 0x32 * 127 + 127) / 255,
			(0 * 128 + 0x39 * 127 + 127) / 255, 1), "a half-clear pixel is laid over the colour behind");
	CHECK(colour_at(&picture, 0, 1, 0x17, 0x32, 0x39, 0), "a clear pixel shows the colour behind the wallpaper");
	wallpaper_picture_clear(&picture);
	/* With three masks only, the pixels start four bytes earlier and the
	 * fourth byte of a pixel means nothing: every pixel is opaque. */
	memmove(bytes + 66, bytes + 70, 16);
	put32(bytes + 10, 66);
	CHECK_RC(wallpaper_pick_read_bmp(bytes, size - 4, &picture, reason, sizeof(reason)), 0, "32-bit BMP with three masks is read");
	CHECK(colour_at(&picture, 1, 0, 0, 255, 0, 0) && colour_at(&picture, 0, 1, 90, 90, 90, 0),
	      "without a mask of transparency every pixel is opaque");
	wallpaper_picture_clear(&picture);

	memset(&picture, 0xab, sizeof(picture));
	size = bmp_of(bytes, 4, 1, 8, indexed, palette, 2, NULL);
	CHECK_I(wallpaper_pick_read_bmp(bytes, size, &picture, reason, sizeof(reason)), 0, "8-bit BMP with a palette is read");
	CHECK_I(picture.width, 4, "width of the 8-bit BMP");
	CHECK(colour_at(&picture, 0, 0, 255, 0, 0, 0) && colour_at(&picture, 1, 0, 0, 0, 255, 0) &&
	      colour_at(&picture, 3, 0, 0, 0, 255, 0), "the palette turns the indexes into colours");
	wallpaper_picture_clear(&picture);
	/* The pixels start inside the palette the header names (here after its
	 * first entry): the entry that is there is used, an index beyond it
	 * shows the first one, and the pixels are never taken for colours. */
	memset(&picture, 0xab, sizeof(picture));
	memmove(bytes + 58, bytes + 62, 4);
	put32(bytes + 10, 58);
	CHECK_RC(wallpaper_pick_read_bmp(bytes, 62, &picture, reason, sizeof(reason)), 0,
		 "an 8-bit BMP whose pixels start inside its palette is read: %s", reason);
	CHECK(colour_at(&picture, 0, 0, 255, 0, 0, 0) && colour_at(&picture, 1, 0, 255, 0, 0, 0) &&
	      colour_at(&picture, 3, 0, 255, 0, 0, 0), "an index beyond the palette shows its first entry");
	wallpaper_picture_clear(&picture);
	/* Eight bits without any palette before the pixels. */
	memmove(bytes + 54, bytes + 58, 4);
	put32(bytes + 10, 54);
	CHECK_I(wallpaper_pick_read_bmp(bytes, 58, &picture, reason, sizeof(reason)), -1, "an 8-bit BMP without a palette is refused");
	CHECK(strstr(reason, "BMP") != NULL, "the refusal names BMP: %s", reason);
	CHECK(picture.rgb == NULL, "nothing was left in the picture");

	/* A header longer than any the formats write out (140 bytes here): it is
	 * taken as long as the file holds it, and the pixels begin where the file
	 * says they do. */
	size = bmp_of(bytes, 3, 2, 24, pixels, NULL, 0, NULL);
	memmove(bytes + 154, bytes + 54, size - 54);
	memset(bytes + 54, 0, 100);
	put32(bytes + 14, 140);
	put32(bytes + 10, 154);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_RC(wallpaper_pick_read_bmp(bytes, size + 100, &picture, reason, sizeof(reason)), 0,
		 "a BMP with a header of 140 bytes is read: %s", reason);
	CHECK(colour_at(&picture, 0, 0, 255, 0, 0, 0) && colour_at(&picture, 2, 1, 128, 128, 128, 0),
	      "its pixels are where the file says");
	wallpaper_picture_clear(&picture);
	/* A header that is not in the file is refused, whatever length it names. */
	CHECK_I(wallpaper_pick_read_bmp(bytes, 100, &picture, reason, sizeof(reason)), -1, "a file shorter than its header is refused");
	put32(bytes + 14, 0xfffffff0u);
	CHECK_I(wallpaper_pick_read_bmp(bytes, size + 100, &picture, reason, sizeof(reason)), -1, "a header length beyond the file is refused");
	CHECK(picture.rgb == NULL, "nothing was left in the picture");
	/* A pixel offset beyond the end of the file. */
	size = bmp_of(bytes, 3, 2, 24, pixels, NULL, 0, NULL);
	put32(bytes + 10, (uint32_t)size + 4);
	CHECK_I(wallpaper_pick_read_bmp(bytes, size, &picture, reason, sizeof(reason)), -1, "pixels said to start past the file are refused");
	CHECK(strstr(reason, "不完整") != NULL, "the refusal says the file is incomplete: %s", reason);

	/* Sixteen bits a pixel are not something the desktop reads. */
	size = bmp_of(bytes, 3, 2, 24, thin, NULL, 0, NULL);
	bytes[28] = 16;
	bytes[29] = 0;
	CHECK_I(wallpaper_pick_read_bmp(bytes, size, &picture, reason, sizeof(reason)), -1, "a 16-bit BMP is refused with a reason");
	CHECK(strstr(reason, "16") != NULL, "the refusal says how many bits it has: %s", reason);
	bytes[28] = 24;
	/* A width of zero, and a file that ends before its header. */
	bytes[18] = 0;
	CHECK_I(wallpaper_pick_read_bmp(bytes, size, &picture, reason, sizeof(reason)), -1, "a BMP without width is refused");
	CHECK_I(wallpaper_pick_read_bmp(bytes, 20, &picture, reason, sizeof(reason)), -1, "twenty bytes are not a BMP");
	CHECK_I(wallpaper_pick_read_bmp((const unsigned char *)"PX8 whatever is here", 20, &picture, reason, sizeof(reason)), -1,
		"another signature is not a BMP");
}

/* -------------------------------------------------------------------------
 * JPEG and WebP as other software writes them
 * ------------------------------------------------------------------------- */

/* The four quarters of the test pictures: red, green, blue, light grey. */
static int quarters(const struct wallpaper_picture *picture, int tolerance)
{
	int x = picture->width, y = picture->height;

	return colour_at(picture, x / 4, y / 4, 220, 40, 40, tolerance) &&
	       colour_at(picture, x - x / 4 - 1, y / 4, 40, 200, 60, tolerance) &&
	       colour_at(picture, x / 4, y - y / 4 - 1, 40, 60, 220, tolerance) &&
	       colour_at(picture, x - x / 4 - 1, y - y / 4 - 1, 235, 235, 235, tolerance);
}

static void test_jpeg(void)
{
	/* A grey sawtooth of 40 by 24: the sample at (x, y) is (6x + y) modulo 256. */
	unsigned char bytes[2048];
	struct wallpaper_picture picture;
	char reason[256] = "";
	size_t size, at;
	int same = 1, close = 1, frame;

	printf("== JPEG\n");
	size = unbase64(quarter_jpeg, sizeof(quarter_jpeg) / sizeof(quarter_jpeg[0]), bytes, sizeof(bytes));
	CHECK(size == 912, "the quarter picture in base64 is 912 bytes: %zu", size);
	if (size != 912)
		return;
	memset(&picture, 0xab, sizeof(picture));
	CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), 0, "baseline JPEG of 4:2:0 is read: %s", reason);
	CHECK_I(picture.width, 64, "width of the JPEG");
	CHECK_I(picture.height, 40, "height of the JPEG");
	CHECK(quarters(&picture, 12), "the four quarters have their colours");
	wallpaper_picture_clear(&picture);
	/* A file that ends before its last block is refused, not shown half decoded. */
	CHECK_I(wallpaper_pick_read_jpeg(bytes, size - 40, &picture, reason, sizeof(reason)), -1, "a JPEG without its end is refused");
	CHECK(strstr(reason, "不完整") != NULL, "the refusal says the file is incomplete: %s", reason);
	CHECK(picture.rgb == NULL, "nothing was left in the picture");
	/* The frame of the picture is where the width is written; with no width it is refused. */
	frame = 0;
	for (at = 0; at + 9 < size; ++at)
		if (bytes[at] == 0xff && bytes[at + 1] == 0xc0)
			frame = (int)at;
	CHECK(frame > 0 && bytes[frame + 7] == 0 && bytes[frame + 8] == 64, "the frame of the picture says 64 wide: at %d", frame);
	if (frame > 0) {
		bytes[frame + 7] = bytes[frame + 8] = 0;
		CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), -1, "a JPEG without width is refused");
		bytes[frame + 7] = 0;
		bytes[frame + 8] = 64;
	}
	CHECK_I(wallpaper_pick_read_jpeg(bytes, 3, &picture, reason, sizeof(reason)), -1, "three bytes are not a JPEG");
	CHECK_I(wallpaper_pick_read_jpeg((const unsigned char *)"not a jpeg", 10, &picture, reason, sizeof(reason)), -1,
		"text is not a JPEG");

	size = unbase64(grey_jpeg, sizeof(grey_jpeg) / sizeof(grey_jpeg[0]), bytes, sizeof(bytes));
	CHECK(size == 529, "the grey picture in base64 is 529 bytes: %zu", size);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), 0, "a JPEG of one component is read: %s", reason);
	CHECK_I(picture.width, 40, "width of the grey JPEG");
	CHECK_I(picture.height, 24, "height of the grey JPEG");
	if (picture.rgb) {
		/* Grey it is, and where the sawtooth is smooth it is right to a few levels. */
		for (int at = 0; at < 40 * 24; ++at)
			if (picture.rgb[3 * at] != picture.rgb[3 * at + 1] || picture.rgb[3 * at] != picture.rgb[3 * at + 2])
				same = 0;
		for (int y = 2; y < 22; ++y)
			for (int x = 0; x < 36; ++x) {
				int want = (6 * x + y) % 256;

				if (want < 239 && abs(picture.rgb[3 * (y * 40 + x)] - want) > 5)
					close = 0;
			}
	}
	CHECK(same, "a grey picture has its three channels alike");
	CHECK(close, "where the grey picture is smooth its samples are right to five levels");
	wallpaper_picture_clear(&picture);

	size = unbase64(progressive_jpeg, sizeof(progressive_jpeg) / sizeof(progressive_jpeg[0]), bytes, sizeof(bytes));
	CHECK(size == 695, "the progressive picture in base64 is 695 bytes: %zu", size);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_I(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), -1, "a progressive JPEG is refused");
	CHECK(strstr(reason, "渐进式") != NULL, "the refusal says it is progressive and what to do: %s", reason);
	CHECK(picture.rgb == NULL, "nothing was left in the picture");
}

/* -------------------------------------------------------------------------
 * Hostile JPEGs built here
 * ------------------------------------------------------------------------- */

/* A growable byte buffer for the JPEG builder below. */
struct jpeg_build {
	unsigned char *at;
	size_t size, cap;
	int drowned;
};

static void jpeg_byte(struct jpeg_build *j, unsigned char byte)
{
	if (j->size == j->cap) {
		size_t grown = j->cap ? j->cap * 2 : 256;
		unsigned char *bigger = realloc(j->at, grown);

		if (!bigger) {
			j->drowned = 1;
			return;
		}
		j->at = bigger;
		j->cap = grown;
	}
	j->at[j->size++] = byte;
}

static void jpeg_bytes(struct jpeg_build *j, const unsigned char *data, size_t len)
{
	for (size_t i = 0; i < len; ++i)
		jpeg_byte(j, data[i]);
}

/* One segment: the marker, its length and the body. */
static void jpeg_segment(struct jpeg_build *j, int marker, const unsigned char *body, size_t span)
{
	unsigned char head[2];

	jpeg_byte(j, 0xff);
	jpeg_byte(j, (unsigned char)marker);
	head[0] = (unsigned char)((span + 2) >> 8);
	head[1] = (unsigned char)((span + 2) & 0xff);
	jpeg_bytes(j, head, 2);
	jpeg_bytes(j, body, span);
}

/* A baseline JPEG of `count` components (each sampled one by one, sharing
 * one quantization table full of `quant`), a frame of `width` by `height`,
 * and a scan whose selectors name `nselect` of the ids again. Every block
 * carries a category-fifteen difference of fifteen zero bits - that is,
 * minus 32767 - and an end of block, all zero bits, so a decoder without a
 * bound on its DC predictor has to climb into the overflow. With
 * `selectors` NULL the file ends after the frame. Returns the size, or 0
 * when the buffer does not fit. */
static size_t build_jpeg(unsigned char *out, size_t cap, int width, int height,
			 const unsigned char *comp_ids, int count,
			 const unsigned char *selectors, int nselect, int quant)
{
	struct jpeg_build j = { 0 };
	unsigned char body[256];
	size_t mcus_x = (size_t)((width + 7) / 8), mcus_y = (size_t)((height + 7) / 8);
	size_t blocks = mcus_x * mcus_y * (size_t)count, bytes;

	jpeg_byte(&j, 0xff);
	jpeg_byte(&j, 0xd8);
	body[0] = 0x00;
	memset(body + 1, (unsigned char)quant, 64);
	jpeg_segment(&j, 0xdb, body, 65);
	body[0] = 8;
	body[1] = (unsigned char)(height >> 8);
	body[2] = (unsigned char)height;
	body[3] = (unsigned char)(width >> 8);
	body[4] = (unsigned char)width;
	body[5] = (unsigned char)count;
	for (int i = 0; i < count; ++i) {
		body[6 + 3 * i] = comp_ids[i];
		body[7 + 3 * i] = 0x11;
		body[8 + 3 * i] = 0x00;
	}
	jpeg_segment(&j, 0xc0, body, (size_t)(6 + 3 * count));
	if (!selectors) {
		jpeg_byte(&j, 0xff);
		jpeg_byte(&j, 0xd9);
		if (j.drowned || j.size > cap) {
			free(j.at);
			return 0;
		}
		memcpy(out, j.at, j.size);
		free(j.at);
		return j.size;
	}
	memset(body, 0, sizeof(body));
	body[0] = 0x00;			/* DC table 0: one code of length 5 */
	body[5] = 1;
	body[17] = 15;			/* the category of that one code */
	jpeg_segment(&j, 0xc4, body, 18);
	memset(body, 0, sizeof(body));
	body[0] = 0x10;			/* AC table 0: one code of length 1 */
	body[1] = 1;
	body[17] = 0x00;		/* the end of block */
	jpeg_segment(&j, 0xc4, body, 18);
	memset(body, 0, sizeof(body));
	body[0] = (unsigned char)nselect;
	for (int i = 0; i < nselect; ++i)
		body[1 + 2 * i] = selectors[i];
	body[2 + 2 * nselect] = 0x00;	/* Ss */
	body[3 + 2 * nselect] = 0x3f;	/* Se */
	body[4 + 2 * nselect] = 0x00;	/* Ah / Al */
	jpeg_segment(&j, 0xda, body, (size_t)(1 + 2 * nselect + 3));
	/* Twenty-one zero bits per block, rounded up to whole bytes. */
	bytes = (21 * blocks + 7) / 8;
	while (bytes--)
		jpeg_byte(&j, 0x00);
	jpeg_byte(&j, 0xff);
	jpeg_byte(&j, 0xd9);
	if (j.drowned || j.size > cap) {
		free(j.at);
		return 0;
	}
	memcpy(out, j.at, j.size);
	free(j.at);
	return j.size;
}

static void test_jpeg_hostile(void)
{
	struct wallpaper_picture picture;
	char reason[256] = "";
	unsigned char *big;
	unsigned char bytes[4096];
	size_t size;

	printf("== hostile JPEGs\n");

	/* The builder against a plain grey picture first: whatever the hostile
	 * cases say has to come from their malice, not from the builder. */
	{
		const unsigned char ids[1] = { 1 }, selectors[1] = { 1 };

		size = build_jpeg(bytes, sizeof(bytes), 64, 48, ids, 1, selectors, 1, 1);
		CHECK(size != 0, "a grey JPEG of 64 by 48 is built: %zu bytes", size);
		if (!size)
			return;
		memset(&picture, 0xab, sizeof(picture));
		CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), 0,
			 "the built grey JPEG is read: %s", reason);
		CHECK_I(picture.width, 64, "width of the built JPEG");
		CHECK_I(picture.height, 48, "height of the built JPEG");
		wallpaper_picture_clear(&picture);
	}

	/* Two components with one id leave one of them without its tables,
	 * which the decoder used to follow into a null table. */
	{
		const unsigned char ids[3] = { 1, 1, 2 };

		size = build_jpeg(bytes, sizeof(bytes), 64, 48, ids, 3, NULL, 0, 1);
		CHECK(size != 0, "a JPEG with a repeated component id is built");
		if (!size)
			return;
		memset(&picture, 0xab, sizeof(picture));
		CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), -1,
			"a repeated component id is refused: %s", reason);
		CHECK(picture.rgb == NULL, "nothing was left in the picture");
	}

	/* One selector naming two entries, with the component ids all
	 * different: the second entry would sit without its tables. */
	{
		const unsigned char ids[3] = { 1, 2, 3 }, selectors[3] = { 1, 1, 2 };

		size = build_jpeg(bytes, sizeof(bytes), 64, 48, ids, 3, selectors, 3, 1);
		CHECK(size != 0, "a JPEG with a repeated scan selector is built");
		if (!size)
			return;
		memset(&picture, 0xab, sizeof(picture));
		CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), -1,
			"a repeated scan selector is refused: %s", reason);
		CHECK(picture.rgb == NULL, "nothing was left in the picture");
	}

	/* A selector naming an id that is not in the frame at all. */
	{
		const unsigned char ids[3] = { 1, 2, 3 }, selectors[3] = { 1, 2, 9 };

		size = build_jpeg(bytes, sizeof(bytes), 64, 48, ids, 3, selectors, 3, 1);
		CHECK(size != 0, "a JPEG with an unknown scan selector is built");
		if (!size)
			return;
		memset(&picture, 0xab, sizeof(picture));
		CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), -1,
			"an unknown scan selector is refused: %s", reason);
	}

	/* Three honest components: the uniqueness rules must not bite the
	 * pictures the specification allows. */
	{
		const unsigned char ids[3] = { 1, 2, 3 }, selectors[3] = { 1, 2, 3 };

		size = build_jpeg(bytes, sizeof(bytes), 64, 48, ids, 3, selectors, 3, 1);
		CHECK(size != 0, "a grey JPEG of three components is built");
		if (!size)
			return;
		memset(&picture, 0xab, sizeof(picture));
		CHECK_RC(wallpaper_pick_read_jpeg(bytes, size, &picture, reason, sizeof(reason)), 0,
			 "three honest components are read: %s", reason);
		CHECK_I(picture.width, 64, "width of the three-component JPEG");
		wallpaper_picture_clear(&picture);
	}

	/* A picture of 257 by 257 blocks whose every difference is minus
	 * 32767 with a quantization step of 4: without a bound the DC
	 * predictor walks out of int (and its product with the step does too)
	 * around the 16385th block; with the bound of the specification it is
	 * folded back into sixteen bits and the picture is read. Under the
	 * undefined-behavior sanitizer this case is the gate. */
	{
		const unsigned char ids[1] = { 1 }, selectors[1] = { 1 };
		const size_t cap = (size_t)300 * 1024;

		big = malloc(cap);
		CHECK(big != NULL, "a buffer for the climbing JPEG is there");
		if (!big)
			return;
		size = build_jpeg(big, cap, 2056, 2056, ids, 1, selectors, 1, 4);
		CHECK(size != 0, "the climbing JPEG is built: %zu bytes", size);
		if (!size) {
			free(big);
			return;
		}
		memset(&picture, 0xab, sizeof(picture));
		CHECK_RC(wallpaper_pick_read_jpeg(big, size, &picture, reason, sizeof(reason)), 0,
			 "the climbing JPEG is read with the predictor in range: %s", reason);
		CHECK_I(picture.width, 2056, "width of the climbing JPEG");
		CHECK_I(picture.height, 2056, "height of the climbing JPEG");
		wallpaper_picture_clear(&picture);
		free(big);
	}
}

static void test_webp(void)
{
	unsigned char bytes[2048];
	struct wallpaper_picture picture;
	char reason[256] = "";
	size_t size;
	int clear = 1;

	printf("== WebP\n");
	size = unbase64(lossless_webp, sizeof(lossless_webp) / sizeof(lossless_webp[0]), bytes, sizeof(bytes));
	CHECK(size == 78, "the lossless WebP in base64 is 78 bytes: %zu", size);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_RC(wallpaper_pick_read_webp(bytes, size, &picture, reason, sizeof(reason)), 0, "a lossless WebP is read: %s", reason);
	if (picture.rgb) {
		CHECK_I(picture.width, 64, "width of the WebP");
		CHECK_I(picture.height, 40, "height of the WebP");
		CHECK(quarters(&picture, 0), "a lossless WebP keeps its four quarters exactly");
	} else if (strstr(reason, "解码库")) {
		++g_skip;
		printf("skipped: no WebP library on this system\n");
	}
	wallpaper_picture_clear(&picture);
	CHECK_I(wallpaper_pick_read_webp(bytes, size - 20, &picture, reason, sizeof(reason)), -1, "a WebP without its end is refused");
	CHECK_I(wallpaper_pick_read_webp((const unsigned char *)"RIFF1234WAVEjunkjunk", 20, &picture, reason, sizeof(reason)), -1,
		"a RIFF file that is not WebP is refused");

	size = unbase64(see_through_webp, sizeof(see_through_webp) / sizeof(see_through_webp[0]), bytes, sizeof(bytes));
	CHECK(size == 336, "the see-through WebP in base64 is 336 bytes: %zu", size);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_RC(wallpaper_pick_read_webp(bytes, size, &picture, reason, sizeof(reason)), 0, "a WebP with loss and transparency is read: %s", reason);
	if (picture.rgb) {
		/* Every other pixel is clear: each of them shows the colour behind the wallpaper. */
		for (int y = 0; y < 40 && clear; ++y)
			for (int x = (y + 1) % 2; x < 64; x += 2)
				if (!colour_at(&picture, x, y, 0x17, 0x32, 0x39, 0))
					clear = 0;
		CHECK(clear, "the clear pixels of a WebP show the colour behind the wallpaper");
	}
	wallpaper_picture_clear(&picture);
}

/* -------------------------------------------------------------------------
 * Files
 * ------------------------------------------------------------------------- */

static void test_files(void)
{
	static const unsigned char rgb[18] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 10, 20, 30, 200, 100, 50, 1, 2, 3 };
	unsigned char bytes[2048];
	struct wallpaper_picture picture;
	char reason[256] = "", path[PATH_MAX];
	unsigned char *png;
	size_t size;

	printf("== files\n");
	png = png_of(rgb, 3, 2, 0, &size);
	CHECK(png != NULL, "a PNG could be written");
	if (!png)
		return;
	/* Known by what they start with, whatever their names. */
	strcpy(path, under("holiday.dat"));
	write_file(path, png, size);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_RC(wallpaper_pick_read(path, &picture, reason, sizeof(reason)), 0, "a PNG under another name is read: %s", reason);
	CHECK_I(picture.width, 3, "width read from the file");
	wallpaper_picture_clear(&picture);
	size = unbase64(quarter_jpeg, sizeof(quarter_jpeg) / sizeof(quarter_jpeg[0]), bytes, sizeof(bytes));
	strcpy(path, under("really-a-jpeg.png"));
	write_file(path, bytes, size);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_RC(wallpaper_pick_read(path, &picture, reason, sizeof(reason)), 0, "a JPEG named .png is read as a JPEG: %s", reason);
	CHECK_I(picture.width, 64, "width of the JPEG read from the file");
	wallpaper_picture_clear(&picture);
	free(png);

	strcpy(path, under("notes.txt"));
	write_file(path, "good morning", 12);
	memset(&picture, 0xab, sizeof(picture));
	CHECK_I(wallpaper_pick_read(path, &picture, reason, sizeof(reason)), -1, "a text file is refused");
	CHECK(strstr(reason, "不支持的图片格式") != NULL && strstr(reason, "JPG") != NULL, "the refusal names the formats that work: %s", reason);
	CHECK(picture.rgb == NULL && picture.width == 0, "nothing was left in the picture");

	strcpy(path, under("moved-away.png"));
	CHECK_I(wallpaper_pick_read(path, &picture, reason, sizeof(reason)), -1, "a file that is gone is refused");
	CHECK(strstr(reason, "找不到") != NULL, "the refusal says the file is gone: %s", reason);
	CHECK_RC(wallpaper_pick_read(root_dir, &picture, reason, sizeof(reason)), -1, "a folder is refused");
	CHECK(reason[0] != '\0', "the refusal of a folder says why");
	strcpy(path, under("empty.jpg"));
	write_file(path, "", 0);
	CHECK_I(wallpaper_pick_read(path, &picture, reason, sizeof(reason)), -1, "an empty file is refused");
}

/* -------------------------------------------------------------------------
 * Scaling and keeping as a PNG
 * ------------------------------------------------------------------------- */

static void test_scaling(void)
{
	struct wallpaper_picture picture = { 0 }, again = { 0 };
	unsigned char *png;
	char reason[256] = "";
	size_t size;
	int right = 1;

	printf("== scaling and keeping\n");
	/* 2560 by 1600 of 2 by 2 blocks of one colour each: the mean of each block. */
	picture.width = 2560;
	picture.height = 1600;
	picture.rgb = malloc(3 * (size_t)picture.width * (size_t)picture.height);
	CHECK(picture.rgb != NULL, "room for a 2560 by 1600 picture");
	if (!picture.rgb)
		return;
	for (int y = 0; y < 1600; ++y)
		for (int x = 0; x < 2560; ++x) {
			unsigned char *at = picture.rgb + 3 * ((size_t)y * 2560 + (size_t)x);

			at[0] = (unsigned char)(x % 2 ? 10 : 200);
			at[1] = (unsigned char)(x / 1280 * 100 + y / 800 * 50);
			at[2] = (unsigned char)(y % 2 ? 240 : 20);
		}
	CHECK_I(wallpaper_picture_shrink(&picture, WALLPAPER_PICK_WIDTH, WALLPAPER_PICK_HEIGHT), 0, "the picture is scaled down");
	CHECK_I(picture.width, 1280, "it is 1280 wide");
	CHECK_I(picture.height, 800, "it is 800 high");
	if (picture.rgb) {
		/* Each sample is the mean of four: (200 + 10) / 2 and (20 + 240) / 2. */
		for (int at = 0; at < 1280 * 800; ++at) {
			const unsigned char *px = picture.rgb + 3 * (size_t)at;
			int x = at % 1280, y = at / 1280;

			if (px[0] != 105 || px[2] != 130 || px[1] != (x >= 640 ? 100 : 0) + (y >= 400 ? 50 : 0))
				right = 0;
		}
	}
	CHECK(right, "every sample of the scaled picture is the mean of the four it covers");

	/* Kept as a PNG, it comes back as it was. */
	CHECK_I(wallpaper_pick_encode(&picture, &png, &size), 0, "the picture is kept as a PNG");
	CHECK(png != NULL && size > 8 && !memcmp(png, "\x89PNG\r\n\x1a\n", 8), "what is kept is a PNG of %zu bytes", size);
	if (png) {
		CHECK_I(wallpaper_pick_read_png(png, size, &again, reason, sizeof(reason)), 0, "the kept PNG is read back");
		CHECK(again.width == picture.width && again.height == picture.height && again.rgb && picture.rgb &&
		      !memcmp(again.rgb, picture.rgb, 3 * (size_t)picture.width * (size_t)picture.height), "it comes back pixel for pixel");
		wallpaper_picture_clear(&again);
		free(png);
	}
	wallpaper_picture_clear(&picture);

	/* A picture that fits is left alone; one that is a pixel too wide is halved. */
	picture.width = 1281;
	picture.height = 800;
	picture.rgb = malloc(3 * 1281 * 800);
	if (picture.rgb) {
		CHECK_I(wallpaper_picture_shrink(&picture, WALLPAPER_PICK_WIDTH, WALLPAPER_PICK_HEIGHT), 0, "1281 by 800 is scaled down");
		CHECK_I(picture.width, 640, "it is 640 wide");
		CHECK_I(picture.height, 400, "it is 400 high");
	} else {
		CHECK(picture.rgb != NULL, "room for a 1281 by 800 picture");
	}
	wallpaper_picture_clear(&picture);
	picture.width = 1000;
	picture.height = 500;
	picture.rgb = malloc(3 * 1000 * 500);
	if (picture.rgb) {
		memset(picture.rgb, 7, 3 * 1000 * 500);
		CHECK_I(wallpaper_picture_shrink(&picture, WALLPAPER_PICK_WIDTH, WALLPAPER_PICK_HEIGHT), 0, "1000 by 500 is scaled");
		CHECK(picture.width == 1000 && picture.height == 500, "a picture that fits keeps its size");
		CHECK(picture.rgb && picture.rgb[0] == 7, "and its pixels are not touched");
	}
	wallpaper_picture_clear(&picture);
	/* A picture of one pixel shrinks to nothing without harm. */
	picture.width = 1;
	picture.height = 1;
	picture.rgb = malloc(3);
	if (picture.rgb)
		memset(picture.rgb, 9, 3);
	CHECK_I(wallpaper_picture_shrink(&picture, 1, 1), 0, "one pixel fits");
	CHECK_I(picture.width, 1, "one pixel stays one pixel");
	wallpaper_picture_clear(&picture);
	CHECK(picture.rgb == NULL, "a cleared picture has no pixels");
}

/* -------------------------------------------------------------------------
 * The canvas state
 * ------------------------------------------------------------------------- */

/* What the canvas state holds for a canvas: the name and the size of the picture. */
static int stored(sqlite3 *db, int64_t canvas, char *name, size_t cap, int *bytes)
{
	sqlite3_stmt *q = NULL;
	int found = 0;

	if (sqlite3_prepare_v2(db, "SELECT name,length(image) FROM canvas_wallpaper WHERE canvas_id=?1", -1, &q, NULL) != SQLITE_OK)
		return -1;
	sqlite3_bind_int64(q, 1, canvas);
	if (sqlite3_step(q) == SQLITE_ROW) {
		found = 1;
		if (name)
			snprintf(name, cap, "%s", (const char *)sqlite3_column_text(q, 0));
		if (bytes)
			*bytes = sqlite3_column_int(q, 1);
	}
	sqlite3_finalize(q);
	return found;
}

static void same_picture(const struct wallpaper_picture *a, const struct wallpaper_picture *b, const char *what)
{
	CHECK(a->width == b->width && a->height == b->height && !!a->rgb == !!b->rgb, "%s: the same size, %d by %d", what, a->width, a->height);
	CHECK(!a->rgb || !memcmp(a->rgb, b->rgb, 3 * (size_t)a->width * (size_t)a->height), "%s: the same pixels", what);
}

static void test_state(void)
{
	static const unsigned char rgb[18] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 10, 20, 30, 200, 100, 50, 1, 2, 3 };
	struct canvas_ui first = { 0 }, second = { 0 };
	struct wallpaper_picture before = { 0 };
	unsigned char bytes[2048];
	char reason[256] = "", title[160], name[NAME_MAX + 1], path[PATH_MAX];
	sqlite3 *db = NULL;
	unsigned char *png;
	int length = 0;
	size_t size, at;

	printf("== canvas state\n");
	strcpy(path, under("state.db"));
	CHECK_I(sqlite3_open(path, &db), SQLITE_OK, "a canvas state of its own is opened");
	if (!db)
		return;
	/* A picture of the user's own, and a long name that cannot be shown whole. */
	png = png_of(rgb, 3, 2, 0, &size);
	CHECK(png != NULL, "a PNG could be written");
	if (!png)
		return;
	strcpy(path, under("晨光.png"));
	write_file(path, png, size);
	free(png);
	strcpy(path, under("state.db"));
	first.dock = db;
	first.current.id = 7;
	first.layout.wallpaper = CANVAS_BASALT;

	wallpaper_pick_load(&first);
	CHECK(first.local_picture.rgb == NULL && first.local_name[0] == '\0', "nothing is shown for it");
	wallpaper_pick_title(&first, CANVAS_BASALT, title, sizeof(title));
	CHECK_STR(title, canvas_wallpaper_title(CANVAS_BASALT), "a canvas without a picture names its built-in wallpaper");

	strcpy(path, under("晨光.png"));
	CHECK_RC(wallpaper_pick_choose(&first, path, reason, sizeof(reason)), 0, "a picture is chosen: %s", reason);
	CHECK_I(first.local_picture.width, 3, "it is 3 wide");
	CHECK_I(first.local_picture.height, 2, "it is 2 high");
	CHECK_STR(first.local_name, "晨光.png", "the file it came from is kept");
	CHECK(first.thumbnail.rgb != NULL && first.thumbnail.width == 3 && first.thumbnail.height == 2, "its small copy is made");
	CHECK(first.app_notice[0] != '\0' && strstr(first.app_notice, "晨光.png") != NULL, "the panel says what was set: %s", first.app_notice);
	CHECK_I(stored(db, 7, name, sizeof(name), &length), 1, "the canvas state has a row for the canvas");
	CHECK_STR(name, "晨光.png", "the row names the file");
	CHECK(length > 8, "the row holds the picture as a PNG of %d bytes", length);
	CHECK_I(stored(db, 8, name, sizeof(name), &length), 0, "another canvas has no row");
	wallpaper_pick_title(&first, CANVAS_BASALT, title, sizeof(title));
	CHECK_STR(title, "本地图片「晨光.png」", "the picture is named in the title");
	wallpaper_pick_title(&first, CANVAS_FJORD, title, sizeof(title));
	CHECK_STR(title, canvas_wallpaper_title(CANVAS_FJORD), "a built-in wallpaper on preview is named as itself");

	/* Another run, the same canvas: the picture is there again, pixel for pixel. */
	second.dock = db;
	second.current.id = 7;
	second.layout.wallpaper = CANVAS_BASALT;
	wallpaper_pick_load(&second);
	before = first.local_picture;
	CHECK(second.local_picture.rgb != NULL, "the picture was read back");
	same_picture(&second.local_picture, &before, "the picture read back");
	CHECK_STR(second.local_name, "晨光.png", "so was its name");
	CHECK(second.thumbnail.rgb != NULL, "and its small copy is made again");
	second.current.id = 8;
	wallpaper_pick_load(&second);
	CHECK(second.local_picture.rgb == NULL && second.local_name[0] == '\0', "another canvas shows no picture of its own");
	wallpaper_pick_title(&second, CANVAS_BASALT, title, sizeof(title));
	CHECK_STR(title, canvas_wallpaper_title(CANVAS_BASALT), "and names its built-in wallpaper");
	second.current.id = 7;
	wallpaper_pick_load(&second);
	CHECK(second.local_picture.rgb != NULL && second.local_picture.width == 3, "coming back to the canvas, the picture is read again");

	/* A file that cannot be used changes nothing. */
	strcpy(path, under("nothing-here.jpg"));
	CHECK_I(wallpaper_pick_choose(&second, path, reason, sizeof(reason)), -1, "a file that is gone is not chosen");
	CHECK(strstr(reason, "找不到") != NULL, "and says why: %s", reason);
	CHECK(second.local_picture.rgb != NULL && second.local_picture.width == 3 && second.local_name[0] != '\0',
	      "the picture on show is left as it was");
	strcpy(path, under("state.db"));
	CHECK_I(wallpaper_pick_choose(&second, path, reason, sizeof(reason)), -1, "the canvas state is not a picture");
	CHECK(second.local_picture.rgb != NULL && !strcmp(second.local_name, "晨光.png"), "the picture on show is still the one chosen");

	/* A JPEG takes the place of the PNG. */
	size = unbase64(quarter_jpeg, sizeof(quarter_jpeg) / sizeof(quarter_jpeg[0]), bytes, sizeof(bytes));
	strcpy(path, under("quarters.JPG"));
	write_file(path, bytes, size);
	CHECK_RC(wallpaper_pick_choose(&second, path, reason, sizeof(reason)), 0, "a JPEG is chosen in place of the PNG: %s", reason);
	CHECK_I(second.local_picture.width, 64, "it is 64 wide");
	CHECK_STR(second.local_name, "quarters.JPG", "the file it came from is kept, upper case and all");
	CHECK_I(stored(db, 7, name, sizeof(name), &length), 1, "the canvas still has one row");
	CHECK_STR(name, "quarters.JPG", "the row names the new file");
	CHECK_I(stored(db, 8, name, sizeof(name), &length), 0, "still nothing for another canvas");
	CHECK(second.thumbnail.rgb != NULL && second.thumbnail.width == 64 && second.thumbnail.height == 40, "the small copy follows");

	/* A name too long to show whole is cut on the edge of a character. */
	for (at = 0; at < 80; ++at)
		memcpy(name + 3 * at, "图", 3);
	memcpy(name + 3 * at, ".png", 5);
	strcpy(path, under(name));
	write_file(path, bytes, size);
	CHECK_RC(wallpaper_pick_choose(&second, path, reason, sizeof(reason)), 0, "a picture with a long Chinese name is chosen: %s", reason);
	CHECK_STR(second.local_name, name, "its whole name is kept");
	wallpaper_pick_title(&second, CANVAS_BASALT, title, sizeof(title));
	CHECK(strlen(title) < sizeof(title) && is_utf8(title), "the title with the long name is whole text: %s", title);
	CHECK(strstr(title, "…") != NULL && strstr(title, "本地图片「") != NULL, "and says with an ellipsis that the name was cut: %s", title);
	CHECK(is_utf8(second.app_notice), "the notice with the long name is whole text: %s", second.app_notice);

	/* Back to the built-in wallpaper, for good. */
	CHECK_RC(wallpaper_pick_restore(&second, reason, sizeof(reason)), 0, "the picture is given up: %s", reason);
	CHECK(second.local_picture.rgb == NULL && second.local_name[0] == '\0' && second.thumbnail.rgb == NULL, "nothing is shown any more");
	CHECK_I(stored(db, 7, name, sizeof(name), &length), 0, "the canvas state has no row for the canvas any more");
	CHECK_I(wallpaper_pick_restore(&second, reason, sizeof(reason)), 0, "giving it up again does no harm");
	second.current.id = 7;
	wallpaper_pick_load(&second);
	CHECK(second.local_picture.rgb == NULL, "nothing comes back from the canvas state");

	/* Without a canvas state the change holds for this run and says so. */
	second.dock = NULL;
	CHECK_I(wallpaper_pick_choose(&second, path, reason, sizeof(reason)), 0, "a picture is shown even without a canvas state");
	CHECK(second.local_picture.rgb != NULL && strstr(second.app_notice, "没能写进") != NULL, "and the panel says it could not be kept: %s",
	      second.app_notice);
	CHECK_I(wallpaper_pick_restore(&second, reason, sizeof(reason)), -1, "giving it up cannot be kept either");
	CHECK(second.local_picture.rgb == NULL, "but it holds for this run");
	CHECK(strstr(reason, "重启后") != NULL, "and says what will happen after a restart: %s", reason);
	second.dock = db;
	CHECK_I(sqlite3_table_column_metadata(db, NULL, "canvas_wallpaper", "image", NULL, NULL, NULL, NULL, NULL), SQLITE_OK,
		"the table of the pictures is one of the canvas state");
	wallpaper_picture_clear(&first.local_picture);
	wallpaper_picture_clear(&first.thumbnail);
	wallpaper_picture_clear(&second.local_picture);
	wallpaper_picture_clear(&second.thumbnail);
	sqlite3_close(db);
}

/* -------------------------------------------------------------------------
 * Main
 * ------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
	char leaf[64];
	const char *child;

	if (argc != 2) {
		fputs("usage: test_wallpaper_pick <root>\n", stderr);
		return 2;
	}
	umask(0);
	if (!realpath(argv[1], root_dir))
		die("cannot resolve %s: %s", argv[1], strerror(errno));
	if (snprintf(leaf, sizeof(leaf), "wallpapers-%ld", (long)getpid()) >= (int)sizeof(leaf))
		die("the name of the directory does not fit");
	child = under(leaf);
	if (mkdir(child, 0700) != 0)
		die("cannot make %s: %s", child, strerror(errno));
	snprintf(root_dir, sizeof(root_dir), "%s", child);

	test_png();
	test_bmp();
	test_jpeg();
	test_jpeg_hostile();
	test_webp();
	test_files();
	test_scaling();
	test_state();

	rm_rf(root_dir);
	printf("\ntest_wallpaper_pick: %zu checks, %zu passed, %zu failed, %zu skipped\n", g_pass + g_fail, g_pass, g_fail, g_skip);
	printf("test_wallpaper_pick: %s\n", g_fail ? "FAIL" : "PASS");
	return g_fail ? 1 : 0;
}
