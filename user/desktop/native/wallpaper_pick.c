/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "wallpaper_pick.h"
#include "wallpaper_pick_jpeg.h"
#include "desktop_lang.h"
#include "sqlite3.h"
#include <png.h>

#include <dlfcn.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The picture stays with its canvas in the canvas state, beside the rows of
 * the dock (dock_settings): one row per canvas, the file it came from and the
 * picture as a PNG. The table is additive, so a workspace written here still
 * opens with an older shell. */
#define WALLPAPER_SCHEMA "CREATE TABLE IF NOT EXISTS canvas_wallpaper(" \
	"canvas_id INTEGER PRIMARY KEY, name TEXT NOT NULL, image BLOB NOT NULL)"
enum { FILE_LIMIT = 64u * 1024u * 1024u,	/* an image file is read whole up to this size */
       NAME_SHOWN = 60,			/* bytes of a file name shown in a title */
       NAME_IN_NOTICE = 36 };		/* the same in a line of the status area */

/* The dark colour the desktop has where a wallpaper is missing: see-through
 * pixels of a picture are laid over it. */
static const unsigned char behind[3] = { 0x17, 0x32, 0x39 };

int wallpaper_pick_refuse(char *reason, size_t cap, const char *format, ...)
{
	va_list ap;

	if (reason && cap) {
		va_start(ap, format);
		vsnprintf(reason, cap, format, ap);
		va_end(ap);
	}
	return -1;
}

void wallpaper_picture_clear(struct wallpaper_picture *picture)
{
	free(picture->rgb);
	picture->rgb = NULL;
	picture->width = picture->height = 0;
}

/* -------------------------------------------------------------------------
 * Reading: PNG, BMP, WebP, and the file that holds one of them
 * ------------------------------------------------------------------------- */

static int read_png(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap)
{
	png_image png = { .version = PNG_IMAGE_VERSION };
	unsigned char *rgb, *with_alpha;
	size_t at, pixels;
	int alpha;

	if (!png_image_begin_read_from_memory(&png, data, size)) {
		png_image_free(&png);
		return wallpaper_pick_refuse(reason, cap, L_("这张 PNG 图片读不出来：文件可能已经损坏，或者不是 PNG 图片。"));
	}
	if (!png.width || !png.height || (uint64_t)png.width * png.height > WALLPAPER_PICK_PIXELS) {
		png_image_free(&png);
		return wallpaper_pick_refuse(reason, cap, L_("这张图片太大（超过 %lu 万像素），不能用作壁纸。"),
				      (unsigned long)(WALLPAPER_PICK_PIXELS / 10000));
	}
	/* What the picture has is named before its output format is set: with
	 * see-through pixels it is read with them, to be laid over the colour
	 * behind the wallpaper here, plain in the numbers of the picture. */
	alpha = (png.format & PNG_FORMAT_FLAG_ALPHA) != 0;
	png.format = alpha ? PNG_FORMAT_RGBA : PNG_FORMAT_RGB;
	pixels = (size_t)png.width * png.height;
	rgb = malloc(3 * pixels);
	with_alpha = alpha ? malloc(4 * pixels) : NULL;
	if (!rgb || (alpha && !with_alpha)) {
		free(rgb);
		free(with_alpha);
		png_image_free(&png);
		return wallpaper_pick_refuse(reason, cap, L_("内存不足，没能读入这张图片。"));
	}
	if (!png_image_finish_read(&png, NULL, alpha ? with_alpha : rgb, 0, NULL)) {
		free(rgb);
		free(with_alpha);
		png_image_free(&png);
		return wallpaper_pick_refuse(reason, cap, L_("这张 PNG 图片读不出来：文件可能已经损坏。"));
	}
	png_image_free(&png);
	for (at = 0; at < pixels; ++at) {
		const unsigned char *from = with_alpha ? with_alpha + 4 * at : rgb + 3 * at;
		unsigned int weight = with_alpha ? from[3] : 255u;

		for (int i = 0; i < 3; ++i)
			rgb[3 * at + i] = (unsigned char)((from[i] * weight + behind[i] * (255u - weight) + 127u) / 255u);
	}
	free(with_alpha);
	out->rgb = rgb;
	out->width = (int)png.width;
	out->height = (int)png.height;
	return 0;
}

