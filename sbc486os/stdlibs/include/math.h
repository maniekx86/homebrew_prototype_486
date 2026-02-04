#ifndef _MATH_H
#define _MATH_H

#include <stdint.h>

#define NAN (0.0 / 0.0)
#define INFINITY (1.0 / 0.0)

//inline double sin(double x);
//inline double cos(double x);
double tan(double x);
double atan(double x);
double atan2(double y, double x);

double exp(double x);
double log(double x);
double log10(double x);

double pow(double base, double exponent);
//inline double sqrt(double x);

//inline double fabs(double x);

double floor(double x);
double ceil(double x);
double round(double x);



static inline double sin(double x) {
    double answer;
    __asm__ ("fsin" : "=t"(answer) : "0"(x));
    return answer;
}

static inline double cos(double x) {
    double answer;
    __asm__ ("fcos" : "=t"(answer) : "0"(x));
    return answer;
}

static inline double sqrt(double x) {
    double res;
    // if (x < 0.0) return NAN; 
    __asm__ ("fsqrt" : "=t"(res) : "0"(x));
    return res;
}

static inline double fabs(double x) {
    double answer;
    __asm__ ("fabs" : "=t"(answer) : "0"(x));
    return answer;
}


#endif // _MATH_H