#include "aster.h"
#include "scene.h"
#include "fireworks.h"

#include "test_assert.h"

struct TestShow {
	AddonEnvironment environment;
};

static AsterResult
render_show(AsterContext *context,
	    AsterFrame *frame,
	    double time,
	    void *userdata)
{
	const struct TestShow *show = (const struct TestShow *)userdata;
	AsterResult result;
	(void)frame;

	result = scene_render_background(context, time, &show->environment);
	if (result != ASTER_OK)
		return result;
	static const FireworksConfig empty_fireworks = {NULL, 0u, NULL, 0u};
	result = fireworks_render(
		context, time, &show->environment, &empty_fireworks);
	if (result != ASTER_OK)
		return result;
	return scene_render_foreground(context, time, &show->environment);
}

int
main(void)
{
	AsterConfig config = aster_config_make(64u, 48u, 24, 1.0);
	struct TestShow first = {*scene_default()};
	struct TestShow second = {*scene_default()};

	first.environment.horizon = 90.0;
	first.environment.focal = 640.0;
	second.environment.horizon = 170.0;
	second.environment.focal = 1280.0;

	assert(aster_render(&config, render_show, &first) == ASTER_OK);
	assert(aster_render(&config, render_show, &second) == ASTER_OK);
	assert(aster_render(&config, render_show, &first) == ASTER_OK);
	return 0;
}
