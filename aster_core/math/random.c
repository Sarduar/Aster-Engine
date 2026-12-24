#include "math/math_internal.h"
#include <math.h>

static uint64_t
splitmix64(uint64_t *state)
{
	uint64_t value;
	*state += UINT64_C(0x9e3779b97f4a7c15);
	value = *state;
	value = (value ^ (value >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
	value = (value ^ (value >> 27)) * UINT64_C(0x94d049bb133111eb);
	return value ^ (value >> 31);
}

AsterRng
aster_rng_seed(uint64_t seed)
{
	return (AsterRng){seed != 0u ? seed : UINT64_C(0x9e3779b97f4a7c15)};
}

AsterResult
aster_rng_u32(AsterRng *rng, uint32_t *out_value)
{
	if (rng == NULL || out_value == NULL)
		return ASTER_ERROR_ARGUMENT;
	*out_value = (uint32_t)(splitmix64(&rng->state) >> 32);
	return ASTER_OK;
}

AsterResult
aster_rng_double(AsterRng *rng, double *out_value)
{
	if (rng == NULL || out_value == NULL)
		return ASTER_ERROR_ARGUMENT;
	*out_value = (double)(splitmix64(&rng->state) >> 11) *
		     (1.0 / 9007199254740992.0);
	return ASTER_OK;
}

AsterResult
aster_rng_range(AsterRng *rng, double lo, double hi, double *out_value)
{
	double sample;
	double result;
	AsterResult status;

	if (out_value == NULL || !isfinite(lo) || !isfinite(hi))
		return ASTER_ERROR_ARGUMENT;
	if (hi < lo) {
		double swap = lo;
		lo = hi;
		hi = swap;
	}

	if ((status = aster_rng_double(rng, &sample)) != ASTER_OK ||
	    (status = aster_lerp(lo, hi, sample, &result)) != ASTER_OK)
		return status;
	*out_value = result;
	return ASTER_OK;
}
