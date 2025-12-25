#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <vqe/inc/mmse_ns.h>
#include <vqe/inc/speech_memory.h>
#include <vqe/inc/common_math.h>
#include <vqe/inc/fftwrap.h>
#include <vqe/inc/speech_win.h>
#include <vqe/inc/config.h>

#define alphaPH1mean 0.9f
#define alphaPSD 0.8f
#define alphaSm 0.98f
#define priorFact 1.0f
#define logGLRFact -3.4850f
#define GLRexp 0.9693f

#define toBARK(n)   (13.1f*atan(.00074f*(n))+2.24f*atan((n)*(n)*1.85e-8f)+1e-4f*(n))

FilterBank *mmse_filterbank_create(int banks, int sampling, int len)
{
	FilterBank *bank;
	float df;
	float max_mel, mel_interval;
	int i;
	int id1;
	int id2;
	int id;
	df = (float)sampling / (2 * (len - 1));
	max_mel = toBARK(sampling / 2);
	mel_interval = max_mel / (banks - 1);
	bank = (FilterBank*)speech_calloc(1, sizeof(FilterBank));
	bank->nb_banks = banks;
	bank->len = len;
	bank->bank_left = (short *)speech_calloc(len, sizeof(short));
	bank->bank_right = (short *)speech_calloc(len, sizeof(short));
	bank->filter_left = (float *)speech_calloc(len, sizeof(float));
	bank->filter_right = (float *)speech_calloc(len, sizeof(float));
	bank->scaling = (float *)speech_calloc(banks, sizeof(float));
	for (i = 0; i < len; i++)
	{
		float curr_freq;
		float mel;
		float val;
		curr_freq = (float)i * df;
		mel = toBARK((int)curr_freq);
		if (mel > max_mel)
			break;
		id1 = (int)(floor(mel / mel_interval));
		if (id1 > banks - 2) {
			id1 = banks - 2;
			val = 1.0f;
		} else {
			val = (mel - id1 * mel_interval) / mel_interval;
		}
		id2 = id1 + 1;
		bank->bank_left[i] = id1;
		bank->filter_left[i] = 1 - val;
		bank->bank_right[i] = id2;
		bank->filter_right[i] = val;
	}
	for (i = 0; i < bank->nb_banks; i++)
		bank->scaling[i] = 0;
	for (i = 0; i < len; i++)
	{
		id = bank->bank_left[i];
		bank->scaling[id] += bank->filter_left[i];
		id = bank->bank_right[i];
		bank->scaling[id] += bank->filter_right[i];
	}
	for (i = 0; i < bank->nb_banks; i++)
		bank->scaling[i] = 1.0 / (bank->scaling[i]);
	return bank;
}

void mmse_filterbank_destroy(FilterBank *bank)
{
	speech_free(bank->bank_left);
	speech_free(bank->bank_right);
	speech_free(bank->filter_left);
	speech_free(bank->filter_right);
	speech_free(bank->scaling);
	speech_free(bank);
}

int32_t speech_ns_set_config(speechNsState *st, const speechNsConfig *cfg) {
	int32_t N;
	st->banks = cfg->banks;
	N = st->nfft;

	st->bypass = cfg->bypass;
	st->eta_min = powf(10, cfg->denoise_dB / 10);
	st->G_f = powf(st->eta_min, 0.5);

#ifdef MMSE_USE_BARK
	st->noisePowBark = (float *)speech_calloc(st->banks, sizeof(float));
	st->XkprevBark = (float *)speech_calloc(st->banks, sizeof(float));
	st->psBark = (float *)speech_calloc(st->banks, sizeof(float));
	st->GnBark = (float *)speech_calloc(st->banks, sizeof(float));
	st->PH1mean = (float *)speech_calloc(st->banks, sizeof(float));
#else
	st->Xkprev = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->PH1mean = (float *)speech_calloc(st->ps_size, sizeof(float));
#endif
	
	st->count = 0;
	st->window = (float *)get_conj_win_f32(st->frame_size);

	for (int32_t i = 0; i < N / 2 + 1; i++)
	{
		st->noisePow[i] = 0;
#ifdef MMSE_NS_ENABLE_RES_ECHO
		st->echo_noise[i] = 0;
		st->residual_echo[i] = 0;
#endif
#ifdef COMBINE_EC_AND_NS
		st->nlp_gain[i] = 32767;
#endif
	}
#ifdef MMSE_USE_BARK
	for (int32_t i = 0; i < st->banks; i++) {
		st->noisePowBark[i] = 0;
		st->XkprevBark[i] = 0;
		st->PH1mean[i] = 0.5;
	}
#else
	for (int32_t i = 0; i < st->ps_size; i++) {
		st->Xkprev[i] = 0;
		st->PH1mean[i] = 0.5;
	}
#endif
	for (int32_t i = 0; i < st->frame_size; i++) {
		st->inbuf[i] = 0;
		st->outbuf[i] = 0;
	}

	return 0;
}

