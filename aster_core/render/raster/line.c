#include "render/raster/internal.h"
#include "render/render_internal.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>

static bool
line_clip_test(double p, double q, double *t0, double *t1)
{
	double ratio;

	if (p == 0.0)
		return q >= 0.0;
	ratio = q / p;
	if (!isfinite(ratio))
		return false;
	if (p < 0.0) {
		if (ratio > *t1)
			return false;
		*t0 = fmax(*t0, ratio);
	} else {
		if (ratio < *t0)
			return false;
		*t1 = fmin(*t1, ratio);
	}
	return true;
}

static bool
line_clip_segment(double *ax,
		  double *ay,
		  double *bx,
		  double *by,
		  double min_x,
		  double min_y,
		  double max_x,
		  double max_y)
{
	double dx = *bx - *ax;
	double dy = *by - *ay;
	double t0 = 0.0;
	double t1 = 1.0;
	double start_x;
	double start_y;

	if (!isfinite(dx) || !isfinite(dy) ||
	    !line_clip_test(-dx, *ax - min_x, &t0, &t1) ||
	    !line_clip_test(dx, max_x - *ax, &t0, &t1) ||
	    !line_clip_test(-dy, *ay - min_y, &t0, &t1) ||
	    !line_clip_test(dy, max_y - *ay, &t0, &t1))
		return false;

	start_x = *ax;
	start_y = *ay;
	*ax = start_x + t0 * dx;
	*ay = start_y + t0 * dy;
	*bx = start_x + t1 * dx;
	*by = start_y + t1 * dy;
	return isfinite(*ax) && isfinite(*ay) && isfinite(*bx) && isfinite(*by);
}

static bool
line_clip_to_surface(
	int *x0, int *y0, int *x1, int *y1, int width, int height, int radius)
{
	double ax = (double)*x0;
	double ay = (double)*y0;
	double bx = (double)*x1;
	double by = (double)*y1;
	double min_x = -(double)radius;
	double min_y = -(double)radius;
	double max_x = (double)(width - 1) + (double)radius;
	double max_y = (double)(height - 1) + (double)radius;
	if (!line_clip_segment(&ax, &ay, &bx, &by, min_x, min_y, max_x,
			       max_y))
		return false;

	*x0 = (int)round(ax);
	*y0 = (int)round(ay);
	*x1 = (int)round(bx);
	*y1 = (int)round(by);
	return true;
}

void
raster_pixel(AsterSurfaceState *state, int x, int y, AsterColor color)
{
	int w;
	int h;
	if (state == NULL || state->pixels == NULL || color.a == 0)
		return;
	w = (int)(state->width * ASTER_RENDER_SCALE);
	h = (int)(state->height * ASTER_RENDER_SCALE);
	if ((unsigned)x < (unsigned)w && (unsigned)y < (unsigned)h) {
		blend_span(surface_row(state, y), w, x, x, premul_make(color));
	}
}

