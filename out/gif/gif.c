#include "out_internal.h"
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define LZW_MAX_BITS 12
#define LZW_TABLE_SIZE 8192u
#define LZW_CLEAR_CODE 256u
#define LZW_EOI_CODE 257u
#define LZW_FIRST_CODE 258u

typedef struct {
	FILE *fp;
	unsigned char sub_block[255];
	size_t sub_len;
	uint32_t bit_buf;
	int bit_count;
	bool error;
} LzwWriter;

static int
gif_clamp_int(int value, int lo, int hi)
{
	if (value < lo)
		return lo;
	if (value > hi)
		return hi;
	return value;
}

typedef struct {
	unsigned char low[3];
	unsigned char high[3];
	uint64_t count;
} GifColorBox;

static size_t
gif_bin_index(unsigned char r, unsigned char g, unsigned char b)
{
	return ((size_t)(r >> 3) << 10) | ((size_t)(g >> 3) << 5) |
	       (size_t)(b >> 3);
}

static bool
measure_color_box(const AsterOutput *rt, GifColorBox *box)
{
	unsigned char low[3] = {31u, 31u, 31u};
	unsigned char high[3] = {0u, 0u, 0u};
	uint64_t count = 0u;

	for (unsigned r = box->low[0]; r <= box->high[0]; ++r) {
		for (unsigned g = box->low[1]; g <= box->high[1]; ++g) {
			for (unsigned b = box->low[2]; b <= box->high[2]; ++b) {
				uint32_t bin_count =
					rt->gif_histogram[(r << 10) | (g << 5) |
							  b];
				if (bin_count == 0u)
					continue;
				if (r < low[0])
					low[0] = (unsigned char)r;
				if (g < low[1])
					low[1] = (unsigned char)g;
				if (b < low[2])
					low[2] = (unsigned char)b;
				if (r > high[0])
					high[0] = (unsigned char)r;
				if (g > high[1])
					high[1] = (unsigned char)g;
				if (b > high[2])
					high[2] = (unsigned char)b;
				count += bin_count;
			}
		}
	}

	if (count == 0u)
		return false;
	memcpy(box->low, low, sizeof(low));
	memcpy(box->high, high, sizeof(high));
	box->count = count;
	return true;
}

static bool
split_color_box(const AsterOutput *rt,
		const GifColorBox *box,
		GifColorBox *left,
		GifColorBox *right)
{
	uint64_t channel_counts[32] = {0u};
	uint64_t target = (box->count + 1u) / 2u;
	uint64_t cumulative = 0u;
	unsigned axis = 0u;
	unsigned max_range = 0u;
	unsigned split = 0u;

	for (unsigned candidate_axis = 0u; candidate_axis < 3u;
	     ++candidate_axis) {
		unsigned range = (unsigned)box->high[candidate_axis] -
				 (unsigned)box->low[candidate_axis];
		if (range > max_range) {
			max_range = range;
			axis = candidate_axis;
		}
	}
	if (max_range == 0u)
		return false;
	split = box->high[axis];

	for (unsigned r = box->low[0]; r <= box->high[0]; ++r) {
		for (unsigned g = box->low[1]; g <= box->high[1]; ++g) {
			for (unsigned b = box->low[2]; b <= box->high[2]; ++b) {
				unsigned coordinate =
					axis == 0u ? r : (axis == 1u ? g : b);
				channel_counts[coordinate] +=
					rt->gif_histogram[(r << 10) | (g << 5) | b];
			}
		}
	}

	for (unsigned candidate = box->low[axis]; candidate < box->high[axis];
	     ++candidate) {
		cumulative += channel_counts[candidate];
		if (cumulative >= target) {
			split = candidate;
			break;
		}
	}
	if (split >= box->high[axis]) {
		for (unsigned candidate = box->low[axis];
		     candidate < box->high[axis];
		     ++candidate) {
			if (channel_counts[candidate] != 0u) {
				split = candidate;
				break;
			}
		}
	}
	if (split >= box->high[axis] || channel_counts[split] == 0u)
		return false;

	*left = *box;
	*right = *box;
	left->high[axis] = (unsigned char)split;
	right->low[axis] = (unsigned char)(split + 1u);
	return measure_color_box(rt, left) && measure_color_box(rt, right);
}

static unsigned char
color_bin_center(unsigned char component)
{
	return (unsigned char)((unsigned)component * 8u + 4u);
}

static void
build_color_histogram(AsterOutput *output, size_t pixel_count)
{
	memset(output->gif_histogram,
	       0,
	       ASTER_GIF_HISTOGRAM_SIZE * sizeof(*output->gif_histogram));

	for (size_t i = 0u; i < pixel_count; ++i) {
		const unsigned char *rgb = output->rgb_buffer + i * 3u;
		++output->gif_histogram[gif_bin_index(rgb[0], rgb[1], rgb[2])];
	}
}

