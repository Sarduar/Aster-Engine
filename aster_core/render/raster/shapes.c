#include "render/raster/internal.h"
#include "render/render_internal.h"

void
raster_rect(AsterSurfaceState *state,
	    int x0,
	    int y0,
	    int x1,
	    int y1,
	    AsterColor color,
	    bool fill,
	    int line_width)
{
	int tmp;
	if (state == NULL || state->pixels == NULL || color.a == 0)
		return;
	if (x0 > x1) {
		tmp = x0;
		x0 = x1;
		x1 = tmp;
	}
	if (y0 > y1) {
		tmp = y0;
		y0 = y1;
		y1 = tmp;
	}
	if (!clip_box(state, &x0, &x1, &y0, &y1))
		return;

	if (fill) {
		PremulColor pc = premul_make(color);
		int width = (int)(state->width * ASTER_RENDER_SCALE);

		for (int y = y0; y <= y1; ++y) {
			blend_span(surface_row(state, y), width, x0, x1, pc);
		}
	} else {
		raster_line(state, x0, y0, x1, y0, color, line_width);
		raster_line(state, x1, y0, x1, y1, color, line_width);
		raster_line(state, x1, y1, x0, y1, color, line_width);
		raster_line(state, x0, y1, x0, y0, color, line_width);
	}
}

static bool
triangle_edge_is_top_left(AsterVec2 a, AsterVec2 b)
{
	double dx = b.x - a.x;
	double dy = b.y - a.y;
	return dy < 0.0 || (dy == 0.0 && dx > 0.0);
}

void
raster_triangle(AsterSurfaceState *state,
		AsterVec2 p0,
		AsterVec2 p1,
		AsterVec2 p2,
		AsterColor color)
{
	int min_x;
	int max_x;
	int min_y;
	int max_y;
	double area;
	bool top_left0;
	bool top_left1;
	bool top_left2;
	PremulColor pc;

	if (state == NULL || state->pixels == NULL || color.a == 0 ||
	    !isfinite(p0.x) || !isfinite(p0.y) || !isfinite(p1.x) ||
	    !isfinite(p1.y) || !isfinite(p2.x) || !isfinite(p2.y))
		return;
	area = (p1.x - p0.x) * (p2.y - p0.y) - (p1.y - p0.y) * (p2.x - p0.x);
	if (!isfinite(area) || fabs(area) <= 1e-9)
		return;
	if (area < 0.0) {
		AsterVec2 tmp = p1;
		p1 = p2;
		p2 = tmp;
	}
	top_left0 = triangle_edge_is_top_left(p0, p1);
	top_left1 = triangle_edge_is_top_left(p1, p2);
	top_left2 = triangle_edge_is_top_left(p2, p0);

	if (!surface_clip_bounds(state,
				 fmin(p0.x, fmin(p1.x, p2.x)),
				 fmin(p0.y, fmin(p1.y, p2.y)),
				 fmax(p0.x, fmax(p1.x, p2.x)),
				 fmax(p0.y, fmax(p1.y, p2.y)),
				 &min_x,
				 &max_x,
				 &min_y,
				 &max_y))
		return;

	pc = premul_make(color);
	int width = (int)(state->width * ASTER_RENDER_SCALE);
	for (int y = min_y; y <= max_y; ++y) {
		double py = (double)y + 0.5;
		double px0 = (double)min_x + 0.5;
		double w0 = (p1.x - p0.x) * (py - p0.y) -
			    (p1.y - p0.y) * (px0 - p0.x);
		double w1 = (p2.x - p1.x) * (py - p1.y) -
			    (p2.y - p1.y) * (px0 - p1.x);
		double w2 = (p0.x - p2.x) * (py - p2.y) -
			    (p0.y - p2.y) * (px0 - p2.x);
		int s0 = -1;
		int s1 = -1;

		for (int x = min_x; x <= max_x; ++x) {
			bool inside0 = w0 > 0.0 || (w0 == 0.0 && top_left0);
			bool inside1 = w1 > 0.0 || (w1 == 0.0 && top_left1);
			bool inside2 = w2 > 0.0 || (w2 == 0.0 && top_left2);
			if (inside0 && inside1 && inside2) {
				if (s0 < 0)
					s0 = x;
				s1 = x;
			} else if (s0 >= 0) {
				break;
			}
			w0 -= (p1.y - p0.y);
			w1 -= (p2.y - p1.y);
			w2 -= (p0.y - p2.y);
		}
		if (s0 >= 0)
			blend_span(surface_row(state, y), width, s0, s1, pc);
	}
}
