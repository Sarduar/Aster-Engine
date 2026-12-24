#include "../../../tools/bench_profile.h"
#include "render/raster/internal.h"
#include "render/render_internal.h"

typedef struct {
	int x0;
	int x1;
	int y0;
	int y1;
	double center_x;
	double center_y;
	double inverse_radius;
	float red;
	float green;
	float blue;
	float alpha;
} GlowRaster;

static bool
glow_raster_prepare(const AsterSurfaceState *state,
		    double sx,
		    double sy,
		    double radius,
		    AsterColor light,
		    GlowRaster *glow)
{
	int width;

	if (state == NULL || state->pixels == NULL || glow == NULL ||
	    light.a == 0u || !isfinite(sx) || !isfinite(sy) ||
	    !isfinite(radius) || radius < 0.5) {
		return false;
	}

	width = (int)(state->width * ASTER_RENDER_SCALE);
	if (radius > (double)width * 2.0 ||
	    !surface_clip_bounds(state,
				 sx - radius,
				 sy - radius,
				 sx + radius,
				 sy + radius,
				 &glow->x0,
				 &glow->x1,
				 &glow->y0,
				 &glow->y1))
		return false;

	glow->center_x = sx;
	glow->center_y = sy;
	glow->inverse_radius = 1.0 / radius;
	AsterLinearRgb linear = color_srgb8_to_linear(light);
	glow->red = linear.r;
	glow->green = linear.g;
	glow->blue = linear.b;
	glow->alpha = (float)light.a * (1.0f / 255.0f);
	return true;
}

static void
glow_raster_row(AsterSurfaceState *state, const GlowRaster *glow, int y)
{
	double dy = ((double)y + 0.5 - glow->center_y) * glow->inverse_radius;
	double dy_squared = dy * dy;
	double extent;
	int left;
	int right;
	float *row;

	if (dy_squared >= 1.0)
		return;
	extent = sqrt(1.0 - dy_squared) / glow->inverse_radius;
	left = surface_clamp_int(
		(int)floor(glow->center_x - extent - 0.5), glow->x0, glow->x1);
	right = surface_clamp_int(
		(int)ceil(glow->center_x + extent - 0.5), glow->x0, glow->x1);
	if (left > right)
		return;

	row = surface_row(state, y);
	for (int x = left; x <= right; ++x) {
		double dx = ((double)x + 0.5 - glow->center_x) *
			    glow->inverse_radius;
		double distance_squared = dx * dx + dy_squared;
		if (distance_squared < 1.0) {
			float gain =
				glow->alpha *
				surface_glow_falloff(state, distance_squared);
			float *pixel = row + (size_t)x * 3u;
			/* Add light in scene-linear Rec.2020; output gamut
			 * mapping preserves hue. */
			float red = pixel[0] + glow->red * gain;
			float green = pixel[1] + glow->green * gain;
			float blue = pixel[2] + glow->blue * gain;
			pixel[0] = fminf(red, 16.0f);
			pixel[1] = fminf(green, 16.0f);
			pixel[2] = fminf(blue, 16.0f);
		}
	}
}

void
raster_glow(AsterSurfaceState *state,
	    double sx,
	    double sy,
	    double radius,
	    AsterColor light)
{
	GlowRaster glow;

	ASTER_BENCH_START(glow_start);
	ASTER_BENCH_COUNT(glow_calls);
	if (glow_raster_prepare(state, sx, sy, radius, light, &glow)) {
		for (int y = glow.y0; y <= glow.y1; ++y)
			glow_raster_row(state, &glow, y);
	}
	ASTER_BENCH_ADD(raster_glow, glow_start);
}
