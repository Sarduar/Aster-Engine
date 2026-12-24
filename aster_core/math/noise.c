#include "math/math_internal.h"
#include <math.h>

static uint64_t
hash_u64(uint64_t value)
{
	value ^= value >> 33;
	value *= UINT64_C(0xff51afd7ed558ccd);
	value ^= value >> 33;
	value *= UINT64_C(0xc4ceb9fe1a85ec53);
	value ^= value >> 33;
	return value;
}

static double
gradient1(uint64_t seed, int64_t x)
{
	uint64_t hash = hash_u64((uint64_t)x ^ seed);
	double sign = (hash & 1u) != 0u ? 1.0 : -1.0;
	return sign * (double)((hash >> 8) & 0xffffu) / 65535.0;
}

static double
gradient2_dot(uint64_t seed, int64_t gx, int64_t gy, double dx, double dy)
{
	uint64_t hash = hash_u64(((uint64_t)gx << 32) ^ (uint64_t)gy ^ seed);
	double x = (hash & 1u) != 0u ? dx : -dx;
	double y = (hash & 2u) != 0u ? dy : -dy;
	return x + y;
}

static AsterResult
noise_coordinate_to_cell(double value, int64_t *out_cell, double *out_fraction)
{
	double cell;
	if (!isfinite(value))
		return ASTER_ERROR_ARGUMENT;
	cell = floor(value);
	/* The next lattice point is also used. The greatest representable
	 * double below 2^63 is 2^63 - 1024, whose integer successor still fits
	 * int64_t. */
	if (cell < -0x1p63 || cell >= 0x1p63)
		return ASTER_ERROR_LIMIT;
	*out_cell = (int64_t)cell;
	*out_fraction = value - cell;
	return ASTER_OK;
}

AsterResult
aster_noise1(double x, uint64_t seed, double *out_value)
{
	int64_t cell;
	double fraction;
	double smooth;
	double left;
	double right;
	double result;
	AsterResult status;

	if (out_value == NULL)
		return ASTER_ERROR_ARGUMENT;
	if ((status = noise_coordinate_to_cell(x, &cell, &fraction)) != ASTER_OK)
		return status;

	smooth = fraction * fraction * (3.0 - 2.0 * fraction);
	left = gradient1(seed, cell) * fraction;
	right = gradient1(seed, cell + 1) * (fraction - 1.0);
	status = aster_lerp(left, right, smooth, &result);
	if (status != ASTER_OK)
		return status;
	*out_value = result;
	return ASTER_OK;
}

AsterResult
aster_noise2(double x, double y, uint64_t seed, double *out_value)
{
	int64_t cell_x;
	int64_t cell_y;
	double dx;
	double dy;
	double smooth_x;
	double smooth_y;
	double top_left;
	double top_right;
	double bottom_left;
	double bottom_right;
	double top;
	double bottom;
	double result;
	AsterResult status;

	if (out_value == NULL)
		return ASTER_ERROR_ARGUMENT;
	if ((status = noise_coordinate_to_cell(x, &cell_x, &dx)) != ASTER_OK ||
	    (status = noise_coordinate_to_cell(y, &cell_y, &dy)) != ASTER_OK)
		return !isfinite(x) || !isfinite(y) ? ASTER_ERROR_ARGUMENT
						       : ASTER_ERROR_LIMIT;

	smooth_x = dx * dx * (3.0 - 2.0 * dx);
	smooth_y = dy * dy * (3.0 - 2.0 * dy);
	top_left = gradient2_dot(seed, cell_x, cell_y, dx, dy);
	top_right = gradient2_dot(seed, cell_x + 1, cell_y, dx - 1.0, dy);
	bottom_left = gradient2_dot(seed, cell_x, cell_y + 1, dx, dy - 1.0);
	bottom_right =
		gradient2_dot(seed, cell_x + 1, cell_y + 1, dx - 1.0, dy - 1.0);

	if ((status = aster_lerp(top_left, top_right, smooth_x, &top)) !=
		    ASTER_OK ||
	    (status = aster_lerp(bottom_left, bottom_right, smooth_x, &bottom)) !=
		    ASTER_OK ||
	    (status = aster_lerp(top, bottom, smooth_y, &result)) != ASTER_OK)
		return status;

	*out_value = result;
	return ASTER_OK;
}
