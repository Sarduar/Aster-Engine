#include "math/math_internal.h"
#include <float.h>
#include <math.h>
bool
aster_double_from_long_double(long double value, double *out_value)
{
	if (!isfinite(value) || value > (long double)DBL_MAX ||
	    value < -(long double)DBL_MAX)
		return false;

	*out_value = (double)value;
	return true;
}

double
aster_clamp(double value, double lo, double hi)
{
	if (!isfinite(value))
		return lo;
	if (lo > hi) {
		double swap = lo;
		lo = hi;
		hi = swap;
	}
	if (value < lo)
		return lo;
	return value > hi ? hi : value;
}

AsterResult
aster_lerp(double a, double b, double t, double *out_value)
{
	long double value;
	double result;

	if (out_value == NULL || !isfinite(a) || !isfinite(b) || !isfinite(t))
		return ASTER_ERROR_ARGUMENT;

	/* Use a convex combination inside [0, 1] to avoid overflowing b - a. */
	if (t >= 0.0 && t <= 1.0) {
		value = (1.0L - (long double)t) * (long double)a +
			(long double)t * (long double)b;
	} else {
		value = (long double)a +
			((long double)b - (long double)a) * (long double)t;
	}
	if (!aster_double_from_long_double(value, &result))
		return ASTER_ERROR_LIMIT;

	*out_value = result;
	return ASTER_OK;
}

AsterResult
aster_inverse_lerp(double a, double b, double value, double *out_t)
{
	long double delta;
	long double ratio;
	double result;

	if (out_t == NULL || !isfinite(a) || !isfinite(b) || !isfinite(value) ||
	    a == b)
		return ASTER_ERROR_ARGUMENT;

	delta = (long double)b - (long double)a;
	if (!isfinite(delta)) {
		/* Opposite-sign endpoints can overflow when long double ==
		 * double. */
		long double scale =
			fmaxl(fabsl((long double)a), fabsl((long double)b));
		long double scaled_value;
		scaled_value =
			((long double)value / scale - (long double)a / scale) /
			((long double)b / scale - (long double)a / scale);
		ratio = scaled_value;
	} else {
		ratio = ((long double)value - (long double)a) / delta;
	}
	if (!aster_double_from_long_double(ratio, &result))
		return ASTER_ERROR_LIMIT;

	*out_t = result;
	return ASTER_OK;
}

AsterResult
aster_smoothstep(double edge0, double edge1, double x, double *out_value)
{
	double t;
	double result;
	AsterResult status;

	if (out_value == NULL || !isfinite(edge0) || !isfinite(edge1) ||
	    !isfinite(x) || edge0 == edge1)
		return ASTER_ERROR_ARGUMENT;

	status = aster_inverse_lerp(edge0, edge1, x, &t);
	if (status != ASTER_OK)
		return status;

	t = aster_clamp(t, 0.0, 1.0);
	result = t * t * (3.0 - 2.0 * t);
	if (!isfinite(result))
		return ASTER_ERROR_LIMIT;

	*out_value = result;
	return ASTER_OK;
}

double
aster_degrees_to_radians(double degrees)
{
	return degrees * (ASTER_PI / 180.0);
}
