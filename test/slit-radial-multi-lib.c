/* slit-radial-multi-lib.c – Implementation of core slit geometry functions
 *
 * Extracted testable logic from Slit_radial_multi.comp
 */

#include "slit-radial-multi-lib.h"
#include <stdio.h>
#include <stdlib.h>

/* Normalize an angle to [-π, π] range */
double srm_normalize_angle(double angle) {
  while (angle > M_PI) angle -= 2 * M_PI;
  while (angle <= -M_PI) angle += 2 * M_PI;
  return angle;
}

/* Check if an angle falls within a slit opening.
 * The opening is centered at slit_center with angular width slit_width.
 * This accounts for wraparound at ±π. */
int srm_is_within_slit_opening(double angle, double slit_center, double slit_width) {
  /* Normalize both angles and the half-width */
  double a = srm_normalize_angle(angle);
  double s = srm_normalize_angle(slit_center);
  double half_width = slit_width / 2.0;

  /* Calculate the angular distance from slit center */
  double delta = srm_normalize_angle(a - s);

  /* Check if within half-width (accounting for wraparound) */
  return (delta >= -half_width && delta <= half_width);
}

/* Calculate the angle of a point (x, z) using atan2(x, z) convention */
double srm_calculate_angle(double x, double z) {
  return atan2(x, z);
}

/* Classify a particle's intersection with a slit configuration.
 *
 * The component logic:
 *   1. Intersect cylinder at given radius and height
 *   2. Check if exit point (tout) is within height bounds
 *   3. Calculate angle at exit point
 *   4. Check which slit opening (if any) contains this angle
 *
 * Returns: index of slit that was hit (0 to config->number-1), or -1 if none
 */
int srm_classify_slit_intersection(const srm_slit_config_t *config, const _class_particle *p) {
  if (!config || !p || !config->positions) {
    return -1;
  }

  /* Simple cylinder intersection: particle travels from (x,y,z) with velocity (vx,vy,vz)
   * Intersection with cylinder of given radius.
   *
   * We're looking for when x^2 + z^2 = r^2 along the trajectory.
   * x(t) = x0 + vx*t,  z(t) = z0 + vz*t
   * (x0 + vx*t)^2 + (z0 + vz*t)^2 = r^2
   *
   * Let a = vx^2 + vz^2,  b = 2(x0*vx + z0*vz),  c = x0^2 + z0^2 - r^2
   * Solve: a*t^2 + b*t + c = 0
   */

  double r2 = config->radius * config->radius;
  double a = p->vx * p->vx + p->vz * p->vz;
  
  if (a < 1e-10) {
    /* Particle not moving in x-z plane */
    return -1;
  }

  double b = 2.0 * (p->x * p->vx + p->z * p->vz);
  double c = p->x * p->x + p->z * p->z - r2;

  double discriminant = b * b - 4 * a * c;
  if (discriminant < 0) {
    /* No intersection */
    return -1;
  }

  double sqrt_disc = sqrt(discriminant);
  double t1 = (-b - sqrt_disc) / (2.0 * a);
  double t2 = (-b + sqrt_disc) / (2.0 * a);

  /* We want the exit time (larger positive time) */
  double t_out = t2;
  if (t_out < 0 || (t1 > 0 && t1 < t_out)) {
    t_out = t1;
  }

  /* Check if t_out is positive (future) */
  if (t_out < 0) {
    return -1;
  }

  /* Check y coordinate at intersection */
  double y_at_intersection = p->y + t_out * p->vy;
  if (fabs(y_at_intersection) > config->height / 2.0) {
    /* Outside height bounds */
    return -1;
  }

  /* Calculate angle at intersection point */
  double x_at_intersection = p->x + t_out * p->vx;
  double z_at_intersection = p->z + t_out * p->vz;
  double angle = srm_calculate_angle(x_at_intersection, z_at_intersection);

  /* Check which slit (if any) contains this angle */
  for (int i = 0; i < config->number; ++i) {
    if (srm_is_within_slit_opening(angle, config->positions[i], config->slit_width)) {
      return i;
    }
  }

  return -1;
}
