#include "scene_internal.h"

AsterResult
scene_render_background(AsterContext *context,
			double time,
			const AddonEnvironment *environment)
{
	if (context == NULL || environment == NULL)
		return ASTER_ERROR_ARGUMENT;
	SceneRuntime runtime = {context, environment};
	scene_draw_background(&runtime, time);
	return ASTER_OK;
}

AsterResult
scene_render_foreground(AsterContext *context,
			double time,
			const AddonEnvironment *environment)
{
	if (context == NULL || environment == NULL)
		return ASTER_ERROR_ARGUMENT;
	SceneRuntime runtime = {context, environment};
	scene_draw_foreground(&runtime, time);
	return ASTER_OK;
}
