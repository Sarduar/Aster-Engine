#include "scene_internal.h"

static double
catmull_rom(double p0, double p1, double p2, double p3, double u)
{
	double u2 = u * u, u3 = u2 * u;
	return .5 * ((2.0 * p1) + (-p0 + p2) * u +
		     (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * u2 +
		     (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * u3);
}

void
scene_draw_landforms(SceneRuntime *runtime, double t)
{
	SceneWorldPoint p[128];
	size_t ridge_count =
		scene_scene->ridges != NULL ? scene_scene->ridge_count : 0u;

	for (size_t i = 0; i < ridge_count; i++) {
		const AddonRidge *ridge = &scene_scene->ridges[i];
		size_t n = ridge->point_count;

		if (n < 2 || ridge->points == NULL ||
		    n > sizeof(p) / sizeof(p[0]) - 1u)
			continue;

		if (scene_scene->city_band_count == 0 && n <= 21) {
			/* Smooth the lake's distant mountain silhouettes. The
			   old straight joins read as a sawtooth; Catmull-Rom
			   keeps the same control data but creates continuous
			   ridgelines at each perspective layer. */
			size_t out = 0;
			for (size_t j = 0; j + 1 < n; j++) {
				size_t i0 = j == 0 ? j : j - 1;
				size_t i1 = j;
				size_t i2 = j + 1;
				size_t i3 = j + 2 < n ? j + 2 : j + 1;
				for (int step = 0; step < 3; step++) {
					double u = step / 3.0;
					double y0 = ridge->points[i0].y;
					double y1 = ridge->points[i1].y;
					double y2 = ridge->points[i2].y;
					double y3 = ridge->points[i3].y;
					double h =
						catmull_rom(y0, y1, y2, y3, u);
					h = fmax(0.0, h);
					p[out].x = ridge->points[i1].x +
						   (ridge->points[i2].x -
						    ridge->points[i1].x) *
							   u;
					p[out].y =
						h +
						ridge->wobble *
							sin(t * ridge->wobble_speed +
							    ridge->wobble_phase +
							    (double)j * .17 +
							    u * .17);
					p[out].z = ridge->z;
					out++;
				}
			}
			p[out].x = ridge->points[n - 1].x;
			p[out].y = fmax(0.0, ridge->points[n - 1].y);
			p[out].z = ridge->z;
			out++;
			p[out].x = ridge->points[n - 1].x + ridge->tail_x;
			p[out].y = 0.0;
			p[out].z = ridge->z;
			scene_poly_projected(
				runtime, p, (int)out, ridge->fill, 1, 1, t);
		} else {
			for (size_t j = 0; j < n; j++) {
				double wobble = ridge->wobble *
						sin(t * ridge->wobble_speed +
						    ridge->wobble_phase +
						    (double)j * .17);
				p[j].x = ridge->points[j].x;
				p[j].y = ridge->points[j].y + wobble;
				p[j].z = ridge->z;
			}
			p[n].x = ridge->points[n - 1].x + ridge->tail_x;
			p[n].y = 0;
			p[n].z = ridge->z;
			scene_poly_projected(
				runtime, p, (int)n + 1, ridge->fill, 1, 1, t);
		}
	}

	if (scene_scene->city_band_count == 0) {
		/* Screen-space mountain silhouettes make the open lake read as
		   a distant shoreline instead of a flat horizontal strip.  They
		   are deliberately confined to the lake scene; the city scene
		   remains on its original depth-projected terrain path. */
		AsterVec2 far_ridge[] = {
			{-650, 178}, {-650, 157}, {-595, 151}, {-548, 143},
			{-505, 128}, {-466, 138}, {-421, 118}, {-382, 127},
			{-332, 104}, {-284, 119}, {-242, 111}, {-198, 133},
			{-150, 123}, {-102, 145}, {-54, 132},  {-4, 147},
			{45, 126},   {91, 138},	  {142, 110},  {188, 126},
			{235, 116},  {280, 140},  {330, 119},  {376, 135},
			{420, 116},  {465, 132},  {513, 120},  {560, 145},
			{608, 153},  {650, 164},  {650, 180}};
		AsterVec2 near_ridge[] = {
			{-650, 180}, {-650, 169}, {-590, 167}, {-530, 163},
			{-470, 159}, {-408, 164}, {-346, 155}, {-282, 160},
			{-220, 151}, {-156, 158}, {-92, 153},  {-28, 160},
			{38, 151},   {102, 157},  {168, 149},  {232, 157},
			{296, 151},  {360, 160},  {424, 154},  {490, 164},
			{555, 161},  {612, 170},  {650, 174}};
		img_polygon(far_ridge,
			    (int)(sizeof(far_ridge) / sizeof(far_ridge[0])),
			    aster_rgba(13, 24, 43, 238),
			    1,
			    1);
		img_polygon(near_ridge,
			    (int)(sizeof(near_ridge) / sizeof(near_ridge[0])),
			    aster_rgba(5, 12, 25, 248),
			    1,
			    1);
		img_line(aster_vec2(-650, 158),
			 aster_vec2(-595, 151),
			 aster_rgba(92, 113, 143, 28),
			 1);
		img_line(aster_vec2(-505, 128),
			 aster_vec2(-466, 138),
			 aster_rgba(92, 113, 143, 28),
			 1);
		img_line(aster_vec2(-332, 104),
			 aster_vec2(-284, 119),
			 aster_rgba(92, 113, 143, 28),
			 1);
		img_line(aster_vec2(142, 110),
			 aster_vec2(188, 126),
			 aster_rgba(92, 113, 143, 28),
			 1);
		img_line(aster_vec2(420, 116),
			 aster_vec2(465, 132),
			 aster_rgba(92, 113, 143, 28),
			 1);
	}
}
