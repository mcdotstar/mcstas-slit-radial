/* Stub implementation for particle_getvar_void used by slit tests */

#include "particle_stub.h"
#include <string.h>

void * particle_getvar_void(_class_particle *p, char *name, int *success){
#ifndef OPENACC
#define str_comp strcmp
#else
#include <string.h>
#endif
    int s=1;
    void* rval=0;
    if (!str_comp("t", name)){rval=(void * ) & (p->t);s=0;}
    if (!str_comp("p", name)){rval=(void * ) & (p->p);s=0;}
    if (!str_comp("x", name)){rval=(void * ) & (p->x);s=0;}
    if (!str_comp("y", name)){rval=(void * ) & (p->y);s=0;}
    if (!str_comp("z", name)){rval=(void * ) & (p->z);s=0;}
    if (!str_comp("vx", name)){rval=(void * ) & (p->vx);s=0;}
    if (!str_comp("vy", name)){rval=(void * ) & (p->vy);s=0;}
    if (!str_comp("vz", name)){rval=(void * ) & (p->vz);s=0;}
    if (success!=0x0) {*success=s;}
    return rval;
}