void
raster_line(AsterSurfaceState *state,
	    int x0,
	    int y0,
	    int x1,
	    int y1,
	    AsterColor color,
	    int width)
{
	int w;
	int h;
	int64_t dx;
	int64_t dy;
	int64_t sx;
	int64_t sy;
	int64_t err;
	int radius;
	int64_t px;
	int64_t py;
	int span_dx[129];
	PremulColor pc;

	if (state == NULL || state->pixels == NULL || color.a == 0)
		return;
	w = (int)(state->width * ASTER_RENDER_SCALE);
	h = (int)(state->height * ASTER_RENDER_SCALE);
	width = surface_clamp_int(width, 1, 128);
	radius = (width - 1) / 2;

	if (w <= 0 || h <= 0 ||
	    !line_clip_to_surface(&x0, &y0, &x1, &y1, w, h, radius))
		return;

	if (radius > 0) {
		int limit = radius * radius + radius + 1;
		for (int ry = -radius; ry <= radius; ++ry) {
			span_dx[ry + radius] =
				(int)sqrt((double)(limit - ry * ry));
		}
	}

	pc = premul_make(color);
	dx = llabs((int64_t)x1 - (int64_t)x0);
	dy = -llabs((int64_t)y1 - (int64_t)y0);
	sx = x0 < x1 ? 1 : -1;
	sy = y0 < y1 ? 1 : -1;
	err = dx + dy;
	px = x0;
	py = y0;

	for (;;) {
		if (radius == 0) {
			if (px >= 0 && px < (int64_t)w && py >= 0 &&
			    py < (int64_t)h) {
				blend_span(surface_row(state, (int)py),
					   w,
					   (int)px,
					   (int)px,
					   pc);
			}
		} else {
			for (int ry = -radius; ry <= radius; ++ry) {
				int64_t row_y = py + (int64_t)ry;
				if (row_y >= 0 && row_y < (int64_t)h) {
					int half = span_dx[ry + radius];
					int64_t left = px - (int64_t)half;
					int64_t right = px + (int64_t)half;
					int lx0 = (int)(left < 0 ? 0 : left);
					int lx1 = (int)(right >= (int64_t)w
								? w - 1
								: right);
					if (lx0 <= lx1)
						blend_span(
							surface_row(state,
								    (int)row_y),
							w,
							lx0,
							lx1,
							pc);
				}
			}
		}
		if (px == (int64_t)x1 && py == (int64_t)y1)
			break;
		{
			int64_t e2 = 2 * err;
			if (e2 >= dy) {
				err += dy;
				px += sx;
			}
			if (e2 <= dx) {
				err += dx;
				py += sy;
			}
		}
	}
}

void
raster_line_aa(AsterSurfaceState *state,
	       double ax,
	       double ay,
	       double bx,
	       double by,
	       AsterColor color)
{
	int w;
	int h;
	double dx;
	double dy;
	double len;
	double step_count;
	int steps;
	PremulColor pc;

	if (state == NULL || state->pixels == NULL || color.a == 0)
		return;
	w = (int)(state->width * ASTER_RENDER_SCALE);
	h = (int)(state->height * ASTER_RENDER_SCALE);
	if (w <= 0 || h <= 0 ||
	    !line_clip_segment(&ax, &ay, &bx, &by, -1.0, -1.0,
			       (double)w, (double)h))
		return;
	dx = bx - ax;
	dy = by - ay;
	len = fmax(fabs(dx), fabs(dy));
	step_count = ceil(len * 1.5);
	if (!isfinite(step_count) || step_count > (double)INT_MAX)
		return;

	pc = premul_make(color);
	steps = (int)step_count;
	if (steps < 1)
		steps = 1;

	for (int i = 0; i <= steps; ++i) {
		double t = (double)i / (double)steps;
		double x = ax + dx * t;
		double y = ay + dy * t;
		int ix = (int)floor(x);
		int iy = (int)floor(y);
		double fx = x - (double)ix;
		double fy = y - (double)iy;
		float w00 = (float)((1.0 - fx) * (1.0 - fy));
		float w10 = (float)(fx * (1.0 - fy));
		float w01 = (float)((1.0 - fx) * fy);
		float w11 = (float)(fx * fy);

		if ((unsigned)iy < (unsigned)h) {
			float *row = surface_row(state, iy);
			if (w00 > 0.001f && (unsigned)ix < (unsigned)w)
				blend_pixel_aa(row, w, ix, pc, w00);
			if (w10 > 0.001f && (unsigned)(ix + 1) < (unsigned)w)
				blend_pixel_aa(row, w, ix + 1, pc, w10);
		}
		if ((unsigned)(iy + 1) < (unsigned)h) {
			float *row = surface_row(state, iy + 1);
			if (w01 > 0.001f && (unsigned)ix < (unsigned)w)
				blend_pixel_aa(row, w, ix, pc, w01);
			if (w11 > 0.001f && (unsigned)(ix + 1) < (unsigned)w)
				blend_pixel_aa(row, w, ix + 1, pc, w11);
		}
	}
}
