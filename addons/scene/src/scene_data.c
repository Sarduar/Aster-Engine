#include "scene.h"

#define K(r, g, b) {(r), (g), (b), 255}

static const AddonCityBand environment_city_bands[] = {
	{78, -7600, 198.0, 48, 5200, 1900, 105, 115, 210, 390, 0},
	{44, -4300, 198.0, 52, 2450, 1100, 95, 155, 120, 300, 100},
	{9, -3040, 760.0, 110, 1750, 520, 175, 115, 340, 250, 180}};
static const size_t environment_city_band_count =
	sizeof(environment_city_bands) / sizeof(environment_city_bands[0]);

static const AddonRidgePoint environment_far_hills[] = {{-7600, 0},
							{-6800, 560},
							{-5900, 180},
							{-4900, 820},
							{-3850, 260},
							{-2800, 720},
							{-1750, 210},
							{-650, 660},
							{500, 180},
							{1550, 760},
							{2650, 250},
							{3750, 690},
							{4900, 210},
							{6000, 600},
							{7300, 0}};
static const size_t environment_far_hill_count =
	sizeof(environment_far_hills) / sizeof(environment_far_hills[0]);
static const AddonRidgePoint environment_near_hills[] = {{-6200, 0},
							 {-5300, 310},
							 {-4300, 110},
							 {-3200, 520},
							 {-2100, 170},
							 {-900, 440},
							 {300, 130},
							 {1500, 500},
							 {2700, 170},
							 {3900, 410},
							 {5050, 140},
							 {6200, 360},
							 {7200, 0}};
static const size_t environment_near_hill_count =
	sizeof(environment_near_hills) / sizeof(environment_near_hills[0]);

static const AddonTree environment_trees[] = {{-720, 110, 310, 138, 41},
					      {760, 135, 292, 132, 53},
					      {-1280, 1500, 350, 235, 61},
					      {1320, 1680, 325, 220, 71}};
static const size_t environment_tree_count =
	sizeof(environment_trees) / sizeof(environment_trees[0]);

static const AddonStar environment_stars[] = {
	{-6800, 1800, 7800, 0.50, 1.10, 0.00, K(184, 211, 255)},
	{-6370, 2120, 8220, 0.62, 1.29, 0.43, K(200, 218, 255)},
	{-5940, 2440, 8640, 0.74, 1.48, 0.86, K(230, 236, 255)},
	{-5510, 2760, 9060, 0.86, 1.67, 1.29, K(176, 198, 240)},
	{-5080, 3080, 9480, 0.50, 1.86, 1.72, K(184, 211, 255)},
	{-4650, 3400, 7800, 0.62, 2.05, 2.15, K(200, 218, 255)},
	{-4220, 3720, 8220, 0.74, 2.24, 2.58, K(230, 236, 255)},
	{-3790, 1800, 8640, 0.86, 2.43, 3.01, K(176, 198, 240)},
	{-3360, 2120, 9060, 0.50, 2.62, 3.44, K(184, 211, 255)},
	{-2930, 2440, 9480, 0.62, 1.10, 3.87, K(200, 218, 255)},
	{-2500, 2760, 7800, 0.74, 1.29, 4.30, K(230, 236, 255)},
	{-2070, 3080, 8220, 0.86, 1.48, 4.73, K(176, 198, 240)},
	{-1640, 3400, 8640, 0.50, 1.67, 5.16, K(184, 211, 255)},
	{-1210, 3720, 9060, 0.62, 1.86, 5.59, K(200, 218, 255)},
	{-780, 1800, 9480, 0.74, 2.05, 6.02, K(230, 236, 255)},
	{-350, 2120, 7800, 0.86, 2.24, 6.45, K(176, 198, 240)},
	{80, 2440, 8220, 0.50, 2.43, 6.88, K(184, 211, 255)},
	{510, 2760, 8640, 0.62, 2.62, 7.31, K(200, 218, 255)},
	{940, 3080, 9060, 0.74, 1.10, 7.74, K(230, 236, 255)},
	{1370, 3400, 9480, 0.86, 1.29, 8.17, K(176, 198, 240)},
	{1800, 3720, 7800, 0.50, 1.48, 8.60, K(184, 211, 255)},
	{2230, 1800, 8220, 0.62, 1.67, 9.03, K(200, 218, 255)},
	{2660, 2120, 8640, 0.74, 1.86, 9.46, K(230, 236, 255)},
	{3090, 2440, 9060, 0.86, 2.05, 9.89, K(176, 198, 240)},
	{3520, 2760, 9480, 0.50, 2.24, 10.32, K(184, 211, 255)},
	{3950, 3080, 7800, 0.62, 2.43, 10.75, K(200, 218, 255)},
	{4380, 3400, 8220, 0.74, 2.62, 11.18, K(230, 236, 255)},
	{4810, 3720, 8640, 0.86, 1.10, 11.61, K(176, 198, 240)},
	{5240, 1800, 9060, 0.50, 1.29, 12.04, K(184, 211, 255)},
	{5670, 2120, 9480, 0.62, 1.48, 12.47, K(200, 218, 255)},
	{6100, 2440, 7800, 0.74, 1.67, 12.90, K(230, 236, 255)},
	{6530, 2760, 8220, 0.86, 1.86, 13.33, K(176, 198, 240)},
};
static const size_t environment_star_count =
	sizeof(environment_stars) / sizeof(environment_stars[0]);

static const AddonRidgePoint environment_coastline[] = {{-9800, 10},
							{-7600, 18},
							{-5400, 14},
							{-3600, 24},
							{-1800, 16},
							{0, 20},
							{1800, 18},
							{3600, 24},
							{5400, 14},
							{7600, 18},
							{9800, 10}};
static const size_t environment_coastline_count =
	sizeof(environment_coastline) / sizeof(environment_coastline[0]);

static const AddonRidge environment_ridges[] = {{environment_far_hills,
						 environment_far_hill_count,
						 10500.0,
						 0.0,
						 0.0,
						 0.0,
						 300.0,
						 K(13, 20, 43)},
						{environment_near_hills,
						 environment_near_hill_count,
						 6500.0,
						 9.0,
						 0.08,
						 0.0,
						 100.0,
						 K(8, 14, 32)},
						{environment_coastline,
						 environment_coastline_count,
						 2200.0,
						 2.0,
						 0.18,
						 0.0,
						 160.0,
						 K(5, 10, 23)}};

static const AddonEnvironment scene_default_environment = {
	K(2, 4, 12),
	K(2, 4, 12),
	K(8, 13, 29),
	K(124, 104, 137),
	K(52, 64, 94),
	K(4, 11, 28),
	K(6, 15, 35),
	K(8, 20, 42),
	118.0,
	260.0,
	720.0,
	14000.0,
	environment_stars,
	environment_star_count,
	environment_ridges,
	sizeof(environment_ridges) / sizeof(environment_ridges[0]),
	environment_city_bands,
	environment_city_band_count,
	environment_trees,
	environment_tree_count,
};

const AddonEnvironment *
scene_default(void)
{
	return &scene_default_environment;
}
