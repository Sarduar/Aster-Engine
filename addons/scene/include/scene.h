#ifndef SCENE_H
#define SCENE_H

#include "addon_environment.h"

#ifdef __cplusplus
extern "C" {
#endif

const AddonEnvironment *scene_default(void);
AsterResult scene_render_background(AsterContext *context,
				    double time,
				    const AddonEnvironment *environment);
AsterResult scene_render_foreground(AsterContext *context,
				    double time,
				    const AddonEnvironment *environment);

#ifdef __cplusplus
}
#endif
#endif
