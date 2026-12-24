#include "context/context_internal.h"
#include "render/render_internal.h"
#include <float.h>
#include <limits.h>
#include <math.h>

AsterResult
surface_set_camera(AsterContext *context, double x, double y, double zoom)
{
	AsterSurfaceState *state = aster_surface_state(context);

	if (state == NULL || state->pixels == NULL)
		return ASTER_ERROR_STATE;
	if (!isfinite(x) || !isfinite(y) || !isfinite(zoom) || zoom <= 0.05 ||
	    zoom >= 8.0)
		return ASTER_ERROR_ARGUMENT;
	if (fabsl((long double)x * zoom) > (long double)DBL_MAX ||
	    fabsl((long double)y * zoom) > (long double)DBL_MAX)
		return ASTER_ERROR_LIMIT;

	state->camera_x = x;
	state->camera_y = y;
	state->camera_zoom = zoom;
	return ASTER_OK;
}

double
surface_scale(AsterContext *context)
{
	const AsterSurfaceState *state = aster_surface_state(context);
	return (state != NULL ? state->camera_zoom : 1.0) *
	       (double)ASTER_RENDER_SCALE;
}

static int
screen_coordinate(double value, double extent)
{
	const double safe_limit = (double)INT_MAX / 16.0;
	double lower = fmin(4.0 * extent, safe_limit);
	double upper = fmin(5.0 * extent, safe_limit);

	if (isnan(value))
		return 0;
	if (value <= -lower)
		return (int)-lower;
	if (value >= upper)
		return (int)upper;
	return (int)lrint(value);
}

static int
surface_screen_coordinate(AsterContext *context, double value, bool horizontal)
{
	const AsterSurfaceState *state = aster_surface_state(context);
	size_t extent;
	double camera;
	double pixels;

	if (state == NULL)
		return 0;
	extent = horizontal ? state->width : state->height;
	if (extent == 0u)
		return 0;
	camera = horizontal ? state->camera_x : state->camera_y;
	pixels = (double)(extent * ASTER_RENDER_SCALE);
	return screen_coordinate((value - camera) * surface_scale(context) +
				  pixels * 0.5,
				  pixels);
}

int
surface_screen_x(AsterContext *context, double x)
{
	return surface_screen_coordinate(context, x, true);
}

int
surface_screen_y(AsterContext *context, double y)
{
	return surface_screen_coordinate(context, y, false);
}
