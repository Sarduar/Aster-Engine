#ifndef ADDON_SHARED_H
#define ADDON_SHARED_H

#include "addon_environment.h"
#include <math.h>
#include <stdint.h>

typedef struct {
	double x;
	double y;
	double s;
} AddonScreenPoint;

typedef struct {
	double floor_height;
	double bay_width;
	double window_width;
	double window_height;
	double light_threshold;
	double warm_threshold;
} AddonBuildingStyle;

typedef struct {
	double x, z, width, height;
} AddonBuilding;

static inline double
addon_clamp01(double value)
{
	return aster_clamp(value, 0.0, 1.0);
}

static inline double
addon_noise(int x, int y)
{
	double value = 0.0;
	(void)aster_noise2((double)x + 0.371,
			   (double)y + 0.619,
			   UINT64_C(0x6d2b79f5a6c5d7e3),
			   &value);
	return aster_clamp(0.5 * (value + 1.0), 0.0, 1.0);
}

static inline AsterColor
addon_fade(AsterColor colour, double alpha)
{
	colour.a = (unsigned char)(aster_clamp(alpha, 0.0, 1.0) * colour.a + .5);
	return colour;
}

static inline AddonBuilding
addon_city_building(const AddonCityBand *band, int index)
{
	return (AddonBuilding){
		band->x0 + index * band->dx +
			addon_noise(index, band->id0 + 2) * band->x_noise,
		band->z0 + addon_noise(index, band->id0 + 3) * band->z_noise,
		band->w0 + addon_noise(index, band->id0 + 4) * band->w_noise,
		band->h0 + addon_noise(index, band->id0 + 5) * band->h_noise};
}

static inline AddonBuildingStyle
addon_building_style(int style)
{
	static const AddonBuildingStyle styles[5] = {
		{37.0, 27.0, .78, .76, .76, .72},
		{29.0, 23.0, .55, .54, .66, .54},
		{34.0, 23.0, .42, .70, .84, .54},
		{40.0, 23.0, .72, .82, .74, .72},
		{32.0, 23.0, .66, .48, .79, .54}
	};
	return styles[style];
}

static inline int
addon_window_is_lit(const AddonBuildingStyle *layout,
		     int style,
		     int row,
		     int column,
		     int id,
		     double seed)
{
	return seed > layout->light_threshold &&
	       !(style == 2 && (row + column) % 5 == 0) &&
	       !(style == 4 && (column + id) % 4 == 0);
}

typedef struct {
	double x;
	double y;
	double z;
} AddonWorldPoint;

static inline double
addon_camera_pan(double time)
{
	return -70.0 + 140.0 * (time / 16.0) + 7.0 * sin(time * 0.23);
}

static inline double
addon_camera_yaw(double time)
{
	return 0.0065 * sin(time * 0.12) + 0.0020 * sin(time * 0.27);
}

static inline double
addon_camera_focal(const AddonEnvironment *environment, double time)
{
	return environment->focal *
	       (1.0 + 0.105 * time / 16.0 + 0.008 * sin(time * 0.09));
}

static inline AddonScreenPoint
addon_project(const AddonEnvironment *environment,
	      AddonWorldPoint point,
	      double time)
{
	double focal = addon_camera_focal(environment, time);
	double scale = focal / (focal + fmax(0.0, point.z));
	double yaw = addon_camera_yaw(time);
	double pan = addon_camera_pan(time);

	return (AddonScreenPoint){
		(point.x - pan - point.z * yaw) * scale,
		environment->horizon +
			(environment->camera_height - point.y) * scale +
			1.3 * sin(time * 0.08),
		scale};
}

static inline void
addon_line3(AsterContext *context,
	    const AddonEnvironment *environment,
	    AddonWorldPoint start,
	    AddonWorldPoint end,
	    AsterColor colour,
	    int width,
	    double time)
{
	AddonScreenPoint a = addon_project(environment, start, time);
	AddonScreenPoint b = addon_project(environment, end, time);
	double scale = (a.s + b.s) * .5;

	img_line(context,
		 aster_vec2(a.x, a.y),
		 aster_vec2(b.x, b.y),
		 colour,
		 (int)fmax(1.0, width * scale + .5));
}

static inline void
addon_poly_projected(AsterContext *context,
		     const AddonEnvironment *environment,
		     const AddonWorldPoint *vertices,
		     int count,
		     AsterColor colour,
		     int fill,
		     int width,
		     double time)
{
	AsterVec2 points[64];

	if (count < 2 || count > 64)
		return;
	for (int i = 0; i < count; ++i) {
		AddonScreenPoint point = addon_project(environment, vertices[i], time);
		points[i] = aster_vec2(point.x, point.y);
	}
	img_polygon(context, points, count, colour, fill, width);
}

#endif