int wallpaper_pick_read_png(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap)
{
	out->rgb = NULL;
	out->width = out->height = 0;
	return read_png(data, size, out, reason, cap);
}

static uint32_t little(const unsigned char *at, int bytes)
{
	uint32_t value = 0;

	for (int i = 0; i < bytes; ++i)
		value |= (uint32_t)at[i] << (8 * i);
	return value;
}

/* Where the eight bits of a colour channel lie in a pixel of 32 bits, when
 * `mask` is such a channel; a channel without a mask has no bits. */
static int channel(uint32_t mask, int *shift)
{
	int at = 0;

	*shift = 0;
	if (!mask)
		return 1;
	while (!(mask & (1u << at)))
		++at;
	*shift = at;
	return at <= 24 && mask == (0xffu << at);
}

/* Windows BMP without compression: 8 bits with a palette, 24 bits, or 32 bits
 * with or without a channel of transparency. */
int wallpaper_pick_read_bmp(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap)
{
	const char *broken = L_("这张 BMP 图片读不出来：文件可能已经损坏，或者不是 BMP 图片。");
	const char *cut_short = L_("这张 BMP 图片不完整，读不出来。");
	uint32_t offset, header, compression, colours, masks[4] = { 0xff0000u, 0xff00u, 0xffu, 0 };
	int shifts[4] = { 16, 8, 0, 24 }, transparent = 0, core, width, bits, stride, count = 0, bottom_up;
	unsigned char table[256][3];
	int64_t rows, pixel_count;
	unsigned char *rgb;
	size_t palette_at;

	out->rgb = NULL;
	out->width = out->height = 0;
	if (size < 26 || data[0] != 'B' || data[1] != 'M')
		return wallpaper_pick_refuse(reason, cap, "%s", broken);
	offset = little(data + 10, 4);
	header = little(data + 14, 4);
	core = header == 12;
	/* BITMAPCOREHEADER is 12 bytes. Every other header, BITMAPINFOHEADER and
	 * the later ones (40, 52, 56, 64, 108 and 124 bytes are written out
	 * there), starts with the same 40 bytes and says by its length only how
	 * much more it has: so any length from 40 on is taken, as long as the
	 * file holds it. What the picture needs is in those 40 bytes; the masks
	 * of BI_BITFIELDS, if any, are in fixed places after them. */
	if ((header != 12 && header < 40) || (size_t)header > size - 14)
		return wallpaper_pick_refuse(reason, cap, "%s", broken);
	/* The pixels begin where the file says, and every one of them is in it. */
	if (offset > size)
		return wallpaper_pick_refuse(reason, cap, "%s", cut_short);
	if (core) {
		width = (int)little(data + 18, 2);
		rows = (int64_t)little(data + 20, 2);
		bits = (int)little(data + 24, 2);
		compression = colours = 0;
	} else {
		width = (int32_t)little(data + 18, 4);
		rows = (int32_t)little(data + 22, 4);
		bits = (int)little(data + 28, 2);
		compression = little(data + 30, 4);
		colours = little(data + 46, 4);
	}
	if (width < 1)
		return wallpaper_pick_refuse(reason, cap, "%s", broken);
	/* A negative height is an image stored from its top row down. */
	bottom_up = rows > 0;
	if (rows < 0)
		rows = -rows;
	pixel_count = (int64_t)width * rows;
	if (pixel_count > WALLPAPER_PICK_PIXELS)
		return wallpaper_pick_refuse(reason, cap, L_("这张图片太大（超过 %lu 万像素），不能用作壁纸。"),
			      (unsigned long)(WALLPAPER_PICK_PIXELS / 10000));
	if (pixel_count < 1)
		return wallpaper_pick_refuse(reason, cap, "%s", broken);
	palette_at = 14 + (size_t)header;
	if (!core && compression == 3) {
		/* BI_BITFIELDS: the channels are named in three masks (or four: the
		 * fourth names the transparency). The masks are part of a header of
		 * 52 bytes or more; after the 40-byte header they are written between
		 * the header and the pixels, the fourth only where the pixels start
		 * late enough for it to be there. */
		size_t where = header >= 52 ? 54 : palette_at;
		int fourth = header >= 56 || offset >= palette_at + 16;

		if (header < 52)
			palette_at += 12;
		if (size < where + (fourth ? 16u : 12u))
			return wallpaper_pick_refuse(reason, cap, "%s", cut_short);
		for (int i = 0; i < (fourth ? 4 : 3); ++i) {
			masks[i] = little(data + where + 4 * (size_t)i, 4);
			if (!channel(masks[i], &shifts[i]))
				return wallpaper_pick_refuse(reason, cap, L_("这张 BMP 图片的颜色排列不支持；请另存为 24 位 BMP 或 PNG。"));
		}
		transparent = fourth && masks[3] != 0;
	}
	memset(table, 0, sizeof(table));
	if (bits == 8) {
		size_t entry_bytes, room;

		if (compression != 0)
			return wallpaper_pick_refuse(reason, cap, L_("这张 BMP 图片用了压缩，不支持；请另存为 24 位 BMP 或 PNG。"));
		/* The palette has the entries the header names, 256 when it names
		 * none. It never reaches past where the pixels start: a file that
		 * keeps fewer entries than it names is read with the ones it has (an
		 * index beyond them shows the first), so the pixels are never taken
		 * for colours. */
		entry_bytes = core ? 3u : 4u;
		count = colours && colours <= 256 ? (int)colours : 256;
		if (offset < palette_at)
			return wallpaper_pick_refuse(reason, cap, "%s", cut_short);
		room = (offset - palette_at) / entry_bytes;
		if (!room)
			return wallpaper_pick_refuse(reason, cap, "%s", broken);
		if ((size_t)count > room)
			count = (int)room;
		for (int i = 0; i < count; ++i) {
			uint32_t entry = little(data + palette_at + (size_t)i * entry_bytes, core ? 3 : 4);

			table[i][0] = (unsigned char)(entry >> 16);
			table[i][1] = (unsigned char)(entry >> 8);
			table[i][2] = (unsigned char)entry;
		}
	} else if (compression != 0 && compression != 3) {
		return wallpaper_pick_refuse(reason, cap, L_("这张 BMP 图片用了压缩，不支持；请另存为 24 位 BMP 或 PNG。"));
	}
	if (bits != 8 && bits != 24 && bits != 32)
		return wallpaper_pick_refuse(reason, cap, L_("这张 BMP 图片是 %d 位的，不支持；请另存为 24 位 BMP 或 PNG。"), bits);
	stride = (int)(((int64_t)width * bits + 31) / 32 * 4);
	if (offset < palette_at || offset > size || (uint64_t)(size - offset) < (uint64_t)stride * (uint64_t)rows)
		return wallpaper_pick_refuse(reason, cap, "%s", cut_short);
	rgb = malloc(3 * (size_t)pixel_count);
	if (!rgb)
		return wallpaper_pick_refuse(reason, cap, L_("内存不足，没能读入这张图片。"));
	for (int64_t y = 0; y < rows; ++y) {
		const unsigned char *src = data + offset + (size_t)(bottom_up ? rows - 1 - y : y) * (size_t)stride;
		unsigned char *dst = rgb + 3 * (size_t)y * (size_t)width;

		for (int x = 0; x < width; ++x, dst += 3) {
			if (bits == 24) {
				dst[2] = src[0];
				dst[1] = src[1];
				dst[0] = src[2];
				src += 3;
			} else if (bits == 32) {
				uint32_t pixel = little(src, 4);
				unsigned alpha = transparent ? (pixel >> shifts[3]) & 0xffu : 255u;

				src += 4;
				for (int i = 0; i < 3; ++i) {
					unsigned value = (pixel >> shifts[i]) & 0xffu;

					dst[i] = (unsigned char)((value * alpha + behind[i] * (255u - alpha) + 127u) / 255u);
				}
			} else {
				int index = *src < count ? *src : 0;

				++src;
				memcpy(dst, table[index], 3);
			}
		}
	}
	out->rgb = rgb;
	out->width = width;
	out->height = (int)rows;
	return 0;
}

