#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vqe/inc/imcra_omlsa_ns.h>
#include <vqe/inc/speech_memory.h>
#include <vqe/inc/common_math.h>
#include <vqe/inc/fftwrap.h>
#include <vqe/inc/speech_win.h>
#include <vqe/inc/config.h>

#define alphaEta 0.92f
#define alphaS 0.9f
#define alphaD 0.85f
#define beta 2.0f
#define gamma0 4.6f
#define gamma1 3.0f
#define zeta 1.67f
#define Bmin 1.66f
#define Vwin 15
#define Nwin 2
#define gammaPro 0.998f
#define betaPro 0.96f

#ifdef MUSIC_NOISE_DENOISE
#define betaCep 0.8f
#define kLow 3
#endif

int32_t speech_ns3_set_config(speechNs3State *st, const speechNs3Config *cfg) {
	int32_t N;
	N = st->nfft;

	st->bypass = cfg->bypass;
	st->eta_min = powf(10, cfg->denoise_dB / 10);
	st->G_f = powf(st->eta_min, 0.5);
#ifdef MUSIC_NOISE_DENOISE
	st->thd_pitch = cfg->thd_pitch;
#endif

	st->count = 0;
	st->window = (float *)get_conj_win_f32(st->frame_size);

	for (int32_t i = 0; i < st->frame_size; i++) {
		st->inbuf[i] = 0;
		st->outbuf[i] = 0;
	}

	return 0;
}

speechNs3State *speech_ns3_create(int32_t sample_rate, int32_t frame_size, const speechNs3Config *cfg)
{
	speechNs3State *st = (speechNs3State *)speech_calloc(1, sizeof(speechNs3State));
	int32_t N;
	printf("[%s] start...\n", __func__);

	st->sample_rate = sample_rate;
	st->frame_size = frame_size;
	st->nfft = nextpow2(frame_size) * 2;
	st->ps_size = st->nfft / 2 + 1;
	N = st->nfft;
	st->frame = (float *)speech_calloc(N, sizeof(float));
	st->ft = (float *)speech_calloc(N, sizeof(float));
	st->Gn = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->ps = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->lambda_d = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->sMint = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->sMin = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->psSmt = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->psSm = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->lastSmt = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->lastSm = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->eta2term = (float *)speech_calloc(st->ps_size, sizeof(float));
#ifdef MUSIC_NOISE_DENOISE
	st->GnCep = (float *)speech_calloc(N, sizeof(float));
	st->psf = (float *)speech_calloc(N, sizeof(float));
#else
	st->psf = (float *)speech_calloc(st->ps_size, sizeof(float));
#endif

	st->inbuf = (int16_t *)speech_calloc(st->frame_size, sizeof(int16_t));
	st->outbuf = (float *)speech_calloc(st->frame_size, sizeof(float));
	st->fft_lookup = spx_fft_init_opt(N, OPT_FLOAT_AUTO);

	speech_ns3_set_config(st, cfg);

	return st;
}

static void analysis_frame(speechNs3State *st, int16_t *x)
{
	int32_t i;
	int32_t N = st->nfft;
	float *ps = st->ps;

	/* update input buf */
	for (i = 0; i < st->frame_size; i++) {
		st->frame[i] = st->inbuf[i];
		st->frame[i + st->frame_size] = x[i];
		st->inbuf[i] = x[i];
	}

	/* windowing */
	for (i = 0; i < st->frame_size * 2; i++) {
		st->frame[i] = st->frame[i] * st->window[i];
	}

	for (i = st->frame_size * 2; i < N; i++) {
		st->frame[i] = 0;
	}

	/* Perform FFT */
	spx_fft_float(st->fft_lookup, st->frame, st->ft);
	/* Power spectrum */
	ps[0] = st->ft[0] * st->ft[0];
	for (i = 1; i < N / 2; i++) {
		ps[i] = (st->ft[2 * i - 1] * st->ft[2 * i - 1] + st->ft[2 * i] * st->ft[2 * i]);
	}
	ps[N / 2] = st->ft[N - 1] * st->ft[N - 1];
}

