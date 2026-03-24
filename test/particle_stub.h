/* Stub for McStas particle type (_class_particle) used in testing
 * slit_radial_multi_lib.c outside of the McStas runtime environment.
 */

#ifndef PARTICLE_STUB_H
#define PARTICLE_STUB_H

#ifndef MCSTAS

typedef struct {
    double x;
    double y;
    double z;
    double vx;
    double vy;
    double vz;
    double t;
    double p;
} _class_particle;

void * particle_getvar_void(_class_particle * p, char * name, int *success);

#endif /* MCSTAS */
#endif /* PARTICLE_STUB_H */
