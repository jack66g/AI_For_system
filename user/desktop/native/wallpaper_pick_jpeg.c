/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "wallpaper_pick.h"
#include "wallpaper_pick_jpeg.h"
#include "desktop_lang.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Baseline JPEG (and extended sequential), the encoding of cameras and of
 * most photographs: Huffman-coded blocks of 8 by 8 samples, grey or YCbCr,
 * with restart markers. Progressive JPEG, arithmetic coding and lossless JPEG
 * are refused with a reason. Everything is read from memory and every length
 * is checked before it is used: a file is something the desktop is handed. */

struct huffman {
	int mincode[17], maxcode[17], valptr[17];	/* per code length, [1..16] */
	unsigned char values[256];
};

/* The entropy-coded data: bits one at a time, with the stuffed zero after a
 * 0xFF taken out and restart markers stepped over. */
struct stream {
	const unsigned char *data;
	size_t size, at;
	unsigned buffer;
	int bits, stopped;	/* stopped: the data ended, or a marker came */
};

struct component {
	int id, h, v, stride;	/* sampling factors; stride: samples per plane row */
	int step_x, step_y;	/* how many times finer the picture is than the plane */
	int limit_x, limit_y;	/* samples of the picture itself in a row and a column */
	const unsigned short *quant;
	const struct huffman *dc, *ac;
	unsigned char *plane;
	const unsigned char *near_row, *far_row;	/* the plane rows the current picture row is made of */
};

/* Where the k-th coefficient in the zigzag lies in the block. */
static const unsigned char zigzag[64] = {
	0,  1,  8, 16,  9,  2,  3, 10,
	17, 24, 32, 25, 18, 11,  4,  5,
	12, 19, 26, 33, 40, 48, 41, 34,
	27, 20, 13,  6,  7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36,
	29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46,
	53, 60, 61, 54, 47, 55, 62, 63,
};

static int take(struct stream *s)
{
	for (;;) {
		unsigned value, next;

		if (s->bits) {
			--s->bits;
			return (int)((s->buffer >> s->bits) & 1u);
		}
		if (s->stopped || s->at >= s->size) {
			s->stopped = 1;
			return 0;
		}
		value = s->data[s->at];
		if (value != 0xff) {
			++s->at;
		} else {
			next = s->at + 1 < s->size ? s->data[s->at + 1] : 0xd9;
			if (next == 0x00) {
				/* A 0xFF of the data is written as FF 00. */
				s->at += 2;
			} else if (next >= 0xd0 && next <= 0xd7) {
				/* A restart marker between two runs of blocks. */
				s->at += 2;
				continue;
			} else {
				/* Any other marker ends the scan. */
				s->stopped = 1;
				return 0;
			}
		}
		s->buffer = value;
		s->bits = 8;
	}
}

/* One Huffman table from its 16 counts and the values that follow them, in
 * the order of the codes. Returns 0, or -1 when the counts do not add up. */
static int huffman_build(struct huffman *h, const unsigned char *counts, int total)
{
	int code = 0, at = 0;

	memset(h, 0, sizeof(*h));
	if (total < 0 || total > 256)
		return -1;
	memcpy(h->values, counts + 16, (size_t)total);
	for (int length = 1; length <= 16; ++length) {
		int n = counts[length - 1];

		h->valptr[length] = at;
		h->mincode[length] = code;
		h->maxcode[length] = n ? code + n - 1 : -1;
		at += n;
		code = (code + n) << 1;
	}
	return at == total ? 0 : -1;
}

static int decode(struct stream *s, const struct huffman *h)
{
	int code;

	if (s->stopped)
		return 0;
	code = take(s);
	for (int length = 1; length <= 16; ++length) {
		if (code <= h->maxcode[length])
			return h->values[h->valptr[length] + code - h->mincode[length]];
		code = (code << 1) | take(s);
	}
	s->stopped = 1;
	return 0;
}

/* `size` bits as a difference, in the two's-complement way of JPEG. */
static int extend(struct stream *s, int size)
{
	int value = 0;

	for (int i = 0; i < size; ++i)
		value = (value << 1) | take(s);
	return size && value < (1 << (size - 1)) ? value - (1 << size) + 1 : value;
}

