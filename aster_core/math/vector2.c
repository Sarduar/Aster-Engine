#include "math/math_internal.h"
#include <math.h>

static bool
finite_vec2(AsterVec2 value)
{
	return isfinite(value.x) && isfinite(value.y);
}

AsterVec2
aster_vec2(double x, double y)
{
	return (AsterVec2){x, y};
}

AsterVec2
aster_vec2_add(AsterVec2 a, AsterVec2 b)
{
	return aster_vec2(a.x + b.x, a.y + b.y);
}

double
aster_vec2_dot(AsterVec2 a, AsterVec2 b)
{
	return a.x * b.x + a.y * b.y;
}

double
aster_vec2_length(AsterVec2 value)
{
	return hypot(value.x, value.y);
}

AsterResult
aster_vec2_normalize(AsterVec2 value, AsterVec2 *out_value)
{
	double scale;
	double x;
	double y;
	double length;
	AsterVec2 result;

	if (out_value == NULL || !finite_vec2(value))
		return ASTER_ERROR_ARGUMENT;
	scale = fmax(fabs(value.x), fabs(value.y));
	if (scale == 0.0)
		return ASTER_ERROR_ARGUMENT;

	x = value.x / scale;
	y = value.y / scale;
	length = hypot(x, y);
	result = aster_vec2(x / length, y / length);
	*out_value = result;
	return ASTER_OK;
}

AsterVec2
aster_vec2_rotate(AsterVec2 value, double radians)
{
	double cosine = cos(radians);
	double sine = sin(radians);
	return aster_vec2(value.x * cosine - value.y * sine,
			  value.x * sine + value.y * cosine);
}

AsterResult
aster_vec2_project(AsterVec2 value, AsterVec2 onto, AsterVec2 *out_value)
{
	AsterVec2 direction;
	AsterVec2 result;
	long double distance;

	if (out_value == NULL || !finite_vec2(value))
		return ASTER_ERROR_ARGUMENT;
	if (aster_vec2_normalize(onto, &direction) != ASTER_OK)
		return ASTER_ERROR_ARGUMENT;
	distance = (long double)value.x * direction.x +
		   (long double)value.y * direction.y;
	if (!aster_double_from_long_double(distance * direction.x, &result.x) ||
	    !aster_double_from_long_double(distance * direction.y, &result.y))
		return ASTER_ERROR_LIMIT;

	*out_value = result;
	return ASTER_OK;
}

static bool
bezier_lerp(long double a, long double b, double t, long double *out_value)
{
	long double value;

	/* C++20 has std::lerp, which keeps interpolation monotonic.
	 * C has no standard function like this. It would be useful
	 * to have the same feature in C.
	 */
	if (t >= 0.0 && t <= 1.0)
		value = (1.0L - (long double)t) * a + (long double)t * b;
	else
		value = a + (b - a) * (long double)t;
	if (!isfinite(value))
		return false;
	*out_value = value;
	return true;
}

static AsterResult
bezier_point(const AsterVec2 *points,
	     size_t count,
	     double t,
	     AsterVec2 *out_point)
{
	long double x[4], y[4];
	AsterVec2 result;

	if (out_point == NULL || !isfinite(t))
		return ASTER_ERROR_ARGUMENT;
	for (size_t i = 0u; i < count; ++i) {
		if (!finite_vec2(points[i]))
			return ASTER_ERROR_ARGUMENT;
		x[i] = points[i].x;
		y[i] = points[i].y;
	}
	for (size_t level = count; level > 1u; --level) {
		for (size_t i = 0u; i + 1u < level; ++i) {
			if (!bezier_lerp(x[i], x[i + 1u], t, &x[i]) ||
			    !bezier_lerp(y[i], y[i + 1u], t, &y[i]))
				return ASTER_ERROR_LIMIT;
		}
	}
	if (!aster_double_from_long_double(x[0], &result.x) ||
	    !aster_double_from_long_double(y[0], &result.y))
		return ASTER_ERROR_LIMIT;
	*out_point = result;
	return ASTER_OK;
}

AsterResult
aster_bezier2(AsterVec2 p0,
	      AsterVec2 p1,
	      AsterVec2 p2,
	      double t,
	      AsterVec2 *out_point)
{
	return bezier_point((const AsterVec2[]){p0, p1, p2}, 3u, t,
			     out_point);
}

AsterResult
aster_bezier3(AsterVec2 p0,
	      AsterVec2 p1,
	      AsterVec2 p2,
	      AsterVec2 p3,
	      double t,
	      AsterVec2 *out_point)
{
	return bezier_point((const AsterVec2[]){p0, p1, p2, p3}, 4u, t,
			     out_point);
}