int wallpaper_pick_read_webp(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap)
{
	/* The WebP library of the system, when there is one. It is not linked in,
	 * so the desktop still runs without it; it is looked for once. */
	static const char *const names[] = { "libwebp.so.7", "libwebp.so.6", "libwebp.so" };
	static int (*get_info)(const uint8_t *, size_t, int *, int *);
	static uint8_t *(*decode)(const uint8_t *, size_t, int *, int *);
	static void (*release)(void *);
	static int looked;
	const unsigned char *from;
	unsigned char *to, *end;
	int width = 0, height = 0;
	uint8_t *pixels;

	_Static_assert(sizeof(get_info) == sizeof(void *), "a function pointer is as wide as a data pointer here");
	out->rgb = NULL;
	out->width = out->height = 0;
	if (!looked) {
		void *library = NULL, *symbols[3] = { NULL, NULL, NULL };

		for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && !library; ++i)
			library = dlopen(names[i], RTLD_NOW | RTLD_LOCAL);
		symbols[0] = library ? dlsym(library, "WebPGetInfo") : NULL;
		symbols[1] = library ? dlsym(library, "WebPDecodeRGBA") : NULL;
		symbols[2] = library ? dlsym(library, "WebPFree") : NULL;
		/* dlsym() hands a function pointer back as a void *, and ISO C (this
		 * is built as C11) has no cast from a data pointer to a function
		 * pointer: the pointer is copied over byte by byte instead, they are
		 * as wide (see above). */
		if (symbols[0] && symbols[1] && symbols[2]) {
			memcpy(&get_info, &symbols[0], sizeof(get_info));
			memcpy(&decode, &symbols[1], sizeof(decode));
			memcpy(&release, &symbols[2], sizeof(release));
		}
		looked = 1;
	}
	if (!get_info)
		return wallpaper_pick_refuse(reason, cap, L_("系统里没有能用的 WebP 解码库，这张图片打不开；请先把它另存为 PNG 或 JPG。"));
	if (!get_info((const uint8_t *)data, size, &width, &height) || width < 1 || height < 1)
		return wallpaper_pick_refuse(reason, cap, L_("这张 WebP 图片读不出来：文件可能已经损坏，或者不是 WebP 图片。"));
	if ((uint64_t)width * (uint64_t)height > WALLPAPER_PICK_PIXELS)
		return wallpaper_pick_refuse(reason, cap, L_("这张图片太大（超过 %lu 万像素），不能用作壁纸。"),
				      (unsigned long)(WALLPAPER_PICK_PIXELS / 10000));
	pixels = decode((const uint8_t *)data, size, &width, &height);
	if (!pixels)
		return wallpaper_pick_refuse(reason, cap, L_("这张 WebP 图片读不出来：文件可能已经损坏。"));
	out->rgb = malloc(3 * (size_t)width * (size_t)height);
	if (!out->rgb) {
		release(pixels);
		return wallpaper_pick_refuse(reason, cap, L_("内存不足，没能读入这张图片。"));
	}
	/* What has no colour of its own shows the colour behind the wallpaper. */
	from = pixels;
	to = out->rgb;
	end = out->rgb + 3 * (size_t)width * (size_t)height;
	for (; to < end; from += 4, to += 3) {
		unsigned alpha = from[3];

		for (int i = 0; i < 3; ++i)
			to[i] = (unsigned char)((from[i] * alpha + behind[i] * (255u - alpha) + 127u) / 255u);
	}
	release(pixels);
	out->width = width;
	out->height = height;
	return 0;
}

