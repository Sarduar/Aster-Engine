#include "../../tools/bench_profile.h"
#include "context/context_internal.h"
#include "math/color_internal.h"
#include <math.h>
#include <stddef.h>

static void
init_bilinear_table(int *index0,
		    int *index1,
		    float *weight,
		    size_t count,
		    size_t table_size)
{
	for (size_t i = 0u; i < count; ++i) {
		double pos = ((double)i + 0.5) / (double)ASTER_BLOOM_SCALE -
			     0.5;
		int i0 = (int)floor(pos);
		double frac = pos - (double)i0;

		if (i0 < 0) {
			i0 = 0;
			frac = 0.0;
		}
		if ((size_t)i0 >= table_size - 1u) {
			index0[i] = index1[i] = (int)(table_size - 1u);
			weight[i] = 0.0f;
		} else {
			index0[i] = i0;
			index1[i] = i0 + 1;
			weight[i] = (float)frac;
		}
	}
}

static void
extract_bloom_brights(const AsterSurfaceState *restrict surf,
		      AsterImageState *restrict out)
{
	size_t surf_w = surf->width * ASTER_RENDER_SCALE;
	size_t surf_h = surf->height * ASTER_RENDER_SCALE;
	size_t bw = out->bloom_width;
	size_t bh = out->bloom_height;
	size_t step = ASTER_RENDER_SCALE * ASTER_BLOOM_SCALE;

	for (size_t by = 0u; by < bh; ++by) {
		size_t sy0 = by * step;
		size_t sy1 = sy0 + step < surf_h ? sy0 + step : surf_h;
		for (size_t bx = 0u; bx < bw; ++bx) {
			size_t sx0 = bx * step;
			size_t sx1 = sx0 + step < surf_w ? sx0 + step : surf_w;
			float sum_r = 0.0f;
			float sum_g = 0.0f;
			float sum_b = 0.0f;

			for (size_t sy = sy0; sy < sy1; ++sy) {
				const float *row = (const float *)surf->pixels +
						   sy * surf_w * 3u;
				for (size_t sx = sx0; sx < sx1; ++sx) {
					const float *p = row + sx * 3u;
					sum_r += isfinite(p[0]) && p[0] > 0.0f
							 ? p[0]
							 : 0.0f;
					sum_g += isfinite(p[1]) && p[1] > 0.0f
							 ? p[1]
							 : 0.0f;
					sum_b += isfinite(p[2]) && p[2] > 0.0f
							 ? p[2]
							 : 0.0f;
				}
			}

			/* Every bloom cell covers at least one source pixel. */
			float inv = 1.0f / (float)((sy1 - sy0) * (sx1 - sx0));
			float r = sum_r * inv;
			float g = sum_g * inv;
			float b = sum_b * inv;
			/* Bloom extraction and blur stay scene-linear
			 * for energy correctness. */
			float lum =
				0.2627f * r + 0.6780f * g + 0.0593f * b;
			const float threshold = 0.65f;
			const float knee = 0.35f;
			float weight = 0.0f;

			if (lum > threshold - knee) {
				if (lum >= threshold + knee) {
					weight = 1.0f;
				} else {
					float t = (lum - (threshold - knee)) / (2.0f * knee);
					weight = t * t;
				}
			}
			out->bloom_a[by * bw + bx][0] = r * weight;
			out->bloom_a[by * bw + bx][1] = g * weight;
			out->bloom_a[by * bw + bx][2] = b * weight;
		}
	}
}

/* Apply one axis of the separable bloom blur. */
static void
blur_bloom_pass(float (*restrict src)[3],
		float (*restrict dst)[3],
		size_t width,
		size_t height,
		bool horizontal)
{
	static const float weights[7] = {0.19821469f,
					 0.17604791f,
					 0.12294467f,
					 0.06663773f,
					 0.02698109f,
					 0.00728594f,
					 0.00099501f};

	size_t limit = horizontal ? width : height;
	size_t stride = horizontal ? 1u : width;

	for (size_t y = 0u; y < height; ++y) {
		for (size_t x = 0u; x < width; ++x) {
			size_t index = y * width + x;
			size_t coordinate = horizontal ? x : y;

			for (size_t channel = 0u; channel < 3u; ++channel) {
				float value = src[index][channel] * weights[0];

				for (size_t offset = 1u; offset <= 6u; ++offset) {
					size_t before = coordinate >= offset
							       ? coordinate - offset
							       : 0u;
					size_t after = offset < limit - coordinate
							      ? coordinate + offset
							      : limit - 1u;
					size_t first = index - (coordinate - before) * stride;
					size_t last = index + (after - coordinate) * stride;

					value += (src[first][channel] + src[last][channel]) *
						 weights[offset];
				}
				dst[index][channel] = value;
			}
		}
	}
}

