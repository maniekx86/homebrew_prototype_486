#include <stdint.h>

#define NAN (0.0 / 0.0)
#define INFINITY (1.0 / 0.0)


double pow(double x, double y) {
    double result;
    __asm__ volatile (
        "fyl2x\n\t"            // Compute y*log2(x)
        "fld %%st(0)\n\t"      // Duplicate result
        "frndint\n\t"          // Integer part
        "fsubr %%st(0), %%st(1)\n\t" // Fractional part = original - int
        "fxch\n\t"             // Swap st(0) <-> st(1)
        "f2xm1\n\t"            // 2^fractional - 1
        "fld1\n\t"
        "faddp\n\t"            // 2^fractional
        "fscale\n\t"           // Scale by 2^integer
        "fstp %%st(1)"         // Cleanup stack
        : "=t" (result)
        : "0" (x), "u" (y)
        : "st(1)"
    );
    return result;
}

double tan(double x) {
    double res;
    __asm__ (
        "fptan\n\t"
        "fxch %%st(1)\n\t"
        "fstp %%st(1)"
        : "=t" (res)
        : "0" (x)
    );
    return res;
}

double atan(double x) {
    double res;
    __asm__ (
        "fld1\n\t"
        "fpatan"
        : "=t" (res)
        : "0" (x)
    );
    return res;
}

double atan2(double y, double x) {
    double res;
    __asm__ ("fpatan" : "=t" (res) : "u" (y), "0" (x));
    return res;
}

double exp(double x) {
    double result;
    __asm__ (
        "fldl2e\n\t"
        "fmulp\n\t"
        "fld %%st(0)\n\t"
        "frndint\n\t"
        "fsub %%st(0), %%st(1)\n\t"
        "fxch\n\t"
        "f2xm1\n\t"
        "fld1\n\t"
        "faddp\n\t"
        "fscale\n\t"
        "fstp %%st(1)"
        : "=t" (result)
        : "0" (x)
    );
    return result;
}

double log(double x) {
    double result;
    __asm__ (
        "fld1\n\t"
        "fxch\n\t"
        "fyl2x\n\t"
        "fldln2\n\t"
        "fmulp"
        : "=t" (result)
        : "0" (x)
    );
    return result;
}
double log10(double x) {
    double res;
    __asm__ (
        "fldlg2\n\t"
        "fldl %1\n\t"
        "fyl2x\n\t"
        "fstpl %0"
        : "=m"(res) : "m"(x)
    );
    return res;
}

double floor(double x) {
    uint16_t cw, new_cw;
    double result;
    __asm__ volatile ("fnstcw %0" : "=m" (cw));
    new_cw = (cw & ~0x0C00) | 0x0400;
    __asm__ volatile ("fldcw %0" : : "m" (new_cw));
    __asm__ volatile ("frndint" : "=t" (result) : "0" (x));
    __asm__ volatile ("fldcw %0" : : "m" (cw));
    return result;
}

double ceil(double x) {
    uint16_t cw, new_cw;
    double result;
    __asm__ volatile ("fnstcw %0" : "=m" (cw));
    new_cw = (cw & ~0x0C00) | 0x0800;
    __asm__ volatile ("fldcw %0" : : "m" (new_cw));
    __asm__ volatile ("frndint" : "=t" (result) : "0" (x));
    __asm__ volatile ("fldcw %0" : : "m" (cw));
    return result;
}

double round(double x) {
    uint16_t cw, new_cw;
    double result;
    __asm__ volatile ("fnstcw %0" : "=m" (cw));
    new_cw = (cw & ~0x0C00) | 0x0000; // Round to nearest mode
    __asm__ volatile ("fldcw %0" : : "m" (new_cw));
    __asm__ volatile ("frndint" : "=t" (result) : "0" (x));
    __asm__ volatile ("fldcw %0" : : "m" (cw));
    return result;
}