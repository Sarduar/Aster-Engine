#include "aster.h"
#include "scene.h"
#include "test_assert.h"
#include <stdint.h>

static AsterResult
render_background(AsterContext *context,
		  AsterFrame *frame,
		  double t,
		  void *userdata)
{
	(void)frame;
	return scene_render_background(
		context, t, (const AddonEnvironment *)userdata);
}

int
main(void)
{
	AsterConfig config = aster_default_config();
	AddonRidgePoint points[2] = {{0.0, 0.0}, {1.0, 1.0}};
	AddonRidge ridges[3] = {{0}};
	AddonEnvironment scene = {0};

	ridges[0].points = points;
	ridges[0].point_count = SIZE_MAX;
	ridges[1].point_count = 128u;
	ridges[2].point_count = 2u;
	scene.ridges = ridges;
	scene.ridge_count = 3u;
	config.width = 32u;
	config.height = 32u;
	config.frame_count = 1u;
	assert(aster_render(&config, render_background, &scene) == ASTER_OK);

	scene.ridges = NULL;
	assert(aster_render(&config, render_background, &scene) == ASTER_OK);
	return 0;
}
