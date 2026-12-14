#ifndef _V3DLIB_GRAVITY_DEFAULTS_H
#define _V3DLIB_GRAVITY_DEFAULTS_H

float const IMG_CONVERSION_FACTOR = 2.5e13f;

const int     N_PLANETS  = 9;                    // Also includes the sun, pluto missing
double const  day_s      = 86400;                // One day in seconds
extern double t_end;                             // End time for calculation. Default: 250 years.
double const  BIG_G      = 6.67e-11;             // gravitational constant, (m^3⋅kg^−1⋅s^−2)

int const BATCH_STEPS_VC4 = 1;                   // vc4 always uses 1
int const BATCH_STEPS     = 2;                   // v3d and scalar

void set_num_years(int val);

#endif //  _V3DLIB_GRAVITY_DEFAULTS_H