static size_t
split_color_boxes(const AsterOutput *output, GifColorBox boxes[256])
{
	size_t box_count = 1u;

	boxes[0].low[0] = boxes[0].low[1] = boxes[0].low[2] = 0u;
	boxes[0].high[0] = boxes[0].high[1] = boxes[0].high[2] = 31u;
	(void)measure_color_box(output, &boxes[0]);

	while (box_count < 256u) {
		size_t selected = SIZE_MAX;
		uint64_t best_score = 0u;

		for (size_t i = 0u; i < box_count; ++i) {
			unsigned range_r =
				(unsigned)boxes[i].high[0] - boxes[i].low[0];
			unsigned range_g =
				(unsigned)boxes[i].high[1] - boxes[i].low[1];
			unsigned range_b =
				(unsigned)boxes[i].high[2] - boxes[i].low[2];
			unsigned range = range_r > range_g ? range_r : range_g;
			uint64_t score;

			if (range_b > range)
				range = range_b;
			if (range == 0u)
				continue;

			score = boxes[i].count * range;
			if (score > best_score) {
				best_score = score;
				selected = i;
			}
		}

		if (selected == SIZE_MAX)
			break;
		{
			GifColorBox left;
			GifColorBox right;

			if (!split_color_box(
				    output, &boxes[selected], &left, &right))
				break;
			boxes[selected] = left;
			boxes[box_count++] = right;
		}
	}

	return box_count;
}

static void
write_palette_colors(const AsterOutput *output,
		     const GifColorBox boxes[256],
		     size_t palette_count,
		     unsigned char palette[256][3])
{
	for (size_t i = 0u; i < palette_count; ++i) {
		uint64_t sums[3] = {0u, 0u, 0u};
		uint64_t count = boxes[i].count;

		for (unsigned r = boxes[i].low[0]; r <= boxes[i].high[0]; ++r) {
			for (unsigned g = boxes[i].low[1];
			     g <= boxes[i].high[1];
			     ++g) {
				for (unsigned b = boxes[i].low[2];
				     b <= boxes[i].high[2];
				     ++b) {
					uint32_t bin_count =
						output->gif_histogram[(r << 10) |
								      (g << 5) | b];
					sums[0] += (uint64_t)color_bin_center(
						   (unsigned char)r) * bin_count;
					sums[1] += (uint64_t)color_bin_center(
						   (unsigned char)g) * bin_count;
					sums[2] += (uint64_t)color_bin_center(
						   (unsigned char)b) * bin_count;
				}
			}
		}

		palette[i][0] = (unsigned char)((sums[0] + count / 2u) / count);
		palette[i][1] = (unsigned char)((sums[1] + count / 2u) / count);
		palette[i][2] = (unsigned char)((sums[2] + count / 2u) / count);
	}

	for (size_t i = palette_count; i < 256u; ++i)
		memcpy(palette[i], palette[palette_count - 1u], 3u);
}

static void
mark_nearby_color_bins(const AsterOutput *output,
		       unsigned char mapped_bins[ASTER_GIF_HISTOGRAM_SIZE / 8u])
{
	for (size_t i = 0u; i < ASTER_GIF_HISTOGRAM_SIZE; ++i) {
		unsigned r;
		unsigned g;
		unsigned b;
		unsigned r0;
		unsigned r1;
		unsigned g0;
		unsigned g1;
		unsigned b0;
		unsigned b1;

		if (output->gif_histogram[i] == 0u)
			continue;
		r = (unsigned)(i >> 10);
		g = (unsigned)((i >> 5) & 31u);
		b = (unsigned)(i & 31u);
		r0 = r > 0u ? r - 1u : 0u;
		r1 = r < 31u ? r + 1u : 31u;
		g0 = g > 0u ? g - 1u : 0u;
		g1 = g < 31u ? g + 1u : 31u;
		b0 = b > 0u ? b - 1u : 0u;
		b1 = b < 31u ? b + 1u : 31u;

		for (unsigned rr = r0; rr <= r1; ++rr) {
			for (unsigned gg = g0; gg <= g1; ++gg) {
				for (unsigned bb = b0; bb <= b1; ++bb) {
					size_t bin = ((size_t)rr << 10) |
						     ((size_t)gg << 5) |
						     (size_t)bb;
					mapped_bins[bin >> 3] |=
						(unsigned char)(1u
								<< (bin & 7u));
				}
			}
		}
	}
}

