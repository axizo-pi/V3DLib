#include "random.h"
#include <cstdlib>
#include <ctime>

namespace {

unsigned       s_seed         = 0;
unsigned const s_m            = 6012119;
unsigned       s_frrand_count = 0;

/**
 * Sample random numbers using a linear congruential generator.
 *
 * The goal is have exactly the same random number generator on ruby and C++.
 * Checked for the first million values.
 *
 * Source: https://predictivesciencelab.github.io/data-analytics-se/lecture07/hands-on-07.1.html
 */
unsigned lcg(unsigned x) {
  unsigned const a = 123456;
  unsigned const b = 978564;

  return (a * x + b) % s_m;
}

} // anon namespace


/**
 * @brief Return a random float value between -1.0 and 1.0
 *
 * This uses the standard library `rand()` function.
 *
 * Source: https://stackoverflow.com/questions/686353/random-float-number-generation
 */
float frand() {
  static bool did_init = false;
  if (!did_init) {
    srand (static_cast <unsigned> (time(0)));
    did_init = true;
  }
/*
  // Generate a number from 0.0 to 1.0, inclusive.
  float r = static_cast <float> (rand()) / static_cast <float> (RAND_MAX);

  // Generate a number from 0.0 to some arbitrary float, X
  const float X = 1.0f;
  float r = static_cast <float> (rand()) / (static_cast <float> (((float) RAND_MAX)/X));
*/

  // Generate a number from some arbitrary LO to some arbitrary HI:
  const float LO = -1.0f;
  const float HI =  1.0f;
  float r = LO + static_cast <float> (rand()) /( static_cast <float> (((float) RAND_MAX)/(HI-LO)));

  return r;
}


unsigned rrand() {
  s_seed = lcg(s_seed);
  return s_seed;
}


float frrand() {
  s_frrand_count++;
  unsigned val = rrand();
  return -1.0f + 2.0f*((float) val)/((float) s_m);
}


/**
 * @brief Return the number of times `frrand()` has been called.
 *
 * This is used for debugging.
 */
unsigned frrand_count() {
  return s_frrand_count;
}

