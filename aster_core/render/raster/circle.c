#include "../../../tools/bench_profile.h"
#include "render/raster/internal.h"
#include "render/render_internal.h"

typedef struct {
	double inner_sq;
	double outer;
	double outer_sq;
	PremulColor color;
} RadialLayer;

typedef struct {
	float r;
	float g;
	float b;
	float q;
} RadialComposite;

static void
raster_radial_fallback(AsterSurfaceState *state, const AsterRadialStyle *style)
{
	for (int i = style->steps; i >= 1; --i) {
		double t = (double)i / (double)style->steps;
		AsterColor color =
			aster_color_lerp(style->center, style->edge, t * t);
		raster_circle(state,
			      style->x,
			      style->y,
			      style->radius * t * style->scale,
			      color);
	}
}

void
raster_circle(AsterSurfaceState *state,
	      double cx,
	      double cy,
	      double radius,
	      AsterColor color)
{
	ASTER_BENCH_START(circle_start);
	ASTER_BENCH_COUNT(circle_calls);
	int w;
	int x0;
	int x1;
	int y0;
	int y1;
	double inner;
	double outer;
	double inner_sq;
	double outer_sq;
	PremulColor pc;

	if (state == NULL || state->pixels == NULL || color.a == 0)
		goto done;
	w = (int)(state->width * ASTER_RENDER_SCALE);
	if (!isfinite(cx) || !isfinite(cy) || !isfinite(radius) ||
	    radius <= 0.0 || radius > (double)w * 4.0)
		goto done;
	if (!surface_clip_bounds(state,
				 cx - radius - 0.5,
				 cy - radius - 0.5,
				 cx + radius + 0.5,
				 cy + radius + 0.5,
				 &x0,
				 &x1,
				 &y0,
				 &y1))
		goto done;

	pc = premul_make(color);
	inner = fmax(0.0, radius - 0.5);
	outer = radius + 0.5;
	inner_sq = inner * inner;
	outer_sq = outer * outer;

	for (int y = y0; y <= y1; ++y) {
		double dy = (double)y + 0.5 - cy;
		double dy2 = dy * dy;
		float *row = surface_row(state, y);
		int solid_x0 = x1 + 1;
		int solid_x1 = x0 - 1;

		if (dy2 > outer_sq)
			continue;
		if (dy2 < inner_sq) {
			double half = sqrt(inner_sq - dy2);
			solid_x0 = surface_clamp_int(
				(int)ceil(cx - half - 0.5), x0, x1);
			solid_x1 = surface_clamp_int(
				(int)floor(cx + half - 0.5), x0, x1);
		}

		for (int x = x0; x <= x1; ++x) {
			if (x >= solid_x0 && x <= solid_x1) {
				blend_span(row, w, solid_x0, solid_x1, pc);
				x = solid_x1;
				continue;
			}
			double dx = (double)x + 0.5 - cx;
			double d2 = dx * dx + dy2;
			if (d2 <= inner_sq) {
				blend_span(row, w, x, x, pc);
			} else if (d2 <= outer_sq) {
				blend_pixel_aa(row,
					       w,
					       x,
					       pc,
					       (float)aster_clamp(
						       outer - sqrt(d2),
						       0.0,
						       1.0));
			}
		}
	}
done:
	ASTER_BENCH_ADD(raster_circle, circle_start);
}

static bool
radial_prepare_layers(AsterSurfaceState *state,
		      const AsterRadialStyle *style,
		      RadialLayer *layers)
{
	double previous_radius = 0.0;

	for (int i = 1; i <= style->steps; ++i) {
		double t = (double)i / (double)style->steps;
		double radius = style->radius * t * style->scale;
		double inner = fmax(0.0, radius - 0.5);
		AsterColor color =
			aster_color_lerp(style->center, style->edge, t * t);

		if (!isfinite(radius) ||
		    radius > (double)state->width * ASTER_RENDER_SCALE * 4.0 ||
		    (i > 1 && radius - previous_radius < 1.0))
			return false;

		previous_radius = radius;
		layers[i].inner_sq = inner * inner;
		layers[i].outer = radius + 0.5;
		layers[i].outer_sq = layers[i].outer * layers[i].outer;
		layers[i].color = premul_make(color);
	}
	return true;
}