static void
map_color_bins_to_palette(
	AsterOutput *output,
	size_t palette_count,
	const unsigned char mapped_bins[ASTER_GIF_HISTOGRAM_SIZE / 8u])
{
	for (size_t i = 0u; i < ASTER_GIF_HISTOGRAM_SIZE; ++i) {
		unsigned char r = color_bin_center((unsigned char)(i >> 10));
		unsigned char g =
			color_bin_center((unsigned char)((i >> 5) & 31u));
		unsigned char b = color_bin_center((unsigned char)(i & 31u));
		unsigned best_distance = UINT_MAX;
		size_t best = 0u;

		if ((mapped_bins[i >> 3] & (unsigned char)(1u << (i & 7u))) ==
		    0u)
			continue;
		for (size_t color = 0u; color < palette_count; ++color) {
			int dr = (int)r - output->gif_palette[color][0];
			int dg = (int)g - output->gif_palette[color][1];
			int db = (int)b - output->gif_palette[color][2];
			unsigned distance =
				(unsigned)(dr * dr + dg * dg + db * db);

			if (distance < best_distance) {
				best_distance = distance;
				best = color;
			}
		}
		output->gif_lookup[i] = (unsigned char)best;
	}
}

static void
build_frame_palette(AsterOutput *output, size_t width, size_t height)
{
	GifColorBox boxes[256];
	unsigned char mapped_bins[ASTER_GIF_HISTOGRAM_SIZE / 8u] = {0};
	size_t pixel_count = width * height;
	size_t palette_count;

	build_color_histogram(output, pixel_count);
	palette_count = split_color_boxes(output, boxes);
	write_palette_colors(output, boxes, palette_count, output->gif_palette);
	mark_nearby_color_bins(output, mapped_bins);
	map_color_bins_to_palette(output, palette_count, mapped_bins);
}

static void
lzw_flush_subblock(LzwWriter *w)
{
	if (w->sub_len == 0u)
		return;
	if (fputc((int)w->sub_len, w->fp) == EOF ||
	    fwrite(w->sub_block, 1u, w->sub_len, w->fp) != w->sub_len) {
		w->error = true;
	}
	w->sub_len = 0u;
}

static void
lzw_emit_code(LzwWriter *w, uint16_t code, int code_bits)
{
	if (w->error)
		return;
	w->bit_buf |= ((uint32_t)code) << w->bit_count;
	w->bit_count += code_bits;
	while (!w->error && w->bit_count >= 8) {
		w->sub_block[w->sub_len++] =
			(unsigned char)(w->bit_buf & 0xFFu);
		if (w->sub_len == 255u)
			lzw_flush_subblock(w);
		w->bit_buf >>= 8;
		w->bit_count -= 8;
	}
}

static void
lzw_finish(LzwWriter *w)
{
	if (w->error)
		return;
	if (w->bit_count > 0) {
		w->sub_block[w->sub_len++] =
			(unsigned char)(w->bit_buf & 0xFFu);
		w->bit_count = 0;
		w->bit_buf = 0u;
	}
	lzw_flush_subblock(w);
	if (!w->error && fputc(0, w->fp) == EOF)
		w->error = true;
}

static inline unsigned char
quantize_gif_pixel(const AsterOutput *rt, const unsigned char *rgb, int d)
{
	int r = gif_clamp_int((int)rgb[0] + d, 0, 255);
	int g = gif_clamp_int((int)rgb[1] + d, 0, 255);
	int b = gif_clamp_int((int)rgb[2] + d, 0, 255);

	return rt->gif_lookup[gif_bin_index((unsigned char)r,
					    (unsigned char)g,
					    (unsigned char)b)];
}

static bool
write_gif_header(FILE *fp, uint16_t width, uint16_t height)
{
	unsigned char header[32] = {'G',
				    'I',
				    'F',
				    '8',
				    '9',
				    'a',
				    (unsigned char)(width & 0xFFu),
				    (unsigned char)(width >> 8),
				    (unsigned char)(height & 0xFFu),
				    (unsigned char)(height >> 8),
				    0x70u,
				    0x00u,
				    0x00u,
				    0x21u,
				    0xFFu,
				    0x0Bu,
				    'N',
				    'E',
				    'T',
				    'S',
				    'C',
				    'A',
				    'P',
				    'E',
				    '2',
				    '.',
				    '0',
				    0x03u,
				    0x01u,
				    0x00u,
				    0x00u,
				    0x00u};
	return fwrite(header, 1u, sizeof(header), fp) == sizeof(header);
}

