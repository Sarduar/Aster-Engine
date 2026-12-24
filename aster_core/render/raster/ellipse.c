#include "render/raster/internal.h"
#include "render/render_internal.h"

void
raster_ellipse(AsterSurfaceState *state,
	       double cx,
	       double cy,
	       double ax,
	       double ay,
	       AsterColor color,
	       bool fill,
	       int line_width)
{
	int x0;
	int x1;
	int y0;
	int y1;
	int width;
	double inv_ax;
	double inv_ay;
	double half_stroke;
	PremulColor pc;

	if (state == NULL || state->pixels == NULL || color.a == 0 ||
	    !isfinite(cx) || !isfinite(cy) || !isfinite(ax) || !isfinite(ay) ||
	    ax < 0.5 || ay < 0.5)
		return;
	if (!surface_clip_bounds(state,
				 cx - ax - 1.0,
				 cy - ay - 1.0,
				 cx + ax + 1.0,
				 cy + ay + 1.0,
				 &x0,
				 &x1,
				 &y0,
				 &y1))
		return;

	width = (int)(state->width * ASTER_RENDER_SCALE);
	inv_ax = 1.0 / ax;
	inv_ay = 1.0 / ay;
	half_stroke = 0.5 * (double)(line_width < 1 ? 1 : line_width);
	pc = premul_make(color);

	for (int y = y0; y <= y1; ++y) {
		double v = ((double)y + 0.5 - cy) * inv_ay;
		double v2 = v * v;
		double gv2 = (v * inv_ay) * (v * inv_ay);
		float *row = surface_row(state, y);

		for (int x = x0; x <= x1; ++x) {
			double u = ((double)x + 0.5 - cx) * inv_ax;
			double grad =
				2.0 * sqrt((u * inv_ax) * (u * inv_ax) + gv2);
			double dist =
				grad > 1e-9 ? (u * u + v2 - 1.0) / grad : 0.0;
			double cov = fill ? aster_clamp(0.5 - dist, 0.0, 1.0)
					  : aster_clamp(half_stroke + 0.5 -
								fabs(dist),
							0.0,
							1.0);
			if (cov > 0.001)
				blend_pixel_aa(row, width, x, pc, (float)cov);
		}
	}
}