/* The file is known by what it starts with, not by its name. */
int wallpaper_pick_read(const char *path, struct wallpaper_picture *out, char *reason, size_t cap)
{
	unsigned char *data;
	FILE *file;
	size_t size = 0;
	int result, problem;

	out->rgb = NULL;
	out->width = out->height = 0;
	file = fopen(path, "rb");
	if (!file) {
		problem = errno;
		return wallpaper_pick_refuse(reason, cap, problem == ENOENT ? L_("找不到这个文件：它可能已经被移动或删除。") :
			      problem == EACCES ? L_("没有权限读取这个文件。") : L_("无法打开这个文件，请检查它是否还在。"));
	}
	data = malloc(FILE_LIMIT);
	if (!data) {
		fclose(file);
		return wallpaper_pick_refuse(reason, cap, L_("内存不足，没能读入这张图片。"));
	}
	while (size < FILE_LIMIT) {
		size_t got = fread(data + size, 1, FILE_LIMIT - size, file);

		if (!got)
			break;
		size += got;
	}
	problem = ferror(file);
	fclose(file);
	if (problem) {
		free(data);
		return wallpaper_pick_refuse(reason, cap, L_("读取这个文件时出错：它可能不是一个文件，或者磁盘有问题。"));
	}
	if (size >= FILE_LIMIT) {
		free(data);
		return wallpaper_pick_refuse(reason, cap, L_("这个文件超过 64 MB，不能用作壁纸；请把它缩小后再试。"));
	}
	if (size >= 8 && !memcmp(data, "\x89PNG\r\n\x1a\n", 8))
		result = read_png(data, size, out, reason, cap);
	else if (size >= 2 && data[0] == 'B' && data[1] == 'M')
		result = wallpaper_pick_read_bmp(data, size, out, reason, cap);
	else if (size >= 3 && data[0] == 0xff && data[1] == 0xd8 && data[2] == 0xff)
		result = wallpaper_pick_read_jpeg(data, size, out, reason, cap);
	else if (size >= 12 && !memcmp(data, "RIFF", 4) && !memcmp(data + 8, "WEBP", 4))
		result = wallpaper_pick_read_webp(data, size, out, reason, cap);
	else
		result = wallpaper_pick_refuse(reason, cap, L_("不支持的图片格式：可以用 JPG、PNG、BMP 或 WebP。"));
	free(data);
	return result;
}

