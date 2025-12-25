#ifndef __IMCRA_OMLSA_NS_H__
#define __IMCRA_OMLSA_NS_H__

#include <stdint.h>
#include <vqe/inc/config.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	int32_t     bypass;
	float       denoise_dB;
	float       thd_pitch;
} speechNs3Config;

typedef struct {
	/* Basic info */
	int32_t     sample_rate;       /**< Sampling rate of the input/output */
	int32_t     frame_size;        /**< Number of samples processed each time */
	int32_t     nfft;
	int32_t     ps_size;           /**< Number of points in the power spectrum */

	/* configure info */
	int32_t     bypass;
	float       denoise_dB;

	/* gain floor */
	float       eta_min;
	float       G_f;
	float       thd_pitch;
	/* DSP-related arrays */
	float       *frame;           /**< Processing frame  */
	float       *ft;              /**< Processing frame in freq domain  */
	float       *ps;             /**< Current power spectrum */
	float       *psf;              /**< smooth power spectrum */
	float       *lambda_d;
	float       *sMin;
	float       *sMint;
	float       *eta2term;   
	float       *psSm;
	float       *psSmt;
	float       *lastSm;
	float       *lastSmt;
	float       *window;          /**< Analysis/Synthesis window */
	int         shift;
	/* Misc */
	int16_t     *inbuf;            /**< Input buffer (overlapped analysis) */
	float       *outbuf;
	void        *fft_lookup;       /**< Lookup table for the FFT */
	int32_t     count;
	float       *Gn;
#ifdef MUSIC_NOISE_DENOISE
	float       *GnCep;
#endif

	/* External vad */
	bool external_vad_enabled;
	bool external_vad;

} speechNs3State;

speechNs3State *speech_ns3_create(int32_t sample_rate, int32_t frame_size, const speechNs3Config *cfg);

int32_t speech_ns3_set_config(speechNs3State *st, const speechNs3Config *cfg);

int32_t speech_ns3_destroy(speechNs3State *st);

int32_t speech_ns3_process(speechNs3State *st, int16_t *pcm_buf, int32_t pcm_len);

#ifdef __cplusplus
}
#endif

#endif