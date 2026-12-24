#include <limits.h>
#include <string.h>

#include "render/raster/internal.h"
#include "render/render_internal.h"

#define POLYGON_COVERAGE_CHUNK 512

typedef struct {
	AsterSurfaceState *state;
	const AsterVec2 *points;
	int count;
	PremulColor color;
	int left;
	int right;
	unsigned char coverage[POLYGON_COVERAGE_CHUNK];
} PolygonRaster;

static void
polygon_sort_intersections(double *values, int count)
{
	for (int i = 1; i < count; ++i) {
		double value = values[i];
		int j = i - 1;

		while (j >= 0 && values[j] > value) {
			values[j + 1] = values[j];
			--j;
		}
		values[j + 1] = value;
	}
}

static int
polygon_find_intersections(const PolygonRaster *raster,
			   double sample_y,
			   double intersections[IMG_MAX_POLY])
{
	int count = 0;

	for (int i = 0, previous = raster->count - 1; i < raster->count;
	     previous = i++) {
		double current_y = raster->points[i].y;
		double previous_y = raster->points[previous].y;

		if ((current_y <= sample_y && previous_y > sample_y) ||
		    (previous_y <= sample_y && current_y > sample_y)) {
			double x = raster->points[i].x +
				   (sample_y - current_y) *
					   (raster->points[previous].x -
					    raster->points[i].x) /
					   (previous_y - current_y);
			intersections[count++] = x;
		}
	}

	polygon_sort_intersections(intersections, count);
	return count;
}

static void
polygon_add_interval(
	PolygonRaster *raster, int first, int last, int left, int right)
{
	int full_start = (int)ceil((double)first * 0.25);
	int full_end = (int)floor((double)last * 0.25);

	if (full_start < left)
		full_start = left;
	if (full_end > right + 1)
		full_end = right + 1;

	for (int x = left; x <= right; ++x) {
		int lo = 0;
		int hi = 4;
		if (x < full_start || x >= full_end) {
			lo = surface_clamp_int(first - 4 * x, 0, 4);
			hi = surface_clamp_int(last - 4 * x, 0, 4);
		}
		if (hi > lo) {
			int index = x - raster->left;
			int total = raster->coverage[index] + hi - lo;
			raster->coverage[index] =
				(unsigned char)(total < 16 ? total : 16);
		}
	}
}

static void
polygon_render_sample(PolygonRaster *raster, int y, int subpixel_y)
{
	double intersections[IMG_MAX_POLY];
	double sample_y = (double)y + ((double)subpixel_y + 0.5) * 0.25;
	int count = polygon_find_intersections(raster, sample_y, intersections);

	for (int i = 0; i + 1 < count; i += 2) {
		int left = surface_clamp_int((int)floor(intersections[i]) - 1,
					     raster->left,
					     raster->right);
		int right =
			surface_clamp_int((int)ceil(intersections[i + 1]) + 1,
					  raster->left,
					  raster->right);
		double clipped_left = fmax(
			(double)raster->left - 1.0,
			fmin(intersections[i], (double)raster->right + 1.0));
		double clipped_right = fmax((double)raster->left - 1.0,
					    fmin(intersections[i + 1],
						 (double)raster->right + 1.0));
		int first = (int)ceil(clipped_left * 4.0 - 0.5);
		int last = (int)ceil(clipped_right * 4.0 - 0.5);

		polygon_add_interval(raster, first, last, left, right);
	}
}

static void
polygon_blend_row(PolygonRaster *raster, int y)
{
	int width = (int)(raster->state->width * ASTER_RENDER_SCALE);
	float *row = surface_row(raster->state, y);
	for (int x = raster->left; x <= raster->right; ++x) {
		unsigned char coverage = raster->coverage[x - raster->left];

		if (coverage == 16u) {
			blend_span(row, width, x, x, raster->color);
		} else if (coverage != 0u) {
			blend_pixel_aa(row,
				       width,
				       x,
				       raster->color,
				       (float)coverage * (1.0f / 16.0f));
		}
	}
}