/* -------------------------------------------------------------------------
 * Scaling and keeping as a PNG
 * ------------------------------------------------------------------------- */

int wallpaper_picture_shrink(struct wallpaper_picture *picture, int max_width, int max_height)
{
	int factor = 1, width, height;
	unsigned char *rgb;

	while (picture->width > max_width * factor || picture->height > max_height * factor)
		++factor;
	if (factor == 1)
		return 0;
	width = picture->width / factor;
	height = picture->height / factor;
	if (width < 1 || height < 1)
		return -1;
	rgb = malloc(3 * (size_t)width * (size_t)height);
	if (!rgb)
		return -1;
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			/* The block may be cut short at the right and the bottom edge. */
			int span_x = picture->width - x * factor < factor ? picture->width - x * factor : factor;
			int span_y = picture->height - y * factor < factor ? picture->height - y * factor : factor;
			uint32_t sum[3] = { 0, 0, 0 };

			for (int dy = 0; dy < span_y; ++dy) {
				const unsigned char *src = picture->rgb + 3 * ((size_t)(y * factor + dy) * picture->width + (size_t)x * factor);

				for (int dx = 0; dx < span_x; ++dx, src += 3) {
					sum[0] += src[0];
					sum[1] += src[1];
					sum[2] += src[2];
				}
			}
			for (int i = 0; i < 3; ++i)
				rgb[3 * ((size_t)y * width + x) + i] = (unsigned char)(sum[i] / (uint32_t)(span_x * span_y));
		}
	}
	free(picture->rgb);
	picture->rgb = rgb;
	picture->width = width;
	picture->height = height;
	return 0;
}

