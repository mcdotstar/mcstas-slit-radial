/* slit-radial-multi-lib.h – Core geometry and utility functions for Slit_radial_multi.comp
 *
 * This library extracts testable logic from Slit_radial_multi.comp, making it
 * possible to unit test slit positioning, angle calculations, and intersection logic.
 */

#ifndef SLIT_RADIAL_MULTI_LIB_H
#define SLIT_RADIAL_MULTI_LIB_H

#include <math.h>

#ifndef MCSTAS
struct _struct_particle {
  double x;
  double y;
  double z;
  double vx;
  double vy;
  double vz;
};
typedef struct _struct_particle _class_particle;
#endif /* MCSTAS */

/**\brief Slit configuration: angular positions of multiple slits at fixed radius.
 *
 * Slits are infinitesimally thin openings arranged azimuthally around a cylinder
 * of fixed radius. Each slit is characterized by:
 *   - radius: distance from y-axis to slit opening
 *   - positions: array of angular positions (in radians, atan2(x,z) convention)
 *   - number: count of slits
 *   - slit_width: angular width of each opening (radians)
 *   - height: extent in y direction
 */
typedef struct {
  double radius;
  double height;
  double slit_width;
  int number;
  double* positions;
} srm_slit_config_t;

/* Normalize an angle to [-π, π] range */
double srm_normalize_angle(double angle);

/* Check if an angle falls within a slit opening centered at slit_center
 * with angular width slit_width */
int srm_is_within_slit_opening(double angle, double slit_center, double slit_width);

/* Calculate the angle of a point (x, z) using atan2(x, z) convention */
double srm_calculate_angle(double x, double z);

/* Classify a particle's intersection with a slit configuration:
 *   Returns: slit_index if particle intersects a slit opening (0 to number-1)
 *            -1 if particle does not intersect any opening
 * The particle must intersect the cylinder at radius, with valid y coordinate
 * and be heading outward (towards the cylinder). */
int srm_classify_slit_intersection(const srm_slit_config_t *config, const _class_particle *p);

#endif /* SLIT_RADIAL_MULTI_LIB_H */