int32_t speech_ns3_process(speechNs3State *st, int16_t *pcm_buf, int32_t pcm_len)
{
	if (st->frame_size != pcm_len) {
		printf("[%s] error! frame_size(%d) != pcm_len(%d)\n", __func__, st->frame_size, pcm_len);
		exit(1);
	}

	if (st->bypass) {
		return 0;
	}

	int32_t i;
	int32_t N = st->nfft;
	float eta, v, gamma_min, zeta_min, gamma, phat, GH1, tmp;

	analysis_frame(st, pcm_buf);

	// Frequency domain smoothing
	st->psf[0] = st->ps[0] * 0.5f + st->ps[1] * 0.25f;
	st->psf[st->ps_size - 1] = st->ps[st->ps_size - 1] * 0.5f + st->ps[st->ps_size - 2] * 0.25f;
	for (i = 2; i < st->ps_size; i++) {
		st->psf[i - 1] = st->ps[i] * 0.25f + st->ps[i - 1] * 0.5f + st->ps[i - 2] * 0.25f;
	}

	if (st->count == 0) {   // Initialize relevant data in the first frame
		for (i = 0; i < st->ps_size; i++) {
			st->Gn[i] = st->G_f;
			st->eta2term[i] = 1.0f;
			st->lambda_d[i] = st->ps[i];
			st->lambda_d[i] = st->ps[i];
			st->sMint[i] = st->psf[i];
			st->sMin[i] = st->psf[i];
			st->psSm[i] = st->psf[i];
			st->psSmt[i] = st->psf[i];
		}
	} else {
		for (i = 0; i < st->ps_size; i++) {
			st->lastSm[i] = st->psSm[i];
			st->psSm[i] = alphaS * st->psSm[i] + (1 - alphaS) * st->psf[i];
		}
		
		// Minimum tracking
		for (i = 0; i < st->ps_size; i++) {
			if ((st->sMin[i] < st->psSm[i]) && (st->count >= Vwin)) {
				st->sMin[i] = gammaPro * st->sMin[i] +
					(1 - gammaPro) / (1 - betaPro) * (st->psSm[i] - betaPro * st->lastSm[i]);
			} else {
				st->sMin[i] = st->psSm[i];
			}
			gamma_min = st->ps[i] / (Bmin * st->sMin[i]);
			zeta_min = st->psSm[i] / (Bmin * st->sMin[i]);
			if ((gamma_min < gamma0) && (zeta_min < zeta)) {
				st->psf[i] = 1.0f;
			} else {
				st->psf[i] = 0.0f;
			}
			//printf("%f, ", st->sMin[i]);
		}
		//printf("\n");

		// second smoothing
		st->lastSm[0] = st->psf[0] * 0.5f + st->psf[1] * 0.25f; 
		st->lastSm[st->ps_size - 1] = st->psf[st->ps_size - 1] * 0.5f + st->psf[st->ps_size - 2] * 0.25f;
		for (i = 2; i < st->ps_size; i++) {
			st->lastSm[i - 1] = st->psf[i] * 0.25f + st->psf[i - 1] * 0.5f + st->psf[i - 2] * 0.25f;
			/*printf("%f, ", st->lastSm[i - 1]);*/
		}
		//printf("\n");
		// I_f .* Ya2
		for (i = 0; i < st->ps_size; i++) {
			st->psf[i] = st->ps[i] * st->psf[i];
		}
		st->lastSmt[0] = st->psf[0] * 0.5f + st->psf[1] * 0.25f;
		st->lastSmt[st->ps_size - 1] = st->psf[st->ps_size - 1] * 0.5f + st->psf[st->ps_size - 2] * 0.25f;
		for (i = 2; i < st->ps_size; i++) {
			st->lastSmt[i - 1] = st->psf[i] * 0.25f + st->psf[i - 1] * 0.5f + st->psf[i - 2] * 0.25f;
			//printf("%f, ", st->lastSmt[i - 1]);
		}
		//printf("\n");

		for (i = 0; i < st->ps_size; i++) { 
			if (st->lastSm[i] == 0) {
				st->psf[i] = st->psSmt[i];
			} else {
				st->psf[i] = st->lastSmt[i] / st->lastSm[i];
			}
			//printf("%f, ", st->psf[i]);
		}
		//printf("\n");

		for (i = 0; i < st->ps_size; i++) {
			gamma = st->ps[i] / max(st->lambda_d[i], EPS_1);
			eta = alphaEta * st->eta2term[i] + (1 - alphaEta) * max((gamma - 1), 0);
			eta = max(eta, st->eta_min);
			v = gamma * eta / (1.0f + eta);
			st->lastSmt[i] = st->psSmt[i];
			st->psSmt[i] = alphaS * st->psSmt[i] + (1 - alphaS) * st->psf[i];

			// Minimum tracking
			if ((st->sMint[i] < st->psSmt[i]) && (st->count >= Vwin)) {
				st->sMint[i] = gammaPro * st->sMint[i] +
					(1 - gammaPro) / (1 - betaPro) * (st->psSmt[i] - betaPro * st->lastSmt[i]);
			} else {
				st->sMint[i] = st->psSmt[i];
			}

			gamma_min = st->ps[i] / (Bmin * st->sMint[i]);
			zeta_min = st->psSm[i] / (Bmin * st->sMint[i]);
			// Estimating the probability that prior speech does not exist & Probability of speech existence
			if ((gamma_min <= 1) && (zeta_min < zeta)) {
				phat = 0;
			} else {
				if ((gamma_min > 1) && (gamma_min < gamma1) && (zeta_min < zeta)) {
					tmp = (gamma1 - gamma_min) / (gamma1 - 1);
					phat = 1 / (1 + tmp / (1 - tmp) * (1 + eta) * fastexp(-v));
				} else {
					phat = 1.0f;
				}
			}
			eta = alphaD + (1 - alphaD) * phat;
			st->lambda_d[i] = eta * st->lambda_d[i] + (1 - eta) * st->ps[i] * beta;

			gamma = st->ps[i] / max(st->lambda_d[i], EPS_1);
			tmp = alphaEta * st->eta2term[i] + (1 - alphaEta) * max(gamma - 1, 0);
			//printf("%f, ", phat);
			eta = max(tmp, st->eta_min);
			v = max(gamma * eta / (1 + eta), EPS_1);
			GH1 = (eta / (1 + eta)) * fastexp(0.5f * expint_approx(v));
			st->Gn[i] = fastpow(GH1, phat) * fastpow(st->G_f, (1 - phat));
			st->Gn[i] = min(st->Gn[i], 1);

			// updata eta2term
			st->eta2term[i] = GH1 * GH1 * gamma;
		}
		//printf("\n");
	}

#ifdef MUSIC_NOISE_DENOISE
	// Cepstrum gain smoothing to denoise music noise
	//memcpy(st->psf, st->Gn, sizeof(float) * st->ps_size);
	for (i = 0; i < st->ps_size; i++) {
		st->psf[i] = fastlog(st->Gn[i]);
	}
	for (i = st->ps_size; i < N; i++) {
		st->psf[i] = 0;
	}

	spx_ifft_float(st->fft_lookup, st->psf, st->psf);

	if (st->count == 0) {
		memcpy(st->GnCep, st->psf, sizeof(float) * N);
	} else {
		if (0) {   // vad pitch detected

		} else {
			tmp = 2 * (kLow - 1) + 1; 
			memcpy(st->GnCep, st->psf, sizeof(float) * tmp);
			for (i = tmp; i < N; i++) {
				st->GnCep[i] = betaCep * st->GnCep[i] + (1 - betaCep) * st->psf[i];
			}
		}
	}
	spx_fft_float(st->fft_lookup, st->GnCep, st->psf);
	for (i = 0; i < st->ps_size; i++) {
		st->Gn[i] = min(fastexp(st->psf[i]), 1);
	}
#endif

	for (i = 0; i <= N / 2; i++) {
		if (i == 0) {
			st->ft[i] = 0;
		} else if (i < N / 2) {
			st->ft[2 * i - 1] = st->ft[2 * i - 1] * st->Gn[i];
			st->ft[2 * i] = st->ft[2 * i] * st->Gn[i];
		} else {
			st->ft[N - 1] = st->ft[N - 1] * st->Gn[i];
		}
	}

	// overlap and add
	spx_ifft_float(st->fft_lookup, st->ft, st->frame);

	/* windowing */
	for (i = 0; i < st->frame_size * 2; i++) {
		st->frame[i] = st->frame[i] * st->window[i];
	}
	/* overlap add and update outbuf */
	for (i = 0; i < st->frame_size; i++) {
		st->frame[i] = st->outbuf[i] + st->frame[i];
		st->outbuf[i] = st->frame[i + st->frame_size];
	}

	for (i = 0; i < st->frame_size; i++) {
		pcm_buf[i] = speech_ssat_int16((int32_t)roundf(st->frame[i]));
	}

	st->count = st->count + 1;

	return 0;
}

int32_t speech_ns3_destroy(speechNs3State *st)
{
	speech_free(st->frame);
	speech_free(st->ft);
	speech_free(st->ps);
	speech_free(st->Gn);
	speech_free(st->eta2term);
	speech_free(st->lambda_d);
	speech_free(st->psf);
	speech_free(st->sMin);
	speech_free(st->sMint);
	speech_free(st->psSm);
	speech_free(st->psSmt);
	speech_free(st->lastSm);
	speech_free(st->lastSmt);
#ifdef MUSIC_NOISE_DENOISE
	speech_free(st->GnCep);
#endif
	speech_free(st->inbuf);
	speech_free(st->outbuf);
	spx_fft_destroy(st->fft_lookup);

	speech_free(st);

	return 0;
}