AsterResult
aster_gif_write_frame(AsterOutput *rt, size_t width, size_t height)
{
	uint16_t w16;
	uint16_t h16;
	uint16_t delay;
	static const int bayer4[4][4] = {
		{-8, 0, -6, 2}, {4, -4, 6, -2}, {-5, 3, -7, 1}, {7, -1, 5, -3}};
	const unsigned char *src = rt->rgb_buffer;
	LzwWriter writer;
	int code_bits;
	AsterResult result;
	uint16_t next_code;
	uint16_t prefix;

	if (width > 65535u || height > 65535u)
		return ASTER_ERROR_LIMIT;
	w16 = (uint16_t)width;
	h16 = (uint16_t)height;
	build_frame_palette(rt, width, height);

	if (!rt->gif_started) {
		const char *target = (rt->path != NULL && rt->path[0] != '\0')
					     ? rt->path
					     : "build/output/animation.gif";
		result = aster_output_ensure_directory(target);
		if (result != ASTER_OK)
			return result;
		rt->gif_fp = fopen(target, "wb");
		if (rt->gif_fp == NULL)
			return ASTER_ERROR_IO;
		if (!write_gif_header(rt->gif_fp, w16, h16))
			return ASTER_ERROR_IO;
		rt->gif_started = true;
	}

	delay = (uint16_t)(rt->fps > 0 ? (100 + rt->fps / 2) / rt->fps : 4);
	if (delay < 1u)
		delay = 1u;

	{
		unsigned char frame_hdr[18] = {0x21u,
					       0xF9u,
					       0x04u,
					       0x00u,
					       (unsigned char)(delay & 0xFFu),
					       (unsigned char)(delay >> 8),
					       0x00u,
					       0x00u,
					       0x2Cu,
					       0x00u,
					       0x00u,
					       0x00u,
					       0x00u,
					       (unsigned char)(w16 & 0xFFu),
					       (unsigned char)(w16 >> 8),
					       (unsigned char)(h16 & 0xFFu),
					       (unsigned char)(h16 >> 8),
					       0x87u};
		if (fwrite(frame_hdr, 1u, sizeof(frame_hdr), rt->gif_fp) !=
		    sizeof(frame_hdr))
			return ASTER_ERROR_IO;
		if (fwrite(rt->gif_palette, 1u, 256u * 3u, rt->gif_fp) !=
		    256u * 3u)
			return ASTER_ERROR_IO;
		if (fputc(0x08, rt->gif_fp) == EOF)
			return ASTER_ERROR_IO;
	}

	memset(&writer, 0, sizeof(writer));
	writer.fp = rt->gif_fp;
	memset(rt->lzw_keys, 0xFF, sizeof(rt->lzw_keys));
	code_bits = 9;
	next_code = LZW_FIRST_CODE;

	lzw_emit_code(&writer, LZW_CLEAR_CODE, code_bits);
	prefix = quantize_gif_pixel(rt, src, bayer4[0][0] / 4);
	src += 3u;

	for (size_t y = 0u; y < height; ++y) {
		const int *brow = bayer4[y & 3u];
		size_t first_x = y == 0u ? 1u : 0u;

		for (size_t x = first_x; x < width; ++x) {
			uint8_t k = quantize_gif_pixel(
				rt, src, brow[x & 3u] / 4);
			uint32_t key = ((uint32_t)prefix << 8) | (uint32_t)k;
			uint32_t slot =
				(key * 2654435761u) & (LZW_TABLE_SIZE - 1u);
			bool found = false;
			src += 3u;

			while (rt->lzw_keys[slot] != 0xFFFFFFFFu) {
				if (rt->lzw_keys[slot] == key) {
					prefix = rt->lzw_codes[slot];
					found = true;
					break;
				}
				slot = (slot + 1u) & (LZW_TABLE_SIZE - 1u);
			}

			if (!found) {
				lzw_emit_code(&writer, prefix, code_bits);
				if (next_code < 4096u) {
					rt->lzw_keys[slot] = key;
					rt->lzw_codes[slot] = next_code;
					if (next_code == (uint16_t)(1u << code_bits) &&
					    code_bits < LZW_MAX_BITS) {
						++code_bits;
					}
					++next_code;
				} else {
					lzw_emit_code(
						&writer, LZW_CLEAR_CODE, code_bits);
					memset(rt->lzw_keys,
					       0xFF,
					       sizeof(rt->lzw_keys));
					code_bits = 9;
					next_code = LZW_FIRST_CODE;
				}
				prefix = k;
			}
		}
	}

	lzw_emit_code(&writer, prefix, code_bits);
	lzw_emit_code(&writer, LZW_EOI_CODE, code_bits);
	lzw_finish(&writer);
	return writer.error ? ASTER_ERROR_IO : ASTER_OK;
}
