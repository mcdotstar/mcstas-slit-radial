/* test_slit_radial_multi.c – Unity tests for Slit_radial_multi.comp
 *
 * Tests core geometry functions: angle normalization, slit opening classification,
 * and particle-slit intersection logic.
 */

#include "unity.h"
#include "slit-radial-multi-lib.h"
#include <math.h>
#include <stdlib.h>

void setUp(void)    {}
void tearDown(void) {}

/* ====================================================================
 * srm_normalize_angle – Convert angles to [-π, π] range
 * ==================================================================== */

void test_normalize_angle_in_range(void) {
  double angle = 0.5;
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.5, srm_normalize_angle(angle));
}

void test_normalize_angle_positive_wraparound(void) {
  double angle = 3 * M_PI;
  double result = srm_normalize_angle(angle);
  /* 3π - 2π = π (or -π, they're equivalent) */
  TEST_ASSERT_TRUE(fabs(result - M_PI) < 1e-9 || fabs(result + M_PI) < 1e-9);
}

void test_normalize_angle_negative_wraparound(void) {
  double angle = -3 * M_PI;
  double result = srm_normalize_angle(angle);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, M_PI, result);
}

void test_normalize_angle_at_pi_boundary(void) {
  double angle = M_PI;
  double result = srm_normalize_angle(angle);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, M_PI, result);
}

void test_normalize_angle_near_neg_pi(void) {
  double angle = -M_PI - 0.1;
  double result = srm_normalize_angle(angle);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, M_PI - 0.1, result);
}

/* ====================================================================
 * srm_calculate_angle – Convert (x,z) to angle using atan2(x,z)
 * ==================================================================== */

void test_calculate_angle_positive_z_axis(void) {
  double angle = srm_calculate_angle(0.0, 1.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, 0.0, angle);
}

void test_calculate_angle_positive_x_axis(void) {
  double angle = srm_calculate_angle(1.0, 0.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, M_PI / 2.0, angle);
}

void test_calculate_angle_negative_z_axis(void) {
  double angle = srm_calculate_angle(0.0, -1.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, M_PI, angle);
}

void test_calculate_angle_negative_x_axis(void) {
  double angle = srm_calculate_angle(-1.0, 0.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, -M_PI / 2.0, angle);
}

void test_calculate_angle_45_degrees(void) {
  double angle = srm_calculate_angle(1.0, 1.0);
  TEST_ASSERT_DOUBLE_WITHIN(1e-9, M_PI / 4.0, angle);
}

/* ====================================================================
 * srm_is_within_slit_opening – Check if angle is within opening
 * ==================================================================== */

void test_within_slit_opening_center(void) {
  double angle = 0.5;
  int result = srm_is_within_slit_opening(angle, 0.5, 0.1);
  TEST_ASSERT_EQUAL_INT(1, result);
}

void test_within_slit_opening_near_edge(void) {
  double angle = 0.54;  /* 0.04 from center, within ±0.05 */
  int result = srm_is_within_slit_opening(angle, 0.5, 0.1);
  TEST_ASSERT_EQUAL_INT(1, result);
}

void test_outside_slit_opening(void) {
  double angle = 0.7;   /* 0.2 from center, outside ±0.05 */
  int result = srm_is_within_slit_opening(angle, 0.5, 0.1);
  TEST_ASSERT_EQUAL_INT(0, result);
}

void test_within_slit_opening_wraparound_positive(void) {
  /* Slit at -179°, particle at +179° (distance 2°) within opening of 10° */
  double angle = srm_normalize_angle(179 * M_PI / 180.0);
  double center = srm_normalize_angle(-179 * M_PI / 180.0);
  double width = 10 * M_PI / 180.0;
  int result = srm_is_within_slit_opening(angle, center, width);
  TEST_ASSERT_EQUAL_INT(1, result);
}

void test_outside_slit_opening_wraparound(void) {
  /* Slit at -170°, particle at +170° (distance 20°) outside opening of 10° */
  double angle = srm_normalize_angle(170 * M_PI / 180.0);
  double center = srm_normalize_angle(-170 * M_PI / 180.0);
  double width = 10 * M_PI / 180.0;
  int result = srm_is_within_slit_opening(angle, center, width);
  TEST_ASSERT_EQUAL_INT(0, result);
}

/* ====================================================================
 * srm_classify_slit_intersection – Full particle-slit interaction
 * ==================================================================== */

/* Helper: create a particle */
static _class_particle make_particle(double x, double y, double z,
                                     double vx, double vy, double vz) {
  _class_particle p;
  p.x = x; p.y = y; p.z = z;
  p.vx = vx; p.vy = vy; p.vz = vz;
  return p;
}

/* Helper: create a single-slit configuration */
static srm_slit_config_t make_single_slit(double radius, double slit_angle,
                                          double slit_width, double height) {
  srm_slit_config_t config;
  config.radius = radius;
  config.height = height;
  config.slit_width = slit_width;
  config.number = 1;
  config.positions = malloc(sizeof(double));
  config.positions[0] = slit_angle;
  return config;
}

/* Helper: create multi-slit configuration */
static srm_slit_config_t make_multi_slit(double radius, double *angles, int num_slits,
                                         double slit_width, double height) {
  srm_slit_config_t config;
  config.radius = radius;
  config.height = height;
  config.slit_width = slit_width;
  config.number = num_slits;
  config.positions = malloc(num_slits * sizeof(double));
  for (int i = 0; i < num_slits; ++i) {
    config.positions[i] = angles[i];
  }
  return config;
}