/* The DC predictor keeps to the 16 bits the JPEG specification gives it: the
 * sum is folded back into a signed 16-bit range, so a hostile stream cannot
 * grow it without end, and the product with the quantization value below
 * stays far inside int. */
static int dc_fold(int sum)
{
	unsigned short wrapped = (unsigned short)(unsigned int)sum;

	return wrapped < 0x8000u ? (int)wrapped : (int)wrapped - 0x10000;
}

/* One block of a component, dequantized, in the order of the block. */
static void block(struct stream *s, const struct component *c, int *predictor, int out[64])
{
	int category = decode(s, c->dc), k = 1;

	memset(out, 0, 64 * sizeof(out[0]));
	if (category > 15) {
		s->stopped = 1;
		return;
	}
	if (category)
		*predictor = dc_fold(*predictor + extend(s, category));
	out[0] = *predictor * c->quant[0];
	while (k < 64) {
		int symbol = decode(s, c->ac), run = symbol >> 4, size = symbol & 15;

		if (!size) {
			if (run != 15)
				break;	/* end of block */
			k += 16;	/* sixteen zeros and on */
			continue;
		}
		k += run;
		if (k > 63) {
			s->stopped = 1;
			break;
		}
		out[zigzag[k]] = extend(s, size) * c->quant[zigzag[k]];
		++k;
	}
}

/* The inverse cosine transform of one block, straight from its definition: a
 * table of cosines and two passes of eight sums each, then the level shift. */
static void transform(const int in[64], unsigned char *out, int stride)
{
	static float cosine[8][8];
	float middle[64];

	if (cosine[1][1] == 0.0f)
		for (int x = 0; x < 8; ++x)
			for (int u = 0; u < 8; ++u)
				cosine[x][u] = (u ? 1.0f : 0.7071067812f) * cosf((float)(2 * x + 1) * (float)u * 0.1963495408f);
	for (int v = 0; v < 8; ++v)
		for (int x = 0; x < 8; ++x) {
			float sum = 0.0f;

			for (int u = 0; u < 8; ++u)
				sum += (float)in[v * 8 + u] * cosine[x][u];
			middle[v * 8 + x] = sum;
		}
	for (int y = 0; y < 8; ++y)
		for (int x = 0; x < 8; ++x) {
			float sum = 0.0f;
			int value;

			for (int v = 0; v < 8; ++v)
				sum += middle[v * 8 + x] * cosine[y][v];
			value = (int)(sum * 0.25f + 128.5f);
			out[(size_t)y * (size_t)stride + (size_t)x] =
				(unsigned char)(value < 0 ? 0 : value > 255 ? 255 : value);
		}
}