speechNsState *speech_ns_create(int32_t sample_rate, int32_t frame_size, const speechNsConfig *cfg)
{
	speechNsState *st = (speechNsState *)speech_calloc(1, sizeof(speechNsState));
	int32_t N;
	printf("[%s] start...\n", __func__);

	st->sample_rate = sample_rate;
	st->frame_size = frame_size;
	st->nfft = nextpow2(frame_size) * 2;
	st->ps_size = st->nfft / 2 + 1;
	N = st->nfft;
	st->frame = (float *)speech_calloc(N, sizeof(float)); 
	st->noisePow = (float *)speech_calloc(st->ps_size, sizeof(float));
#ifdef MMSE_USE_BARK
	st->noisePowBark = NULL;
	st->XkprevBark = NULL;
	st->psBark = NULL;
	st->GnBark = NULL;
#else
	st->Xkprev = NULL;
#endif
	st->PH1mean = NULL;
	st->Gn = (float *)speech_calloc(st->ps_size, sizeof(float));
	st->ft = (float *)speech_calloc(N, sizeof(float));
	st->ps = (float *)speech_calloc(st->ps_size, sizeof(float));

#ifdef MMSE_NS_ENABLE_RES_ECHO
	st->echo_floor = powf(10.f, -40.f / 10.f);
	st->echo_noise = (int32_t *)speech_calloc(st->ps_size, sizeof(int32_t));
	st->residual_echo = (int32_t *)speech_calloc(st->ps_size, sizeof(int32_t));
#endif
	st->ec2_state = NULL;
#ifdef COMBINE_EC_AND_NS
	st->nlp_gain = (int16_t *)speech_calloc(st->ps_size, sizeof(int16_t));
	st->cng_enabled = 1;
	if (st->cng_enabled) {
		st->cng_state = cng_init(st->frame_size, -60);
	}
	st->supp_gain = (float *)speech_calloc(st->ps_size, sizeof(float));
#endif
	st->inbuf = (int16_t *)speech_calloc(st->frame_size, sizeof(int16_t));
	st->outbuf = (float *)speech_calloc(st->frame_size, sizeof(float));
	st->fft_lookup = spx_fft_init_opt(N, OPT_FLOAT_AUTO);

	speech_ns_set_config(st, cfg);
#ifdef MMSE_USE_BARK
	st->bank = mmse_filterbank_create(st->banks, sample_rate, st->ps_size);
#endif
	return st;
}

void mmse_filterbank_compute_bank(FilterBank *bank, float *ps, float *mel)
{
	int i;
	for (i = 0; i < bank->nb_banks; i++)
		mel[i] = 0;

	for (i = 0; i < bank->len; i++)
	{
		int id = bank->bank_left[i];
		mel[id] += bank->filter_left[i] * ps[i];
		id = bank->bank_right[i];
		mel[id] += bank->filter_right[i] * ps[i];
	}
	for (i = 0; i < bank->nb_banks; i++)
		mel[i] *= bank->scaling[i];
}

void mmse_filterbank_compute_psd(FilterBank *bank, float *mel, float *ps)
{
	int i;
	for (i = 0; i < bank->len; i++) {
		int id = bank->bank_left[i];
		ps[i] = mel[id] * bank->filter_left[i];
		id = bank->bank_right[i];
		ps[i] += mel[id] * bank->filter_right[i];
	}
}

