

#ifndef __MMSE_NS_H__
#define __MMSE_NS_H__

#include <stdint.h>
#include <vqe/inc/config.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	int32_t     bypass;
	float       denoise_dB;
	int32_t     banks;
} speechNsConfig;

typedef struct {
	short *bank_left;
	short *bank_right;
	float *filter_left;
	float *filter_right;
	float *scaling;
	int nb_banks;
	int len;
} FilterBank;

typedef struct {
	/* Basic info */
	int32_t     sample_rate;       /**< Sampling rate of the input/output */
	int32_t     frame_size;        /**< Number of samples processed each time */
	int32_t     banks;
	int32_t     nfft;
	int32_t     ps_size;           /**< Number of points in the power spectrum */

	/* configure info */
	int32_t     bypass;
	float       denoise_dB;

	/* gain floor */
	float       eta_min;
	float       G_f;
	/* DSP-related arrays */
	float       *frame;           /**< Processing frame  */
	float       *ft;              /**< Processing frame in freq domain  */
	float       *ps;             /**< Current power spectrum */
	float       *window;          /**< Analysis/Synthesis window */
	int         shift;
	/* Misc */
	int16_t     *inbuf;            /**< Input buffer (overlapped analysis) */
	float       *outbuf;
	void        *fft_lookup;       /**< Lookup table for the FFT */
	int32_t     count;
	float       *noisePow;
	float       *PH1mean;
	float       *supp_gain;
	float       *Gn;
	/* Residual echo */
	//SpeexEchoState  *echo_state;
	float       echo_floor;
	int32_t     *echo_noise;
	int32_t     *residual_echo;

	/* WebRtc Echo Cancel */
	void        *ec2_state;
	int16_t     *nlp_gain;

	/* Comfort Noise*/
	bool        cng_enabled;
	//CngState    *cng_state;

	/* External vad */
	bool external_vad_enabled;
	bool external_vad;

#ifdef MMSE_USE_BARK
	FilterBank  *bank;
	float       *psBark;
	float       *noisePowBark;
	float       *XkprevBark;
	float       *GnBark;
#else
	float       *Xkprev;
#endif
} speechNsState;

speechNsState *speech_ns_create(int32_t sample_rate, int32_t frame_size, const speechNsConfig *cfg);

int32_t speech_ns_set_config(speechNsState *st, const speechNsConfig *cfg);

int32_t speech_ns_destroy(speechNsState *st);

int32_t speech_ns_process(speechNsState *st, int16_t *pcm_buf, int32_t pcm_len);


#ifdef __cplusplus
}
#endif

#endif