int wallpaper_pick_encode(const struct wallpaper_picture *picture, unsigned char **png, size_t *size)
{
	png_image image = { .version = PNG_IMAGE_VERSION, .width = (png_uint_32)picture->width,
			    .height = (png_uint_32)picture->height, .format = PNG_FORMAT_RGB };
	png_alloc_size_t bytes = 0;
	int done;

	*png = NULL;
	*size = 0;
	/* With no buffer the call only says how much room the PNG needs. */
	(void)png_image_write_to_memory(&image, NULL, &bytes, 0, picture->rgb, 0, NULL);
	if (!bytes)
		return -1;
	*png = malloc(bytes);
	if (*png) {
		done = png_image_write_to_memory(&image, *png, &bytes, 0, picture->rgb, 0, NULL);
		png_image_free(&image);
		if (!done) {
			free(*png);
			*png = NULL;
			return -1;
		}
	}
	*size = (size_t)bytes;
	return *png ? 0 : -1;
}

/* -------------------------------------------------------------------------
 * The canvas state
 * ------------------------------------------------------------------------- */

/* A statement on the canvas state, the table of the wallpapers made sure of
 * first. NULL when the state cannot be reached. */
static sqlite3_stmt *statement(struct canvas_ui *ui, const char *sql)
{
	sqlite3_stmt *q = NULL;

	if (!ui->dock)
		return NULL;
	if (sqlite3_exec(ui->dock, WALLPAPER_SCHEMA, NULL, NULL, NULL) != SQLITE_OK)
		return NULL;
	if (sqlite3_prepare_v2(ui->dock, sql, -1, &q, NULL) != SQLITE_OK)
		return NULL;
	return q;
}

/* The canvas on show has no picture of its own in memory any more. */
static void local_clear(struct canvas_ui *ui)
{
	wallpaper_picture_clear(&ui->local_picture);
	wallpaper_picture_clear(&ui->thumbnail);
	ui->local_name[0] = '\0';
	ui->local_canvas = 0;
}

/* The small copy of the picture for the appearance panel. Without room for
 * it the panel shows the name alone. */
static void thumbnail_make(struct canvas_ui *ui)
{
	size_t bytes = 3 * (size_t)ui->local_picture.width * (size_t)ui->local_picture.height;

	wallpaper_picture_clear(&ui->thumbnail);
	ui->thumbnail.width = ui->local_picture.width;
	ui->thumbnail.height = ui->local_picture.height;
	ui->thumbnail.rgb = malloc(bytes);
	if (!ui->thumbnail.rgb)
		return;
	memcpy(ui->thumbnail.rgb, ui->local_picture.rgb, bytes);
	if (wallpaper_picture_shrink(&ui->thumbnail, WALLPAPER_THUMB_WIDTH, WALLPAPER_THUMB_HEIGHT) != 0)
		wallpaper_picture_clear(&ui->thumbnail);
}

/* The name as far as `keep` bytes, ending on a whole character; "…" when
 * something was left out. */
static void shorten(const char *name, char *out, size_t cap, size_t keep)
{
	size_t length = strlen(name);

	if (length <= keep) {
		snprintf(out, cap, "%s", name);
		return;
	}
	while (keep && ((unsigned char)name[keep] & 0xc0) == 0x80)
		--keep;
	snprintf(out, cap, "%.*s…", (int)keep, name);
}

/* Keeps the picture with the canvas on show, in place of what it had.
 * Returns 0, or -1 when the canvas state cannot be written. */
