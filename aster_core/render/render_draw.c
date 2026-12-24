#include "context/context_internal.h"
#include "render/raster/internal.h"
#include "render/render_internal.h"
#include <math.h>

static int
clamp_width(double width)
{
	if (!isfinite(width) || width > 128.0)
		return 128;
	return width < 1.0 ? 1 : (int)width;
}

static bool
finite_point(AsterVec2 point)
{
	return isfinite(point.x) && isfinite(point.y);
}

static AsterVec2
screen_point(AsterContext *context, AsterVec2 point)
{
	return aster_vec2(surface_screen_x(context, point.x),
			  surface_screen_y(context, point.y));
}

AsterResult
img_camera(AsterContext *context, double x, double y, double zoom)
{
	return surface_set_camera(context, x, y, zoom);
}

void
img_clear(AsterContext *context, AsterColor color)
{
	surface_clear(context, color);
}

void
img_pixel(AsterContext *context, int x, int y, AsterColor color)
{
	AsterVec2 point =
		screen_point(context, aster_vec2((double)x, (double)y));
	raster_pixel(aster_surface_state(context),
		     (int)point.x,
		     (int)point.y,
		     color);
}

void
img_line(AsterContext *context,
	 AsterVec2 start,
	 AsterVec2 end,
	 AsterColor color,
	 int width)
{
	AsterSurfaceState *state = aster_surface_state(context);
	double scaled;

	if (state == NULL || !finite_point(start) || !finite_point(end))
		return;
	start = screen_point(context, start);
	end = screen_point(context, end);
	scaled = (double)width * surface_scale(context);
	if (scaled > 128.0 || width > 1)
		raster_line(state,
			    (int)start.x,
			    (int)start.y,
			    (int)end.x,
			    (int)end.y,
			    color,
			    clamp_width(scaled));
	else
		raster_line_aa(state, start.x, start.y, end.x, end.y, color);
}

void
img_triangle(AsterContext *context,
	     AsterColor color,
	     AsterVec2 a,
	     AsterVec2 b,
	     AsterVec2 c)
{
	AsterSurfaceState *state = aster_surface_state(context);
	if (state == NULL || !finite_point(a) || !finite_point(b) ||
	    !finite_point(c))
		return;
	a = screen_point(context, a);
	b = screen_point(context, b);
	c = screen_point(context, c);
	raster_triangle(state, a, b, c, color);
}

void
img_rect(AsterContext *context,
	 AsterVec2 origin,
	 AsterVec2 size,
	 AsterColor color,
	 bool fill,
	 int line_width)
{
	AsterSurfaceState *state = aster_surface_state(context);
	AsterVec2 opposite;
	int scaled_width;

	if (state == NULL || !finite_point(origin) || !finite_point(size))
		return;
	opposite = aster_vec2(origin.x + size.x, origin.y + size.y);
	origin = screen_point(context, origin);
	opposite = screen_point(context, opposite);
	scaled_width = clamp_width((double)line_width * surface_scale(context));
	raster_rect(state,
		    (int)origin.x,
		    (int)origin.y,
		    (int)opposite.x,
		    (int)opposite.y,
		    color,
		    fill,
		    scaled_width);
}

void
img_fillrect(AsterContext *context,
	     AsterColor color,
	     AsterVec2 origin,
	     AsterVec2 size)
{
	if (size.x <= 0.0 || size.y <= 0.0)
		return;
	img_rect(context, origin, size, color, true, 1);
}

void
img_ellipse(AsterContext *context,
	    AsterVec2 center,
	    AsterVec2 radii,
	    AsterColor color,
	    bool fill,
	    int line_width)
{
	AsterSurfaceState *state = aster_surface_state(context);
	AsterVec2 screen;
	double scale = surface_scale(context);
	if (state == NULL || !finite_point(center))
		return;
	screen = screen_point(context, center);
	raster_ellipse(state,
		       (int)screen.x,
		       (int)screen.y,
		       radii.x * scale,
		       radii.y * scale,
		       color,
		       fill,
		       clamp_width((double)line_width * scale));
}

