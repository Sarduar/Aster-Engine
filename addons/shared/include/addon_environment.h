#ifndef ADDON_ENVIRONMENT_H
#define ADDON_ENVIRONMENT_H

#include "aster.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	double x, y, z;
	double radius, pulse, phase;
	AsterColor color;
} AddonStar;

typedef struct {
	double x, y;
} AddonRidgePoint;

typedef struct {
	const AddonRidgePoint *points;
	size_t point_count;
	double z, wobble, wobble_speed, wobble_phase, tail_x;
	AsterColor fill;
} AddonRidge;

typedef struct {
	int count;
	double x0, dx, x_noise, z0, z_noise;
	double w0, w_noise, h0, h_noise;
	int id0;
} AddonCityBand;

typedef struct {
	double x, z, h, w;
	int id;
} AddonTree;

typedef struct {
	AsterColor clear, sky_top, sky_bottom;
	AsterColor sky_glow_inner, sky_glow_outer;
	AsterColor water_near, water_mid, water_far;
	double horizon, camera_height, focal, water_distance;
	const AddonStar *stars;
	size_t star_count;
	const AddonRidge *ridges;
	size_t ridge_count;
	const AddonCityBand *city_bands;
	size_t city_band_count;
	const AddonTree *trees;
	size_t tree_count;
} AddonEnvironment;

#ifdef __cplusplus
}
#endif
#endif