static int wallpaper_store(struct canvas_ui *ui, const char *name, const unsigned char *png, size_t size)
{
	sqlite3_stmt *q = statement(ui, "INSERT INTO canvas_wallpaper(canvas_id,name,image) VALUES(?1,?2,?3)"
				    " ON CONFLICT(canvas_id) DO UPDATE SET name=excluded.name,image=excluded.image");
	int done = 0;

	if (!q)
		return -1;
	sqlite3_bind_int64(q, 1, ui->current.id);
	sqlite3_bind_text(q, 2, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_blob64(q, 3, png, size, SQLITE_TRANSIENT);
	done = sqlite3_step(q) == SQLITE_DONE;
	sqlite3_finalize(q);
	return done ? 0 : -1;
}

int wallpaper_pick_choose(struct canvas_ui *ui, const char *path, char *reason, size_t cap)
{
	struct wallpaper_picture picture = { 0 };
	const char *slash = strrchr(path, '/');
	const char *base = slash ? slash + 1 : path;
	char shown[NAME_IN_NOTICE + 6];
	unsigned char *png;
	size_t size;
	int kept;

	if (wallpaper_pick_read(path, &picture, reason, cap) != 0)
		return -1;
	if (wallpaper_picture_shrink(&picture, WALLPAPER_PICK_WIDTH, WALLPAPER_PICK_HEIGHT) != 0 ||
	    wallpaper_pick_encode(&picture, &png, &size) != 0) {
		wallpaper_picture_clear(&picture);
		return wallpaper_pick_refuse(reason, cap, L_("内存不足，没能读入这张图片。"));
	}
	kept = wallpaper_store(ui, base, png, size) == 0;
	free(png);
	local_clear(ui);
	ui->local_picture = picture;
	snprintf(ui->local_name, sizeof(ui->local_name), "%s", base);
	ui->local_canvas = ui->current.id;
	thumbnail_make(ui);
	shorten(base, shown, sizeof(shown), NAME_IN_NOTICE);
	if (kept)
		snprintf(ui->app_notice, sizeof(ui->app_notice), L_("已把「%s」设为这张画布的壁纸。"), shown);
	else
		snprintf(ui->app_notice, sizeof(ui->app_notice), L_("已把「%s」设为壁纸，但没能写进画布状态，重启后会丢失。"), shown);
	puts(kept ? "Local wallpaper applied." : "Local wallpaper applied for this run only.");
	return 0;
}

int wallpaper_pick_restore(struct canvas_ui *ui, char *reason, size_t cap)
{
	sqlite3_stmt *q = statement(ui, "DELETE FROM canvas_wallpaper WHERE canvas_id=?1");
	int done = 0;

	if (q) {
		sqlite3_bind_int64(q, 1, ui->current.id);
		done = sqlite3_step(q) == SQLITE_DONE;
		sqlite3_finalize(q);
	}
	local_clear(ui);
	if (!done)
		return wallpaper_pick_refuse(reason, cap, L_("没能把这一改动写进画布状态：重启后本地壁纸还会出现。"));
	return 0;
}

void wallpaper_pick_load(struct canvas_ui *ui)
{
	sqlite3_stmt *q;
	struct wallpaper_picture picture = { 0 };
	const unsigned char *blob;
	const char *name;
	int bytes;

	/* Each canvas keeps the wallpaper of its own; one read for a canvas
	 * holds until the canvas is left. */
	if (ui->local_canvas && ui->local_canvas == ui->current.id)
		return;
	local_clear(ui);
	q = statement(ui, "SELECT name,image FROM canvas_wallpaper WHERE canvas_id=?1");
	if (!q)
		return;
	sqlite3_bind_int64(q, 1, ui->current.id);
	if (sqlite3_step(q) == SQLITE_ROW) {
		name = (const char *)sqlite3_column_text(q, 0);
		blob = sqlite3_column_blob(q, 1);
		bytes = sqlite3_column_bytes(q, 1);
		if (name && blob && bytes > 0 && !read_png(blob, (size_t)bytes, &picture, NULL, 0)) {
			ui->local_picture = picture;
			snprintf(ui->local_name, sizeof(ui->local_name), "%s", name);
			ui->local_canvas = ui->current.id;
			thumbnail_make(ui);
		}
	}
	sqlite3_finalize(q);
}

void wallpaper_pick_title(const struct canvas_ui *ui, enum canvas_wallpaper builtin, char *out, size_t cap)
{
	char name[NAME_SHOWN + 6];

	/* The picture stands in for the built-in wallpaper the canvas has; a
	 * built-in on preview is named as itself. */
	if (!ui->local_picture.rgb || builtin != ui->layout.wallpaper) {
		snprintf(out, cap, "%s", desktop_lang_display(canvas_wallpaper_title(builtin)));
		return;
	}
	shorten(ui->local_name, name, sizeof(name), NAME_SHOWN);
	snprintf(out, cap, L_("本地图片「%s」"), name);
}