void
img_fillcircle(AsterContext *context,
	       AsterColor color,
	       AsterVec2 center,
	       double radius)
{
	AsterSurfaceState *state = aster_surface_state(context);
	if (state == NULL || !finite_point(center))
		return;
	center = screen_point(context, center);
	raster_circle(state,
		      center.x,
		      center.y,
		      radius * surface_scale(context),
		      color);
}

void
img_polygon(AsterContext *context,
	    const AsterVec2 *points,
	    int count,
	    AsterColor color,
	    bool fill,
	    int line_width)
{
	AsterSurfaceState *state = aster_surface_state(context);
	AsterVec2 projected[IMG_MAX_POLY];
	if (state == NULL || points == NULL || count < 2 ||
	    count > IMG_MAX_POLY)
		return;
	for (int i = 0; i < count; ++i) {
		if (!finite_point(points[i]))
			return;
		projected[i] = screen_point(context, points[i]);
	}
	raster_polygon(
		state,
		projected,
		count,
		color,
		fill,
		clamp_width((double)line_width * surface_scale(context)));
}

void
img_bezier(AsterContext *context,
	   AsterVec2 a,
	   AsterVec2 b,
	   AsterVec2 c,
	   AsterVec2 d,
	   AsterColor ink,
	   int width)
{
	double span = hypot(b.x - a.x, b.y - a.y) +
		      hypot(c.x - b.x, c.y - b.y) + hypot(d.x - c.x, d.y - c.y);
	int steps;
	AsterVec2 previous = a;
	if (context == NULL || !finite_point(a) || !finite_point(b) ||
	    !finite_point(c) || !finite_point(d) || !isfinite(span))
		return;
	steps = (int)aster_clamp(
		span * surface_scale(context) * 0.35, 12.0, 160.0);
	for (int i = 1; i <= steps; ++i) {
		AsterVec2 current;
		if (aster_bezier3(
			    a, b, c, d, (double)i / (double)steps, &current) !=
		    ASTER_OK)
			return;
		img_line(context, previous, current, ink, width);
		previous = current;
	}
}

void
img_radial(AsterContext *context,
	   AsterVec2 center,
	   double radius,
	   AsterColor center_color,
	   AsterColor edge_color)
{
	AsterSurfaceState *state = aster_surface_state(context);
	AsterRadialStyle style;
	AsterVec2 screen;
	double scale;
	if (state == NULL || !finite_point(center) || !isfinite(radius) ||
	    radius <= 0.0)
		return;
	scale = surface_scale(context);
	screen = screen_point(context, center);
	style = (AsterRadialStyle){
		.x = screen.x,
		.y = screen.y,
		.radius = radius,
		.scale = scale,
		.center = center_color,
		.edge = edge_color,
		.steps = (int)aster_clamp(radius * scale * 0.5, 4.0, 64.0)};
	raster_radial(state, &style);
}

void
img_gradient(AsterContext *context, int y0, int y1, AsterColor a, AsterColor b)
{
	AsterSurfaceState *state = aster_surface_state(context);
	int top, bottom;
	int width, height;

	if (state == NULL || y0 == y1)
		return;
	top = surface_screen_y(context, (double)y0);
	bottom = surface_screen_y(context, (double)y1);
	if (top > bottom) {
		int swap = top;
		top = bottom;
		bottom = swap;
	}
	width = (int)(state->width * ASTER_RENDER_SCALE);
	height = (int)(state->height * ASTER_RENDER_SCALE);
	if (bottom <= top)
		return;
	if (bottom < 0 || top >= height)
		return;
	for (int y = surface_clamp_int(top, 0, height - 1);
	     y <= surface_clamp_int(bottom, 0, height - 1);
	     ++y) {
		double t = (double)(y - top) / (double)(bottom - top);
		raster_rect(state,
			    0,
			    y,
			    width - 1,
			    y,
			    aster_color_lerp(a, b, t),
			    true,
			    1);
	}
}

void
img_glow(AsterContext *context,
	 AsterVec2 center,
	 double radius,
	 AsterColor light)
{
	AsterSurfaceState *state = aster_surface_state(context);
	if (state == NULL || !finite_point(center))
		return;
	center = screen_point(context, center);
	raster_glow(state,
		    center.x,
		    center.y,
		    radius * surface_scale(context),
		    light);
}
