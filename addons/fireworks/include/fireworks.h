#ifndef FIREWORKS_H
#define FIREWORKS_H

#include "addon_environment.h"
#include "aster.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
	FIREWORKS_KIND_CHRYSANTHEMUM = 0,
	FIREWORKS_KIND_PEONY = 1,
	FIREWORKS_KIND_RING = 2,
	FIREWORKS_KIND_WILLOW = 3,
	FIREWORKS_KIND_PALM = 4,
	FIREWORKS_KIND_CROSSETTE = 5,
	FIREWORKS_KIND_BROCADE = 6,
	FIREWORKS_KIND_DAHLIA = 7
} FireworksKind;

typedef struct {
	double launch;
	double flight;
	double x;
	double y;
	double radius;
	double life;
	double depth;
	FireworksKind kind;
	int count;
	AsterColor hot;
	AsterColor main;
	AsterColor accent;
} Firework;

typedef struct {
	const Firework *fireworks;
	size_t fireworks_count;
	const double *lanes;
	size_t lane_count;
} FireworksConfig;

AsterResult fireworks_render(AsterContext *context,
			     double time,
			     const AddonEnvironment *environment,
			     const FireworksConfig *config);

#ifdef __cplusplus
}
#endif

#endif
