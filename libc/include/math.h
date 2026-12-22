/*
 * math.h - mathematical functions. A long double is a double.
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_MATH_H
#define COPRO_MATH_H

#define HUGE_VAL (1.0e300 * 1.0e300)
#define INFINITY HUGE_VAL
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923

int isnan(double x);
int isinf(double x);
int isnormal(double x);
#define isfinite(x) (!isnan(x) && !isinf(x))

double acos(double x);
double asin(double x);
double atan(double x);
double atan2(double y, double x);
double ceil(double x);
double copysign(double x, double y);
double cos(double x);
double exp(double x);
double fabs(double x);
double floor(double x);
double fmod(double x, double y);
double frexp(double x, int *exponent);
double ldexp(double x, int n);
double log(double x);
double log10(double x);
double modf(double x, double *whole);
double pow(double x, double y);
double scalbn(double x, int n);
double sin(double x);
double sqrt(double x);
double tan(double x);
double trunc(double x);

long double fabsl(long double x);
long double powl(long double x, long double y);
long double expl(long double x);
long double floorl(long double x);
long double sqrtl(long double x);

#endif
