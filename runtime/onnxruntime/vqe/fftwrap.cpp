/* Copyright (C) 2005-2006 Jean-Marc Valin 
   File: fftwrap.c

   Wrapper for various FFTs 

   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:
   
   - Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
   
   - Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.
   
   - Neither the name of the Xiph.org Foundation nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.
   
   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
   ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
   LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
   A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR
   CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
   EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
   PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
   PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
   LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
   NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
   SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

*/

#include "vqe/inc/config.h"
#include <stdbool.h>
#include <stdio.h>
#include "vqe/inc/arch.h"
//#include "os_support.h"
#include "vqe/inc/fftwrap.h"
//#include "ae_common.h"
#include "vqe/inc/speech_memory.h"

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x)/sizeof(x[0]))
#endif

#define MAX_FFT_SIZE 512

#define FFT_NUM_MAX 10

struct fft_config {
	void *fft_impl_config;
	int N;
	int refs;
	enum FFToptimization opt;
};

struct fft_config *fft_table[FFT_NUM_MAX];
int fft_idx_max = 0;

void add_to_table(struct fft_config *table)
{
	if (fft_idx_max >= FFT_NUM_MAX)
		printf("Cannot support so many fft.\n");

	fft_table[fft_idx_max] = table;
	fft_idx_max++;
}

static bool isKissFftEnable(int size)
{
#if defined(USE_KISS_FFT)
	return true;
#else
	return false;
#endif
}

#ifdef USE_KISS_FFT

#include "vqe/inc/kiss_fftr.h"
#include "vqe/inc/kiss_fft.h"

struct kiss_config {
	kiss_fftr_cfg forward;
	kiss_fftr_cfg backward;
	int N;
};

void * FLASH_TEXT_LOC spx_kiss_fft_init(int size)
{
	struct kiss_config *table;
	table = (struct kiss_config*)speech_calloc(1, sizeof(struct kiss_config));
	table->forward = kiss_fftr_alloc(size, 0, NULL, NULL);
	table->backward = kiss_fftr_alloc(size, 1, NULL, NULL);
	table->N = size;
	return table;
}

void spx_kiss_fft_destroy(void *table)
{
	struct kiss_config *t = (struct kiss_config *)table;
	free(t->forward);
	free(t->backward);
	free(table);
}

void spx_kiss_fft(void *table, spx_word16_t *in, spx_word16_t *out)
{
	int i;
	float scale;
	struct kiss_config *t = (struct kiss_config *)table;
	scale = 1. / t->N;
	kiss_fftr2(t->forward, in, out);
	for (i = 0; i < t->N; i++)
		out[i] *= scale;
}

void spx_kiss_ifft(void *table, spx_word16_t *in, spx_word16_t *out)
{
	struct kiss_config *t = (struct kiss_config *)table;
	kiss_fftri2(t->backward, in, out);
}
#endif

void *fft_create(int size, enum FFToptimization opt)
{
	struct fft_config *table = (struct fft_config *)speech_calloc(1, sizeof(struct fft_config));
	void *fft_impl_config = NULL;

	fft_impl_config = spx_kiss_fft_init(size);

	table->fft_impl_config = fft_impl_config;
	table->N = size;
	table->refs = 1;
	table->opt = opt;

	add_to_table(table);

	return table;
}

static enum FFToptimization get_best_opt(int size, enum FFToptimization opt)
{
	if (isKissFftEnable(size)) {
		opt = OPT_GENERAL_KISS_FFT;
	}

	return opt;
}

void *spx_fft_init_opt(int size, enum FFToptimization opt)
{
	opt = get_best_opt(size, opt);

	for (int i = 0; i < fft_idx_max; i++) {
		struct fft_config *t = fft_table[i];
		if (size == t->N && opt == t->opt) {
			t->refs += 1;
			printf("fft matched: %d, opt: %d\n", t->N, opt);
			return t;
		}
	}

	printf("fft not found, create new, size %d, opt: %d, fft num: %d\n", size, opt, fft_idx_max + 1);
	return fft_create(size, opt);
}

void *spx_fft_init(int size)
{
#ifdef FIXED_POINT
	return spx_fft_init_opt(size, OPT_FIXED_AUTO);
#else
	return spx_fft_init_opt(size, OPT_FLOAT_AUTO);
#endif
}

void fft_destroy(void *table)
{
	struct fft_config *t = (struct fft_config *)table;

	spx_kiss_fft_destroy(t->fft_impl_config);

	free(t);

	fft_idx_max--;
}

void spx_fft_destroy(void *table)
{
	struct fft_config *t = (struct fft_config *)table;

	t->refs = t->refs - 1;
	if (t->refs == 0) {
		printf("fft destroy, size: %d, opt: %d, fft num: %d\n", t->N, t->opt, fft_idx_max - 1);
		fft_destroy(t);
	}
}

void spx_fft(void *table, void *in, void *out)
{
	struct fft_config *t = (struct fft_config *)table;
		
	spx_kiss_fft(t->fft_impl_config, (spx_word16_t *)in, (spx_word16_t *)out);
}

void spx_ifft(void *table, void *in, void *out)
{
	struct fft_config *t = (struct fft_config *)table;
		
	spx_kiss_ifft(t->fft_impl_config, (spx_word16_t *)in, (spx_word16_t *)out);
}

void spx_fft_float(void *table, float *in, float *out)
{
	spx_fft(table, in, out);
}
void spx_ifft_float(void *table, float *in, float *out)
{
	spx_ifft(table, in, out);
}