int wallpaper_pick_read_jpeg(const unsigned char *data, size_t size, struct wallpaper_picture *out, char *reason, size_t cap)
{
	const char *broken = L_("这张 JPEG 图片读不出来：文件可能已经损坏，或者不是 JPEG 图片。");
	struct huffman dc[4], ac[4];
	unsigned short quant[4][64] = { { 0 } };
	int have_dc[4] = { 0 }, have_ac[4] = { 0 }, have_quant[4] = { 0 };
	struct component comps[3];
	struct stream stream = { data, size, 2, 0, 0, 0 };
	int predictors[3] = { 0, 0, 0 }, *columns[3] = { NULL, NULL, NULL }, *besides[3] = { NULL, NULL, NULL };
	int count = 0, width = 0, height = 0, hmax = 1, vmax = 1, interval = 0, mcus_x, mcus_y, direct;

	memset(comps, 0, sizeof(comps));
	out->rgb = NULL;
	out->width = out->height = 0;
	if (size < 4 || data[0] != 0xff || data[1] != 0xd8)
		return wallpaper_pick_refuse(reason, cap, "%s", broken);
	/* The segments up to the scan. */
	for (;;) {
		const unsigned char *body;
		int marker, length, span;

		while (stream.at < size && data[stream.at] != 0xff)
			++stream.at;
		while (stream.at < size && data[stream.at] == 0xff)
			++stream.at;
		if (stream.at >= size)
			return wallpaper_pick_refuse(reason, cap, "%s", broken);
		marker = data[stream.at++];
		/* Padding, a restart marker and a repeated SOI carry nothing. */
		if (!marker || (marker >= 0xd0 && marker <= 0xd8))
			continue;
		if (marker == 0xd9)
			return wallpaper_pick_refuse(reason, cap, "%s", broken);
		if (stream.at + 2 > size)
			return wallpaper_pick_refuse(reason, cap, "%s", broken);
		length = data[stream.at] << 8 | data[stream.at + 1];
		if (length < 2 || stream.at + (size_t)length > size)
			return wallpaper_pick_refuse(reason, cap, "%s", broken);
		body = data + stream.at + 2;
		span = length - 2;
		switch (marker) {
		case 0xdb:	/* quantization tables */
			for (int at = 0; at < span;) {
				int info = body[at++], id = info & 15;

				if ((info >> 4) || id > 3 || at + 64 > span)
					return wallpaper_pick_refuse(reason, cap, "%s", broken);
				/* The table comes in the zigzag order; it is kept in the order of the block. */
				for (int i = 0; i < 64; ++i)
					quant[id][zigzag[i]] = body[at + i];
				at += 64;
				have_quant[id] = 1;
			}
			break;
		case 0xc4:	/* Huffman tables */
			for (int at = 0; at < span;) {
				int info, kind, id, total = 0;

				if (at + 17 > span)
					return wallpaper_pick_refuse(reason, cap, "%s", broken);
				info = body[at++];
				kind = info >> 4;
				id = info & 15;
				if (kind > 1 || id > 3)
					return wallpaper_pick_refuse(reason, cap, "%s", broken);
				for (int i = 0; i < 16; ++i)
					total += body[at + i];
				if (total > 256 || at + 16 + total > span ||
				    huffman_build(kind ? &ac[id] : &dc[id], body + at, total))
					return wallpaper_pick_refuse(reason, cap, "%s", broken);
				at += 16 + total;
				if (kind)
					have_ac[id] = 1;
				else
					have_dc[id] = 1;
			}
			break;
		case 0xdd:	/* restart interval */
			if (span != 2)
				return wallpaper_pick_refuse(reason, cap, "%s", broken);
			interval = body[0] << 8 | body[1];
			break;
		case 0xc2:
			return wallpaper_pick_refuse(reason, cap,
						     L_("这张 JPEG 图片是渐进式的，暂时不支持；请用看图软件另存为普通 JPEG 或 PNG。"));
		case 0xc3: case 0xc5: case 0xc6: case 0xc7:
		case 0xc9: case 0xca: case 0xcb: case 0xce: case 0xcf:
			return wallpaper_pick_refuse(reason, cap,
						     L_("这张 JPEG 图片用了不支持的编码方式（无损或算术编码）；请另存为普通 JPEG 或 PNG。"));
		case 0xc0: case 0xc1:	/* the frame: baseline and extended sequential */
			if (count || span < 6 || body[0] != 8 || span != 6 + 3 * body[5])
				return wallpaper_pick_refuse(reason, cap, "%s", broken);
			height = body[1] << 8 | body[2];
			width = body[3] << 8 | body[4];
			count = body[5];
			if (count == 4)
				return wallpaper_pick_refuse(reason, cap,
							     L_("这张 JPEG 图片有四个颜色通道（CMYK），不支持；请另存为普通 JPEG 或 PNG。"));
			if (count < 1 || count > 3)
				return wallpaper_pick_refuse(reason, cap, "%s", broken);
			if (!width || !height)
				return wallpaper_pick_refuse(reason, cap, "%s", broken);
			if ((uint64_t)width * (uint64_t)height > WALLPAPER_PICK_PIXELS)
				return wallpaper_pick_refuse(reason, cap, L_("这张图片太大（超过 %lu 万像素），不能用作壁纸。"),
							      (unsigned long)(WALLPAPER_PICK_PIXELS / 10000));
			for (int i = 0; i < count; ++i) {
				int sampling = body[7 + 3 * i], q = body[8 + 3 * i];
				int id = body[6 + 3 * i];

				/* Two components with one id would leave the
				 * scan unable to tell them apart, and one of
				 * them without its tables. */
				for (int j = 0; j < i; ++j)
					if (comps[j].id == id)
						return wallpaper_pick_refuse(reason, cap, "%s", broken);
				comps[i].id = id;
				comps[i].h = sampling >> 4;
				comps[i].v = sampling & 15;
				if (comps[i].h < 1 || comps[i].h > 4 || comps[i].v < 1 || comps[i].v > 4 || q > 3)
					return wallpaper_pick_refuse(reason, cap, "%s", broken);
				if (!have_quant[q])
					return wallpaper_pick_refuse(reason, cap, "%s", broken);
				comps[i].quant = quant[q];
				if (comps[i].h > hmax)
					hmax = comps[i].h;
				if (comps[i].v > vmax)
					vmax = comps[i].v;
			}
			break;
		case 0xda: {	/* the scan */
			int selectors = body[0];

			if (!count || span != 1 + 2 * selectors + 3 || selectors != count)
				return wallpaper_pick_refuse(reason, cap, "%s", broken);
			for (int i = 0; i < selectors; ++i) {
				int which = body[1 + 2 * i], tables = body[2 + 2 * i], found = -1;

				/* One selector naming two entries would leave
				 * the second of them without its tables. */
				for (int j = 0; j < i; ++j)
					if (body[1 + 2 * j] == which)
						return wallpaper_pick_refuse(reason, cap, "%s", broken);
				for (int c = 0; c < count; ++c)
					if (comps[c].id == which)
						found = c;
				if (found < 0 || (tables >> 4) > 3 || (tables & 15) > 3 ||
				    !have_dc[tables >> 4] || !have_ac[tables & 15])
					return wallpaper_pick_refuse(reason, cap, "%s", broken);
				comps[found].dc = &dc[tables >> 4];
				comps[found].ac = &ac[tables & 15];
			}
			stream.at = (size_t)(body - data) + (size_t)span;
			goto scan;
		}
		default:	/* application data, comments and the like */
			break;
		}
		stream.at += (size_t)length;
	}
scan:
	/* Second line of defence before the first block: every component must
	 * carry both of its tables, or the scan would read through a null one. */
	for (int i = 0; i < count; ++i)
		if (!comps[i].dc || !comps[i].ac)
			return wallpaper_pick_refuse(reason, cap, "%s", broken);
	mcus_x = (width + 8 * hmax - 1) / (8 * hmax);
	mcus_y = (height + 8 * vmax - 1) / (8 * vmax);
	/* Every component has a plane of its own at its own resolution, padded
	 * to whole units. */
	for (int i = 0; i < count; ++i) {
		comps[i].stride = mcus_x * 8 * comps[i].h;
		comps[i].plane = calloc((size_t)comps[i].stride * (size_t)(mcus_y * 8 * comps[i].v), 1);
		if (!comps[i].plane)
			goto failed;
	}
	out->rgb = malloc(3 * (size_t)width * (size_t)height);
	if (!out->rgb)
		goto failed;
	for (int my = 0, mcu = 0; my < mcus_y; ++my)
		for (int mx = 0; mx < mcus_x; ++mx, ++mcu) {
			if (interval && mcu && mcu % interval == 0) {
				/* The padding bits before a restart marker are dropped. */
				stream.bits = 0;
				for (int i = 0; i < count; ++i)
					predictors[i] = 0;
			}
			for (int i = 0; i < count; ++i) {
				const struct component *c = &comps[i];

				for (int b = 0; b < c->h * c->v; ++b) {
					int values[64];

					block(&stream, c, &predictors[i], values);
					transform(values, c->plane +
						  ((size_t)(my * c->v + b / c->h) * 8) * (size_t)c->stride +
						  (size_t)(mx * c->h + b % c->h) * 8, c->stride);
				}
			}
		}
	if (stream.stopped) {
		/* A file that ends before its last block is not shown half decoded. */
		for (int i = 0; i < count; ++i)
			free(comps[i].plane);
		free(out->rgb);
		out->rgb = NULL;
		return wallpaper_pick_refuse(reason, cap, L_("这张 JPEG 图片不完整，读不出来：数据在中途就结束了。"));
	}
	/* The planes at full resolution, and YCbCr turned into RGB. Where a
	 * component is sampled at half the rate, a sample is blended with the one
	 * before or after it, three to one, as libjpeg does it; at any other rate
	 * a sample is repeated. */
	direct = count == 3 && comps[0].id == 'R' && comps[1].id == 'G' && comps[2].id == 'B';
	for (int i = 0; i < count; ++i) {
		struct component *c = &comps[i];

		c->step_x = hmax / c->h;
		c->step_y = vmax / c->v;
		/* Samples of the picture itself in a row and a column, padding left out. */
		c->limit_x = (width * c->h + hmax - 1) / hmax;
		c->limit_y = (height * c->v + vmax - 1) / vmax;
		columns[i] = malloc((size_t)width * sizeof(int));
		besides[i] = malloc((size_t)width * sizeof(int));
		if (!columns[i] || !besides[i])
			goto failed;
		for (int x = 0; x < width; ++x) {
			/* The first pixel of a pair leans to the sample before, the second to the one after. */
			int sample = x * c->h / hmax, other = sample + (x % 2 ? 1 : -1);

			columns[i][x] = sample;
			besides[i][x] = other < 0 ? 0 : other >= c->limit_x ? c->limit_x - 1 : other;
		}
	}
	for (int y = 0; y < height; ++y) {
		unsigned char *dst = out->rgb + 3 * (size_t)y * (size_t)width;
		int first, second, third, red, green, blue;

		for (int i = 0; i < count; ++i) {
			struct component *c = &comps[i];
			int row = y * c->v / vmax, other = y % 2 ? row + 1 : row - 1;

			c->near_row = c->plane + (size_t)row * (size_t)c->stride;
			if (other < 0)
				other = 0;
			if (other >= c->limit_y)
				other = c->limit_y - 1;
			c->far_row = c->plane + (size_t)other * (size_t)c->stride;
		}
		for (int x = 0; x < width; ++x, dst += 3) {
			int sample[3];

			for (int i = 0; i < count; ++i) {
				const struct component *c = &comps[i];

				sample[i] = c->near_row[columns[i][x]];
				if (c->step_x == 2)
					sample[i] = (3 * sample[i] + c->near_row[besides[i][x]] + 2) >> 2;
				if (c->step_y == 2) {
					int beside = c->far_row[columns[i][x]];

					if (c->step_x == 2)
						beside = (3 * beside + c->far_row[besides[i][x]] + 2) >> 2;
					sample[i] = (3 * sample[i] + beside + 2) >> 2;
				}
			}
			first = sample[0];
			if (count == 1) {
				dst[0] = dst[1] = dst[2] = (unsigned char)first;
				continue;
			}
			second = sample[1] - 128;
			third = sample[2] - 128;
			if (direct) {
				red = sample[0];
				green = sample[1];
				blue = sample[2];
			} else {
				red = first + (int)(1.402f * (float)third);
				green = first - (int)(0.344136f * (float)second) - (int)(0.714136f * (float)third);
				blue = first + (int)(1.772f * (float)second);
			}
			dst[0] = (unsigned char)(red < 0 ? 0 : red > 255 ? 255 : red);
			dst[1] = (unsigned char)(green < 0 ? 0 : green > 255 ? 255 : green);
			dst[2] = (unsigned char)(blue < 0 ? 0 : blue > 255 ? 255 : blue);
		}
	}
	for (int i = 0; i < count; ++i) {
		free(comps[i].plane);
		free(columns[i]);
		free(besides[i]);
	}
	out->width = width;
	out->height = height;
	return 0;
failed:
	for (int i = 0; i < count; ++i) {
		free(comps[i].plane);
		free(columns[i]);
		free(besides[i]);
	}
	free(out->rgb);
	out->rgb = NULL;
	return wallpaper_pick_refuse(reason, cap, L_("内存不足，没能读入这张图片。"));
}