static void
polygon_render_chunk(PolygonRaster *raster, int top, int bottom)
{
	size_t width = (size_t)(raster->right - raster->left + 1);

	for (int y = top; y <= bottom; ++y) {
		memset(raster->coverage, 0, width);

		for (int sample = 0; sample < 4; ++sample) {
			polygon_render_sample(raster, y, sample);
		}
		polygon_blend_row(raster, y);
	}
}

static bool
polygon_bounds(const AsterVec2 *points,
	       int count,
	       int width,
	       int height,
	       int *left,
	       int *right,
	       int *top,
	       int *bottom)
{
	double min_x = points[0].x;
	double max_x = points[0].x;
	double min_y = points[0].y;
	double max_y = points[0].y;

	for (int i = 0; i < count; ++i) {
		double x = points[i].x;
		double y = points[i].y;

		if (!isfinite(x) || !isfinite(y) || x < (double)INT_MIN + 2.0 ||
		    x > (double)INT_MAX - 2.0 || y < (double)INT_MIN + 2.0 ||
		    y > (double)INT_MAX - 2.0) {
			return false;
		}

		if (x < min_x)
			min_x = x;
		if (x > max_x)
			max_x = x;
		if (y < min_y)
			min_y = y;
		if (y > max_y)
			max_y = y;
	}

	*left = surface_clamp_int((int)min_x - 1, 0, width - 1);
	*right = surface_clamp_int((int)max_x + 1, 0, width - 1);
	*top = surface_clamp_int((int)min_y - 1, 0, height - 1);
	*bottom = surface_clamp_int((int)max_y + 1, 0, height - 1);
	return *left <= *right && *top <= *bottom;
}

void
raster_polygon(AsterSurfaceState *state,
	       const AsterVec2 *points,
	       int count,
	       AsterColor color,
	       bool fill,
	       int line_width)
{
	int width;
	int height;

	if (state == NULL || state->pixels == NULL || points == NULL ||
	    color.a == 0 || count < 2 || count > IMG_MAX_POLY) {
		return;
	}

	if (!fill || count < 3) {
		for (int i = 0; i < count; ++i) {
			if (!isfinite(points[i].x) || !isfinite(points[i].y) ||
			    points[i].x < (double)INT_MIN ||
			    points[i].x > (double)INT_MAX ||
			    points[i].y < (double)INT_MIN ||
			    points[i].y > (double)INT_MAX) {
				return;
			}
		}
		for (int i = 0; i < count; ++i) {
			int next = (i + 1) % count;
			raster_line(state,
				    (int)points[i].x,
				    (int)points[i].y,
				    (int)points[next].x,
				    (int)points[next].y,
				    color,
				    line_width);
		}
		return;
	}

	if (state->width > (size_t)INT_MAX / ASTER_RENDER_SCALE ||
	    state->height > (size_t)INT_MAX / ASTER_RENDER_SCALE) {
		return;
	}
	width = (int)(state->width * ASTER_RENDER_SCALE);
	height = (int)(state->height * ASTER_RENDER_SCALE);
	if (width > INT_MAX / 4)
		return;

	PolygonRaster raster = {.state = state,
				.points = points,
				.count = count,
				.color = premul_make(color)};

	int top;
	int bottom;
	int final_right;

	if (width <= 0 || height <= 0 ||
	    !polygon_bounds(points,
			    count,
			    width,
			    height,
			    &raster.left,
			    &raster.right,
			    &top,
			    &bottom)) {
		return;
	}

	final_right = raster.right;
	for (int chunk_left = raster.left; chunk_left <= final_right;) {
		int remaining = final_right - chunk_left;
		int chunk_right =
			remaining >= POLYGON_COVERAGE_CHUNK
				? chunk_left + POLYGON_COVERAGE_CHUNK - 1
				: final_right;

		raster.left = chunk_left;
		raster.right = chunk_right;
		polygon_render_chunk(&raster, top, bottom);
		chunk_left = chunk_right + 1;
	}
}