static bool
radial_prepare_composites(const RadialLayer *layers,
			  int steps,
			  RadialComposite *composites)
{
	bool visible = false;

	composites[steps + 1] = (RadialComposite){0.0f, 0.0f, 0.0f, 1.0f};
	for (int i = steps; i >= 1; --i) {
		const RadialLayer *layer = &layers[i];
		const RadialComposite *outer = &composites[i + 1];
		composites[i].r = layer->color.r + outer->r * layer->color.q;
		composites[i].g = layer->color.g + outer->g * layer->color.q;
		composites[i].b = layer->color.b + outer->b * layer->color.q;
		composites[i].q = outer->q * layer->color.q;
		visible = visible || layer->color.a > 0.0f;
	}
	return visible;
}

static void
radial_draw(AsterSurfaceState *state,
	    const AsterRadialStyle *style,
	    const RadialLayer *layers,
	    const RadialComposite *composites,
	    int x0,
	    int x1,
	    int y0,
	    int y1)
{
	int width = (int)(state->width * ASTER_RENDER_SCALE);

	for (int y = y0; y <= y1; ++y) {
		double dy = (double)y + 0.5 - style->y;
		double dy2 = dy * dy;
		float *row;

		if (dy2 > layers[style->steps].outer_sq)
			continue;
		row = surface_row(state, y);
		for (int x = x0; x <= x1; ++x) {
			double dx = (double)x + 0.5 - style->x;
			double distance_squared = dx * dx + dy2;
			int low = 1;
			int high = style->steps + 1;
			int layer_index;

			while (low < high) {
				int mid = low + (high - low) / 2;
				if (mid <= style->steps &&
				    distance_squared <= layers[mid].outer_sq)
					high = mid;
				else
					low = mid + 1;
			}
			if (low > style->steps)
				continue;
			layer_index = low;
			if (distance_squared <= layers[layer_index].inner_sq) {
				const RadialComposite *composite =
					&composites[layer_index];
				float *pixel = row + (size_t)x * 3u;
				pixel[0] =
					composite->r + pixel[0] * composite->q;
				pixel[1] =
					composite->g + pixel[1] * composite->q;
				pixel[2] =
					composite->b + pixel[2] * composite->q;
			} else if (layer_index == style->steps ||
				   distance_squared <=
					   layers[layer_index + 1].inner_sq) {
				const RadialLayer *current =
					&layers[layer_index];
				const RadialComposite *outer =
					&composites[layer_index + 1];
				float coverage = (float)aster_clamp(
					current->outer - sqrt(distance_squared),
					0.0,
					1.0);
				float alpha = current->color.a * coverage;
				float q = 1.0f - alpha;
				float *pixel = row + (size_t)x * 3u;
				pixel[0] = current->color.r * coverage +
					   outer->r * q +
					   pixel[0] * (outer->q * q);
				pixel[1] = current->color.g * coverage +
					   outer->g * q +
					   pixel[1] * (outer->q * q);
				pixel[2] = current->color.b * coverage +
					   outer->b * q +
					   pixel[2] * (outer->q * q);
			} else {
				/* Preserve per-ring AA order when neighbouring
				 * edges overlap. */
				for (int i = style->steps; i >= layer_index;
				     --i) {
					if (distance_squared <=
					    layers[i].inner_sq) {
						blend_span(row, width, x, x, layers[i].color);
					} else if (distance_squared <=
						   layers[i].outer_sq) {
						float coverage = (float)aster_clamp(
							layers[i].outer -
								sqrt(distance_squared),
							0.0,
							1.0);
						blend_pixel_aa(
							row, width, x, layers[i].color, coverage);
					}
				}
			}
		}
	}
}

void
raster_radial(AsterSurfaceState *state, const AsterRadialStyle *style)
{
	RadialLayer layers[65];
	RadialComposite composites[66];
	int x0;
	int x1;
	int y0;
	int y1;

	if (state == NULL || state->pixels == NULL || style == NULL ||
	    !isfinite(style->x) || !isfinite(style->y) ||
	    !isfinite(style->radius) || !isfinite(style->scale) ||
	    style->radius <= 0.0 || style->scale <= 0.0 || style->steps < 1 ||
	    style->steps > 64)
		return;

	if (!radial_prepare_layers(state, style, layers)) {
		raster_radial_fallback(state, style);
		return;
	}
	if (!radial_prepare_composites(layers, style->steps, composites))
		return;
	if (!surface_clip_bounds(state,
				 style->x - layers[style->steps].outer,
				 style->y - layers[style->steps].outer,
				 style->x + layers[style->steps].outer,
				 style->y + layers[style->steps].outer,
				 &x0,
				 &x1,
				 &y0,
				 &y1))
		return;
	radial_draw(state, style, layers, composites, x0, x1, y0, y1);
}
