#include "aster.h"
#include "scene.h"

#include "test_assert.h"

static AsterResult
render_scene(AsterContext *context,
	     AsterFrame *frame,
	     double time,
	     void *userdata)
{
	const AddonEnvironment *environment =
		(const AddonEnvironment *)userdata;
	AsterResult result;
	(void)frame;

	result = scene_render_background(context, time, environment);
	if (result != ASTER_OK)
		return result;
	return scene_render_foreground(context, time, environment);
}

int
main(void)
{
	AsterConfig config = aster_default_config();
	const AddonEnvironment *environment = scene_default();

	assert(environment != NULL);
	config.width = 48u;
	config.height = 32u;
	config.frame_count = 1u;
	assert(aster_render(&config, render_scene, (void *)environment) ==
	       ASTER_OK);
	assert(scene_render_background(NULL, 0.0, environment) ==
	       ASTER_ERROR_ARGUMENT);
	return 0;
}
