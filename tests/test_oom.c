#include "aster.h"
#include "aster_out.h"
#include "test_allocator.h"
#include <stdio.h>

static int
check_context_allocation_failure(void)
{
	AsterContext *context = (AsterContext *)1;
	AsterResult result;

	aster_test_allocator_fail_after(0u);
	result = aster_context_create_ex(NULL, &context);
	aster_test_allocator_disable_failures();

	return result == ASTER_ERROR_MEMORY && context == NULL;
}

static int
check_output_allocation_failure(size_t fail_after)
{
	AsterOutputConfig config =
		aster_output_config_make(ASTER_OUTPUT_GIF, "oom-test.gif", 25);
	AsterOutput *output = (AsterOutput *)1;
	AsterResult result;

	aster_test_allocator_fail_after(fail_after);
	result = aster_output_create_ex(&config, 16u, 16u, &output);
	aster_test_allocator_disable_failures();

	if (output != NULL)
		aster_output_destroy(output);
	return result == ASTER_ERROR_MEMORY && output == NULL;
}

static AsterResult
add_many_particles(AsterContext *context,
		   AsterFrame *frame,
		   double time,
		   void *userdata)
{
	(void)context;
	(void)time;
	(void)userdata;
	for (size_t i = 0u; i < 257u; ++i) {
		AsterParticle particle = aster_particle_make(
			(double)i, 0.0, 10.0, 1.0, aster_rgb(255, 255, 255));
		AsterResult result = aster_particle(frame, particle);
		if (result != ASTER_OK)
			return result;
	}
	return ASTER_OK;
}

static AsterResult
accept_frame(const AsterImageView *image, void *userdata)
{
	(void)image;
	(void)userdata;
	return ASTER_OK;
}

static int
check_render_allocation_failure(size_t fail_after)
{
	AsterConfig config = aster_default_config();
	AsterResult result;
	size_t baseline = aster_test_allocator_live_blocks();

	aster_config_set_resolution(&config, 8u, 8u);
	aster_config_set_fps(&config, 1);
	aster_config_set_duration(&config, 1.0);
	aster_test_allocator_fail_after(fail_after);
	result = aster_render_frames(
		&config, add_many_particles, NULL, accept_frame, NULL);
	aster_test_allocator_disable_failures();

	return result == ASTER_ERROR_MEMORY &&
	       aster_test_allocator_live_blocks() == baseline;
}

int
main(void)
{
	size_t baseline = aster_test_allocator_live_blocks();

	if (!check_context_allocation_failure()) {
		fputs("OOM test failed: context allocation\n", stderr);
		return 1;
	}
	if (!check_output_allocation_failure(0u)) {
		fputs("OOM test failed: output object allocation\n", stderr);
		return 1;
	}
	if (!check_output_allocation_failure(1u)) {
		fputs("OOM test failed: output path allocation\n", stderr);
		return 1;
	}
	if (!check_output_allocation_failure(2u)) {
		fputs("OOM test failed: GIF workspace allocation\n", stderr);
		return 1;
	}
	for (size_t fail_after = 0u; fail_after < 5u; ++fail_after) {
		if (!check_render_allocation_failure(fail_after)) {
			fprintf(stderr,
				"OOM test failed: render allocation %zu\n",
				fail_after);
			return 1;
		}
	}
	if (aster_test_allocator_live_blocks() != baseline) {
		fputs("OOM test failed: allocation cleanup leak\n", stderr);
		return 1;
	}

	puts("Aster Engine Only allocation-failure tests: PASS");
	return 0;
}
