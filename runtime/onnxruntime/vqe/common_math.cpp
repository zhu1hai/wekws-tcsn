#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <vqe/inc/common_math.h>
#include <vqe/inc/arch.h>


int32_t nextpow2(int32_t N)
{
	int32_t i = 1;
	while (1) {
		i <<= 1;
		if (i >= N)
			return i;
	}
}

float exp_approx(float val) 
{
	/* Workaround a lack of optimization in gcc */
	float exp_cst1 = 2139095040.f;
	float exp_cst2 = 0.f;
	float exp_out;

	union { 
		int32_t i; 
		float f; 
	} xu, xu2;
	float val2, val3, val4, b;
	int32_t val4i;
	val2 = 12102203.1615614f * val + 1065353216.f;
	val3 = val2 < exp_cst1 ? val2 : exp_cst1;
	val4 = val3 > exp_cst2 ? val3 : exp_cst2;
	val4i = (int32_t)val4;
	xu.i = val4i & 0x7F800000;
	xu2.i = (val4i & 0x7FFFFF) | 0x3F800000;
	b = xu2.f;

	/* Generated in Sollya with:
	> f=remez(1-x*exp(-(x-1)*log(2)),
	[|(x-1)*(x-2), (x-1)*(x-2)*x, (x-1)*(x-2)*x*x|],
	[1.000001,1.999999], exp(-(x-1)*log(2)));
	> plot(exp((x-1)*log(2))/(f+x)-1, [1,2]);
	> f+x;
	*/
	
	exp_out = xu.f * (0.509871020343597804469416f + b * (0.312146713032169896138863f + b *
			(0.166617139319965966118107f + b * (-2.19061993049215080032874e-3f + b *
			1.3555747234758484073940937e-2f))));

	return exp_out;
}

float expint_approx(float x)
{
	if (x <= 0) {
		printf("expint_approx input must be postive, but is %s%d.%d\n", AE_SIGN(x), AE_INT(x), AE_FRAC(x));
		exit(1);
	}

	float e;
	if (x < 1.f) {
		// Uses the log() plus a polynomial for small values of x.
		e = -fastlog(x) - 0.57721566f + x * (0.99999193f
			- x * (0.24991055f - x * (0.05519968f
				- x * (0.00976004f - x * 0.00107857f))));
	}
	else if (x < 13) {
		// Uses a ratio of polynomials for larger values of x.
		e = fastexp(-x)* (0.250621f + x * (2.334733f + x)) /
			((1.681534f + x * (3.330657f + x))*x);
	}
	else {
		// expint(13) = 1.6219e-07f, almost zeros
		e = 1.6219e-07f;
	}

	return e;
}

float fastpow2(float p)
{
	float offset = (p < 0) ? 1.0f : 0.0f;
	float clipp = (p < -126) ? -126.0f : p;
	int w = (int)clipp;
	float z = clipp - w + offset;
	union { 
		uint32_t i; 
		float f; 
	} v = { uint32_t((1 << 23) * (clipp + 121.2740575f + 27.7280233f / (4.84252568f - z) - 1.49012907f * z)) };

	return v.f;
}

float fastlog2(float x)
{
	union { 
		float f; 
		uint32_t i; 
	} vx = { x };
	union { 
		uint32_t i; 
		float f; 
	} mx = { (vx.i & 0x007FFFFF) | 0x3f000000 };
	float y = (float)vx.i;
	y *= 1.1920928955078125e-7f;

	return y - 124.22551499f
		- 1.498030302f * mx.f
		- 1.72587999f / (0.3520887068f + mx.f);
}

// e^x = 2^(log2(e)*x)
float fastexp(float x)
{
	return fastpow2(1.4426950f * x);
}

// log(x) = log(2) * log2(x)
float fastlog(float x)
{
	return 0.6931472f * fastlog2(x);
}

// log10(x) = log10(2) * log2(x)
float fastlog10(float x)
{
	return 0.3010300f * fastlog2(x);
}

// 10^x = 2^(log2(10)*x)
float fastpow10(float x)
{
	return fastpow2(3.3219281f * x);
}

// NOTE: x > 0
// x^y = 2^(y*log2(x))
float fastpow(float x, float y)
{
	return fastpow2(y * fastlog2(x));
}

short speech_ssat_int16(int in)
{
	short out;

	if (in > MAX_INT16) {
		in = MAX_INT16;
	} else if (in < MIN_INT16) {
		in = MIN_INT16;
	}
	out = (short)in;
	return out;
}

static inline int16_t spx_ilog4(uint32_t x)
{
	int r = 0;
	if (x >= (int32_t)65536) {
		x >>= 16;
		r += 8;
	}
	if (x >= 256) {
		x >>= 8;
		r += 4;
	}
	if (x >= 16) {
		x >>= 4;
		r += 2;
	}
	if (x >= 4) {
		r += 1;
	}
	return r;
}

static inline int16_t spx_ilog2(uint32_t x)
{
	int r = 0;
	if (x >= (int32_t)65536) {
		x >>= 16;
		r += 16;
	}
	if (x >= 256) {
		x >>= 8;
		r += 8;
	}
	if (x >= 16) {
		x >>= 4;
		r += 4;
	}
	if (x >= 4) {
		x >>= 2;
		r += 2;
	}
	if (x >= 2) {
		r += 1;
	}
	return r;
}

/** Generate a pseudo-random number */
spx_word16_t speex_rand(spx_word16_t std, int32_t *seed)
{
	spx_word32_t res;
	*seed = 1664525 * *seed + 1013904223;
	res = MULT16_16(EXTRACT16(SHR32(*seed, 16)), std);
	return EXTRACT16(PSHR32(SUB32(res, SHR32(res, 3)), 14));
}

/* sqrt(x) ~= 0.22178 + 1.29227*x - 0.77070*x^2 + 0.25659*x^3 (for .25 < x < 1) */
#define C0 3634
#define C1 21173
#define C2 -12627
#define C3 4204

spx_word16_t spx_sqrt(spx_word32_t x)
{
	int k;
	spx_word32_t rt;
	k = spx_ilog4(x) - 6;
	x = VSHR32(x, (k << 1));
	rt = ADD16(C0, MULT16_16_Q14(x, ADD16(C1, MULT16_16_Q14(x, ADD16(C2, MULT16_16_Q14(x, (C3)))))));
	rt = VSHR32(rt, 7 - k);
	return rt;
}

#undef C0
#undef C1
#undef C2
#undef C3

#define M1 32767
#define M2 -21
#define M3 -11943
#define M4 4936

static inline spx_word16_t spx_atan01(spx_word16_t x)
{
	return MULT16_16_P15(x, ADD32(M1, MULT16_16_P15(x, ADD32(M2, MULT16_16_P15(x, ADD32(M3, MULT16_16_P15(M4, x)))))));
}

#undef M1
#undef M2
#undef M3
#undef M4

/* Input in Q15, output in Q14 */
spx_word16_t spx_atan(spx_word32_t x)
{
	spx_word16_t x_out;
	if (x <= MAX_INT16) {
		return SHR16(spx_atan01(x), 1);
	} else {
		int e = spx_ilog2(x);
		if (e >= 29)
			return 25736;
		x = DIV32_16(SHL32(EXTEND32(32767), 29 - e), EXTRACT16(SHR32(x, e - 14)));
		x_out = SUB16(25736, SHR16(spx_atan01(x), 1));
		return x_out;
	}
}

