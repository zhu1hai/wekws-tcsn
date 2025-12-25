#include <stdint.h>
#include <vqe/inc/arch.h>

#ifndef __COMMON_MATH_H__
#define __COMMON_MATH_H__

#ifdef __cplusplus
extern "C" {
#endif

#define AE_CLAMP(x,lo,hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))
#define max(a,b)    (((a) > (b)) ? (a) : (b))
#define min(a,b)    (((a) < (b)) ? (a) : (b))

#define AE_PI       3.14159265358979323846f
#define MAX_INT16   (int16_t)0x7FFF
#define MIN_INT16   (int16_t)0x8000
#define AE_ABS(x) ((x) > 0 ? (x) : (-(x)))
#define AE_INT(x) ((int)(x))
#define AE_SIGN(x) ((AE_INT(x) == 0 && (x) < 0) ? "-" : "")
#define AE_MIN(a,b) ((a) < (b) ? (a) : (b))
#define AE_MAX(a,b) ((a) > (b) ? (a) : (b))
#define AE_FRAC(x) ((int)(((x) > 0 ? ((x) - AE_INT(x)) : (AE_INT(x) - (x))) * 1000000))
#define AE_SSAT16(x) AE_CLAMP(x,-32768,32767)
#define AE_SSAT24(x) AE_CLAMP(x,-16777216,16777215)
#define DB2LIN(x) (powf(10.f, (x) / 20.f))

#define EPS (1e-7f)
#define EPS_1 (1e-10f)

int32_t nextpow2(int32_t N);

float exp_approx(float val);

float expint_approx(float x);

float fastexp(float x);

float fastlog(float x);

float fastlog10(float x);

float fastpow2(float p);

float fastlog2(float x);

float fastpow10(float x);

float fastpow(float x, float y);

float fastexp(float x);

short speech_ssat_int16(int in);

spx_word16_t spx_sqrt(spx_word32_t x);

spx_word16_t speex_rand(spx_word16_t std, int32_t *seed);

spx_word16_t spx_atan(spx_word32_t x);

#ifdef __cplusplus
}
#endif

#endif