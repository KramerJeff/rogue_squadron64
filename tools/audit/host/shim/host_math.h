/* Force-included (-include) into game files that call C math functions the game headers do not declare.
 *
 * math_vec_trig.c calls fabs() with no prototype in scope: under gnu89 that is an implicit declaration returning
 * int, which would truncate the result on the host. The SN compiler treats fabs as a builtin, so this prototype
 * gives the host the same double fabs(double) the game gets. sinf, cosf and sqrtf are declared by PR/gu.h. */
#ifndef RS64_HOST_MATH_H
#define RS64_HOST_MATH_H
double fabs(double);
#endif
