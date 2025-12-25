#ifndef WEBRTC_NS_H
#define WEBRTC_NS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
	NS2_SUPPRESSION_LOW = 0,
	NS2_SUPPRESSION_MID = 1,
	NS2_SUPPRESSION_HIGH = 2,
	NS2_SUPPRESSION_VERY_HIGH = 3
} NS2_SUPPRESSION_MODE;

typedef struct
{
	int32_t     bypass;
	NS2_SUPPRESSION_MODE mode;
} speechNs2Config;

typedef struct NsHandleT NsHandle;

typedef struct
{
	/* Basic info */
	int32_t     sample_rate;
	int32_t     frame_size;

	/* configure info */
	int32_t     bypass;

	/* Parameters */
	int32_t block_size;
	int32_t block_num;
	float *buf;
	NsHandle *ns;
} speechNs2State;

speechNs2State *speech_ns2_create(int32_t sample_rate, int32_t frame_size, const speechNs2Config *cfg);

int32_t speech_ns2_destroy(speechNs2State *st);

int32_t speech_ns2_set_config(speechNs2State *st, const speechNs2Config *cfg);

int32_t speech_ns2_process(speechNs2State *st, int16_t *pcm_buf, int32_t pcm_len);

float speech_ns2_get_noise_power(speechNs2State *st, uint32_t freq_start, uint32_t freq_end);

float speech_ns2_get_snr(speechNs2State *st, uint32_t freq_start, uint32_t freq_end);


#ifdef __cplusplus
}
#endif

#endif