void test_particle_hits_slit_centered_on_z_axis(void) {
  /* Slit at +z axis, particle approaching along +z from below */
  srm_slit_config_t config = make_single_slit(
    1.0,          /* radius 1 m */
    0.0,          /* slit at angle 0 (along +z) */
    0.1,          /* slit width 0.1 rad ≈ 5.7° */
    1.0           /* height 1 m */
  );

  _class_particle p = make_particle(
    0.0, 0.0, 0.5,  /* start at (0, 0, 0.5) */
    0.0, 0.0, 1.0   /* move in +z at 1 m/s */
  );

  int result = srm_classify_slit_intersection(&config, &p);
  TEST_ASSERT_EQUAL_INT(0, result);  /* Should hit slit 0 */
  free(config.positions);
}

void test_particle_misses_slit(void) {
  /* Slit at +z axis, particle passing to the side */
  srm_slit_config_t config = make_single_slit(
    1.0,          /* radius 1 m */
    0.0,          /* slit at angle 0 (along +z) */
    0.05,         /* slit width 0.05 rad ≈ 2.9° */
    1.0           /* height 1 m */
  );

  _class_particle p = make_particle(
    2.0, 0.0, 0.0,  /* start to the side */
    -1.0, 0.0, 0.0  /* move away from origin */
  );

  int result = srm_classify_slit_intersection(&config, &p);
  TEST_ASSERT_EQUAL_INT(-1, result);  /* No slit hit */
  free(config.positions);
}

void test_particle_outside_height_bounds(void) {
  /* Particle passes through at correct angle but outside height bounds */
  srm_slit_config_t config = make_single_slit(
    1.0,          /* radius 1 m */
    0.0,          /* slit at +z */
    0.1,          /* wide slit */
    0.2           /* height only 0.2 m, so ±0.1 m bounds */
  );

  _class_particle p = make_particle(
    0.0, 0.5, 0.5,  /* start at y=0.5, outside ±0.1 bounds */
    0.0, 0.0, 1.0   /* move in +z */
  );

  int result = srm_classify_slit_intersection(&config, &p);
  TEST_ASSERT_EQUAL_INT(-1, result);  /* Outside height */
  free(config.positions);
}

void test_multiple_slits_hits_second(void) {
  /* Two slits at 90° apart */
  double angles[] = {0.0, M_PI / 2.0};
  srm_slit_config_t config = make_multi_slit(
    1.0,          /* radius 1 m */
    angles, 2,    /* two slits */
    0.1,          /* slit width */
    1.0           /* height 1 m */
  );

  /* Particle heading toward +x axis (angle π/2) */
  _class_particle p = make_particle(
    0.5, 0.0, 0.0,  /* start partway along +x */
    1.0, 0.0, 0.0   /* move further in +x */
  );

  int result = srm_classify_slit_intersection(&config, &p);
  TEST_ASSERT_EQUAL_INT(1, result);  /* Should hit slit 1 at π/2 */
  free(config.positions);
}

void test_particle_not_moving_in_xz(void) {
  /* Particle with no x,z velocity (only y) */
  srm_slit_config_t config = make_single_slit(1.0, 0.0, 0.1, 1.0);
  _class_particle p = make_particle(0.0, 0.0, 0.0, 0.0, 1.0, 0.0);
  
  int result = srm_classify_slit_intersection(&config, &p);
  TEST_ASSERT_EQUAL_INT(-1, result);
  free(config.positions);
}

void test_particle_initially_at_cylinder_surface(void) {
  /* Particle already at cylinder surface, moving outward */
  srm_slit_config_t config = make_single_slit(1.0, 0.0, 0.1, 1.0);
  _class_particle p = make_particle(
    0.0, 0.0, 1.0,  /* at cylinder surface */
    0.0, 0.0, 1.0   /* moving further outward */
  );

  int result = srm_classify_slit_intersection(&config, &p);
  TEST_ASSERT_EQUAL_INT(0, result);
  free(config.positions);
}

/* ====================================================================
 * Main
 * ==================================================================== */

int main(void) {
  UNITY_BEGIN();

  /* Angle normalization */
  RUN_TEST(test_normalize_angle_in_range);
  RUN_TEST(test_normalize_angle_positive_wraparound);
  RUN_TEST(test_normalize_angle_negative_wraparound);
  RUN_TEST(test_normalize_angle_at_pi_boundary);
  RUN_TEST(test_normalize_angle_near_neg_pi);

  /* Angle calculation */
  RUN_TEST(test_calculate_angle_positive_z_axis);
  RUN_TEST(test_calculate_angle_positive_x_axis);
  RUN_TEST(test_calculate_angle_negative_z_axis);
  RUN_TEST(test_calculate_angle_negative_x_axis);
  RUN_TEST(test_calculate_angle_45_degrees);

  /* Slit opening classification */
  RUN_TEST(test_within_slit_opening_center);
  RUN_TEST(test_within_slit_opening_near_edge);
  RUN_TEST(test_outside_slit_opening);
  RUN_TEST(test_within_slit_opening_wraparound_positive);
  RUN_TEST(test_outside_slit_opening_wraparound);

  /* Full intersection logic */
  RUN_TEST(test_particle_hits_slit_centered_on_z_axis);
  RUN_TEST(test_particle_misses_slit);
  RUN_TEST(test_particle_outside_height_bounds);
  RUN_TEST(test_multiple_slits_hits_second);
  RUN_TEST(test_particle_not_moving_in_xz);
  RUN_TEST(test_particle_initially_at_cylinder_surface);

  return UNITY_END();
}