static void analysis_frame(speechNsState *st, int16_t *x)
{
	int32_t i;
	int32_t N = st->nfft;
	float *ps = st->ps;

	/* update input buf */
	for (i = 0; i < st->frame_size; i++) {
		st->frame[i] = st->inbuf[i];
		st->frame[i + st->frame_size] = (float)x[i];
		st->inbuf[i] = (float)x[i];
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

int32_t speech_ns_process(speechNsState *st, int16_t *pcm_buf, int32_t pcm_len)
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
	float snrPost1;
	float gammak;
	float tmp1, ksi, GH1, GH0, G;

#ifdef COMBINE_EC_AND_NS
	float *supp_gain = st->supp_gain;
	float *cng_noise = speech_calloc(st->frame_size * 2, sizeof(float));
#endif

#ifdef MMSE_NS_ENABLE_RES_ECHO
	if (st->echo_state) {
		speex_echo_get_residual(st->echo_state, st->residual_echo, st->frame_size);
#ifndef FIXED_POINT
		/* If there are NaNs or ridiculous values, it'll show up in the DC and we just reset everything to zero */
		if (!(st->residual_echo[0] >= 0 && st->residual_echo[0] < st->frame_size*1e9f)) {
			for (int32_t i = 0; i < st->frame_size; i++)
			{
				st->residual_echo[i] = 0;
			}
		}
#endif
		for (int32_t i = 0; i < st->frame_size; i++)
		{
			st->echo_noise[i] = (int32_t)max(0.6f * st->echo_noise[i], st->residual_echo[i]);
		}
	} else {
		for (int32_t i = 0; i < st->frame_size; i++)
		{
			st->echo_noise[i] = 0;
		}
	}
#endif

	analysis_frame(st, pcm_buf);
	if (st->count < 5) {
		for (int32_t i = 0; i <= N / 2; i++)
		{
			st->noisePow[i] = st->noisePow[i] + st->ps[i] / 5;
		}
#ifdef MMSE_USE_BARK
		mmse_filterbank_compute_bank(st->bank, st->noisePow, st->noisePowBark);
#endif
	}

#ifdef MMSE_NS_ENABLE_RES_ECHO
	for (int32_t i = 0; i <= st->frame_size; i++)
	{
		st->noisePow[i] = st->noisePow[i] + st->echo_noise[i];
	}
#endif

#ifdef MMSE_USE_BARK
	mmse_filterbank_compute_bank(st->bank, st->ps, st->psBark);
	for (i = 0; i < st->banks; i++)
	{
		snrPost1 = st->psBark[i] / (st->noisePowBark[i] + EPS);
		gammak = min(snrPost1, 40);
		if (st->count == 0) {
			ksi = alphaSm + (1 - alphaSm) * max(gammak - 1, 0);
		} else {
			ksi = alphaSm * (st->XkprevBark[i]) / (st->noisePowBark[i] + EPS) + (1 - alphaSm)*max(gammak - 1, 0);// a priori SNR
			ksi = max(st->eta_min, ksi);  //limit ksi to -25 dB
		}

#ifdef USE_FASTMATH
		float GLR = priorFact * fastexp(min(logGLRFact + GLRexp * snrPost1, 20));
		float PH1 = GLR / (1.f + GLR);
#else
		float GLR = priorFact * exp_approx(min(logGLRFact + GLRexp * snrPost1, 20));
		float PH1 = GLR / (1.f + GLR);
#endif
		//a posteriori speech presence probability
		st->PH1mean[i] = alphaPH1mean * st->PH1mean[i] + (1 - alphaPH1mean) * PH1;
		if (st->PH1mean[i] > 0.99f) {
			PH1 = min(PH1, 0.99f);
		}

		if (st->external_vad_enabled == 1) {
			if (st->external_vad == 0)
				PH1 = 0.f;
		}

		tmp1 = PH1 * st->noisePowBark[i] + (1 - PH1) * st->psBark[i];
		st->noisePowBark[i] = alphaPSD * st->noisePowBark[i] + (1 - alphaPSD) * tmp1;
		float A = ksi / (1 + ksi);
		float vk = max(A * gammak, EPS);
#ifdef USE_FASTMATH
		float ei_vk = 0.5f * expint_approx(vk);
		GH1 = A * fastexp(ei_vk);
#else
		float ei_vk = 0.5f * expint_approx(vk);
		GH1 = A * exp_approx(ei_vk);
#endif

		//GH0 = st->G_f;
#ifdef MMSE_NS_ENABLE_RES_ECHO
		GH0 = compute_gain_floor(st->eta_min, st->echo_floor, st->noisePow[i], (float)st->echo_noise[i]);
#else
		GH0 = st->G_f;
#endif
		//G = PH1*sqrt_fix((int32_t)(GH1*E1)) / E2 + (1 - PH1)*sqrt_fix((int32_t)(GH0*E1)) / E2;
		G = PH1 * sqrtf(GH1) + (1 - PH1) * sqrtf(GH0);
		G = G * G;
		G = max(min(1.f, G), 0);   // limit to [0, 1]
		st->GnBark[i] = G;
		if (i == 0) {
			st->XkprevBark[i] = st->psBark[i] * G * G;
		} else if (i < N / 2) {
			st->XkprevBark[i] = st->psBark[i] * G * G;
		} else {
			st->XkprevBark[N / 2] = st->psBark[N / 2] * G * G;
		}
	}
	mmse_filterbank_compute_psd(st->bank, st->GnBark, st->Gn);
#else
	for (i = 0; i < st->ps_size; i++)
	{
		snrPost1 = st->ps[i] / (st->noisePow[i] + EPS);   // Posterior SNR
		gammak = min(snrPost1, 40);
		if (st->count == 0) {
			ksi = alphaSm + (1 - alphaSm) * max(gammak - 1, 0);
		}
		else {
			ksi = alphaSm * (st->Xkprev[i]) / (st->noisePow[i] + EPS) + (1 - alphaSm) * max(gammak - 1, 0);
			ksi = max(st->eta_min, ksi);  //limit ksi to -25 dB
		}

#ifdef USE_FASTMATH
		float GLR = priorFact * fastexp(min(logGLRFact + GLRexp * snrPost1, 20));
		float PH1 = GLR / (1.f + GLR);
#else
		float GLR = priorFact * exp_approx(min(logGLRFact + GLRexp * snrPost1, 20));
		float PH1 = GLR / (1.f + GLR);
#endif
		//a posteriori speech presence probability
		st->PH1mean[i] = alphaPH1mean * st->PH1mean[i] + (1 - alphaPH1mean) * PH1;
		if (st->PH1mean[i] > 0.99f) {
			PH1 = min(PH1, 0.99f);
		}

		if (st->external_vad_enabled == 1) {
			if (st->external_vad == 0)
				PH1 = 0.f;
		}

		tmp1 = PH1 * st->noisePow[i] + (1 - PH1) * st->ps[i];
		st->noisePow[i] = alphaPSD * st->noisePow[i] + (1 - alphaPSD) * tmp1;
		float A = ksi / (1 + ksi);
		float vk = max(A * gammak, EPS);
#ifdef USE_FASTMATH
		float ei_vk = 0.5f * expint_approx(vk);
		GH1 = A * fastexp(ei_vk);
#else
		float ei_vk = 0.5f * expint_approx(vk);
		GH1 = A * exp_approx(ei_vk);
#endif

		//GH0 = st->G_f;
#ifdef MMSE_NS_ENABLE_RES_ECHO
		GH0 = compute_gain_floor(st->eta_min, st->echo_floor, st->noisePow[i], (float)st->echo_noise[i]);
#else
		GH0 = st->G_f;
#endif
		//G = PH1*sqrt_fix((int32_t)(GH1*E1)) / E2 + (1 - PH1)*sqrt_fix((int32_t)(GH0*E1)) / E2;
		G = PH1 * sqrtf(GH1) + (1 - PH1) * sqrtf(GH0);
		G = G * G;
		G = max(min(1.f, G), 0);   // limit to [0, 1]
		st->Gn[i] = G;
		if (i == 0) {
			st->Xkprev[i] = st->ps[i] * G * G;
		} else if (i < N / 2) {
			st->Xkprev[i] = st->ps[i] * G * G;
		} else {
			st->Xkprev[N / 2] = st->ps[N / 2] * G * G;
		}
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
#ifdef COMBINE_EC_AND_NS
		supp_gain[i] = st->Gn[i];
#endif
	}

	// cng
#ifdef COMBINE_EC_AND_NS
	if (st->cng_enabled) {
		if (st->ec2_state) {
			MED_AEC_GetNlpGain(st->ec2_state, st->nlp_gain);
		}
		for (i = 0; i < st->frame_size + 1; i++) {
			supp_gain[i] = supp_gain[i] * st->nlp_gain[i] / 32768;
		}
		cng_process(st->cng_state, supp_gain, cng_noise);
		st->ft[0] = (int16_t)(st->ft[0] + cng_noise[0]);
		for (i = 0; i < st->frame_size * 2 - 1; i += 2) {
			st->ft[i] = (int16_t)(st->ft[i] + cng_noise[i]);
			st->ft[i + 1] = (int16_t)(st->ft[i + 1] + cng_noise[i + 1]);
		}
		st->ft[2 * st->frame_size - 1] = (int16_t)(st->ft[2 * st->frame_size - 1] + cng_noise[2 * st->frame_size - 1]);
	}
#endif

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

#ifdef COMBINE_EC_AND_NS
	speech_free(cng_noise);
#endif

	return 0;
}

int32_t speech_ns_destroy(speechNsState *st)
{
	speech_free(st->frame);
	speech_free(st->noisePow);
	speech_free(st->ft);
	speech_free(st->ps);
	speech_free(st->Gn);
	speech_free(st->PH1mean);
#ifdef MMSE_NS_ENABLE_RES_ECHO
	speech_free(st->echo_noise);
	speech_free(st->residual_echo);
#endif
#ifdef COMBINE_EC_AND_NS
	speech_free(st->nlp_gain); 
	speech_free(st->supp_gain);
	if (st->cng_enabled) {
		cng_destroy(st->cng_state);
	}
#endif

#ifdef MMSE_USE_BARK
	mmse_filterbank_destroy(st->bank);
	speech_free(st->noisePowBark);
	speech_free(st->XkprevBark);
	speech_free(st->psBark);
	speech_free(st->GnBark);
#else
	speech_free(st->Xkprev);
#endif	
	
	speech_free(st->inbuf);
	speech_free(st->outbuf);
	spx_fft_destroy(st->fft_lookup);
	
	speech_free(st);

	return 0;
}
