#ifndef ASTER_RENDER_RASTER_INTERNAL_H
#define ASTER_RENDER_RASTER_INTERNAL_H

#include "context/context_internal.h"
#include "math/color_internal.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void raster_pixel(AsterSurfaceState *state, int x, int y, AsterColor color);
void raster_line(AsterSurfaceState *state,
		 int x0,
		 int y0,
		 int x1,
		 int y1,
		 AsterColor color,
		 int width);
void raster_line_aa(AsterSurfaceState *state,
		    double ax,
		    double ay,
		    double bx,
		    double by,
		    AsterColor color);
void raster_rect(AsterSurfaceState *state,
		 int x0,
		 int y0,
		 int x1,
		 int y1,
		 AsterColor color,
		 bool fill,
		 int line_width);
void raster_circle(AsterSurfaceState *state,
		   double cx,
		   double cy,
		   double radius,
		   AsterColor color);
void raster_radial(AsterSurfaceState *state, const AsterRadialStyle *style);
void raster_ellipse(AsterSurfaceState *state,
		    double cx,
		    double cy,
		    double ax,
		    double ay,
		    AsterColor color,
		    bool fill,
		    int line_width);
void raster_triangle(AsterSurfaceState *state,
		     AsterVec2 p0,
		     AsterVec2 p1,
		     AsterVec2 p2,
		     AsterColor color);
void raster_polygon(AsterSurfaceState *state,
		    const AsterVec2 *pts,
		    int count,
		    AsterColor color,
		    bool fill,
		    int line_width);
void raster_glow(AsterSurfaceState *state,
		 double sx,
		 double sy,
		 double radius,
		 AsterColor light);

typedef struct {
	float r, g, b, a, q;
} PremulColor;

static inline PremulColor
premul_make(AsterColor color)
{
	PremulColor pc;
	pc.a = (float)color.a * (1.0f / 255.0f);
	pc.q = 1.0f - pc.a;
	{
		AsterLinearRgb linear = color_srgb8_to_linear(color);
		pc.r = linear.r * pc.a;
		pc.g = linear.g * pc.a;
		pc.b = linear.b * pc.a;
	}
	return pc;
}

static inline float *
surface_row(AsterSurfaceState *state, int y)
{
	return (float *)state->pixels +
	       (size_t)y * state->width * ASTER_RENDER_SCALE * 3u;
}

static inline void
blend_span(float *restrict row, int width, int x0, int x1, PremulColor pc)
{
	int count;
	float *pixel;

	if (row == NULL || width <= 0 || pc.a <= 0.0f)
		return;
	if (x0 < 0)
		x0 = 0;
	if (x1 >= width)
		x1 = width - 1;
	if (x0 > x1)
		return;

	count = x1 - x0 + 1;
	pixel = row + (size_t)x0 * 3u;
	if (pc.q <= 0.0f) {
		for (; count > 0; --count, pixel += 3) {
			pixel[0] = pc.r;
			pixel[1] = pc.g;
			pixel[2] = pc.b;
		}
		return;
	}

	for (; count > 0; --count, pixel += 3) {
		pixel[0] = pc.r + pixel[0] * pc.q;
		pixel[1] = pc.g + pixel[1] * pc.q;
		pixel[2] = pc.b + pixel[2] * pc.q;
	}
}

static inline void
blend_pixel_aa(
	float *restrict row, int width, int x, PremulColor pc, float coverage)
{
	float alpha;
	float inverse_alpha;
	float *pixel;

	if (row == NULL || x < 0 || x >= width || width <= 0 ||
	    !isfinite(coverage) || coverage <= 0.0f)
		return;

	coverage = fminf(coverage, 1.0f);
	alpha = pc.a * coverage;
	if (alpha <= 0.0f)
		return;
	inverse_alpha = 1.0f - alpha;
	pixel = row + (size_t)x * 3u;
	pixel[0] = pc.r * coverage + pixel[0] * inverse_alpha;
	pixel[1] = pc.g * coverage + pixel[1] * inverse_alpha;
	pixel[2] = pc.b * coverage + pixel[2] * inverse_alpha;
}

static inline bool
clip_box(const AsterSurfaceState *state, int *x0, int *x1, int *y0, int *y1)
{
	int w = (int)(state->width * ASTER_RENDER_SCALE);
	int h = (int)(state->height * ASTER_RENDER_SCALE);
	if (w <= 0 || h <= 0 || *x1 < 0 || *x0 >= w || *y1 < 0 || *y0 >= h)
		return false;
	*x0 = surface_clamp_int(*x0, 0, w - 1);
	*x1 = surface_clamp_int(*x1, 0, w - 1);
	*y0 = surface_clamp_int(*y0, 0, h - 1);
	*y1 = surface_clamp_int(*y1, 0, h - 1);
	return *x0 <= *x1 && *y0 <= *y1;
}

static inline bool
surface_clip_bounds(const AsterSurfaceState *state,
		    double left,
		    double top,
		    double right,
		    double bottom,
		    int *x0,
		    int *x1,
		    int *y0,
		    int *y1)
{
	int width = (int)(state->width * ASTER_RENDER_SCALE);
	int height = (int)(state->height * ASTER_RENDER_SCALE);

	if (width <= 0 || height <= 0 || right < 0.0 || bottom < 0.0 ||
	    left >= (double)width || top >= (double)height)
		return false;
	*x0 = (int)floor(fmax(0.0, left));
	*x1 = (int)ceil(fmin((double)(width - 1), right));
	*y0 = (int)floor(fmax(0.0, top));
	*y1 = (int)ceil(fmin((double)(height - 1), bottom));
	return *x0 <= *x1 && *y0 <= *y1;
}

#endif