void
image_process_resolve(const struct AsterSurfaceState *restrict surf,
		      AsterImageState *restrict out)
{
	AsterImageRuntime *restrict rt = (AsterImageRuntime *)out->block;
	size_t width = surf->width;
	size_t height = surf->height;
	size_t surf_w = width * ASTER_RENDER_SCALE;
	size_t bw = out->bloom_width;
	const float *restrict bloom = out->bloom_a[0];
	unsigned char *restrict dst = rt->rgb_buffer;

	ASTER_BENCH_START(extract_start);
	extract_bloom_brights(surf, out);
	ASTER_BENCH_ADD(bloom_extract, extract_start);
	ASTER_BENCH_START(blur_start);
	blur_bloom_pass(out->bloom_a, out->bloom_b, bw, out->bloom_height, true);
	blur_bloom_pass(out->bloom_b, out->bloom_a, bw, out->bloom_height, false);
	ASTER_BENCH_ADD(bloom_blur, blur_start);
	ASTER_BENCH_COUNT(bloom_calls);

	ASTER_BENCH_START(resolve_pixels_start);
	for (size_t y = 0u; y < height; ++y) {
		const float *restrict row0 =
			(const float *)surf->pixels + (y * 2u) * surf_w * 3u;
		const float *restrict row1 = row0 + surf_w * 3u;
		const float *restrict brow0 =
			bloom + (size_t)rt->by0[y] * bw * 3u;
		const float *restrict brow1 =
			bloom + (size_t)rt->by1[y] * bw * 3u;
		float wy = rt->bwy[y];
		float iwy = 1.0f - wy;

		for (size_t x = 0u; x < width; ++x) {
			size_t sx = x * 2u;
			const float *p00 = row0 + sx * 3u;
			const float *p10 = p00 + 3u;
			const float *p01 = row1 + sx * 3u;
			const float *p11 = p01 + 3u;

			int bx0 = rt->bx0[x];
			int bx1 = rt->bx1[x];
			float wx = rt->bwx[x];
			float iwx = 1.0f - wx;

			float w00 = iwx * iwy;
			float w10 = wx * iwy;
			float w01 = iwx * wy;
			float w11 = wx * wy;

			const float *b00 = brow0 + (size_t)bx0 * 3u;
			const float *b10 = brow0 + (size_t)bx1 * 3u;
			const float *b01 = brow1 + (size_t)bx0 * 3u;
			const float *b11 = brow1 + (size_t)bx1 * 3u;

			float rgb[3];
			for (size_t channel = 0u; channel < 3u; ++channel) {
				float bloom_value = b00[channel] * w00 +
						    b10[channel] * w10 +
						    b01[channel] * w01 +
						    b11[channel] * w11;
				rgb[channel] =
					(p00[channel] + p10[channel] + p01[channel] +
					 p11[channel]) * 0.25f + bloom_value * 0.55f;
			}

			{
				AsterLinearRgb scene = {rgb[0], rgb[1], rgb[2], 1.0f};
				AsterColor encoded;
				if (color_linear_to_srgb8(scene, &encoded) !=
				    ASTER_OK) {
					encoded =
						(AsterColor){0u, 0u, 0u, 255u};
				}
				dst[0] = encoded.r;
				dst[1] = encoded.g;
				dst[2] = encoded.b;
				dst += 3;
			}
		}
	}
	ASTER_BENCH_ADD(bloom_resolve, resolve_pixels_start);
}

void
image_process_init(AsterImageRuntime *runtime,
		   size_t width,
		   size_t height,
		   size_t bloom_width,
		   size_t bloom_height)
{
	init_bilinear_table(runtime->bx0, runtime->bx1, runtime->bwx,
			     width, bloom_width);
	init_bilinear_table(runtime->by0, runtime->by1, runtime->bwy,
			     height, bloom_height);
}
