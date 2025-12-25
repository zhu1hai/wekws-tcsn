#include <stdlib.h>
#include <string.h>
#include "vqe/inc/speech_memory.h"
#include "vqe/inc/config.h"
#include "vqe/inc/webRtc_noise_suppression.h"
#include "vqe/inc/webRtc_ns_core.h"
#include "vqe/inc/ns_windows.h"


NsHandle* WebRtcNs_Create() {
	NoiseSuppressionC* self = (NoiseSuppressionC *)speech_calloc(1, sizeof(NoiseSuppressionC));
	self->initFlag = 0;
	return (NsHandle*)self;
}

void WebRtcNs_Free(NsHandle* NS_inst) {
	WebRtcNs_DestroyCore((NoiseSuppressionC*)NS_inst);
	speech_free(NS_inst);
}

int WebRtcNs_Init(NsHandle* NS_inst, uint32_t fs, int32_t frame_size) {
	return WebRtcNs_InitCore((NoiseSuppressionC*)NS_inst, fs, frame_size);
}

int WebRtcNs_set_policy(NsHandle* NS_inst, int mode) {
	return WebRtcNs_set_policy_core((NoiseSuppressionC*)NS_inst, mode);
}

int WebRtcNs_set_denoise_gain(NsHandle* NS_inst, int supp_gain) {
	return WebRtcNs_set_denoise_gain_core((NoiseSuppressionC*)NS_inst, supp_gain);
}

void WebRtcNs_Analyze(NsHandle* NS_inst, const float* spframe) {
	WebRtcNs_AnalyzeCore((NoiseSuppressionC*)NS_inst, spframe);
}

void WebRtcNs_Process(NsHandle* NS_inst,
	const float* const* spframe,
	size_t num_bands,
	float* const* outframe) {
	WebRtcNs_ProcessCore((NoiseSuppressionC*)NS_inst, spframe, num_bands,
		outframe);
}

float WebRtcNs_prior_speech_probability(NsHandle* handle) {
	NoiseSuppressionC* self = (NoiseSuppressionC*)handle;
	if (handle == NULL) {
		return -1;
	}
	if (self->initFlag == 0) {
		return -1;
	}
	return self->priorSpeechProb;
}

const float* WebRtcNs_noise_estimate(const NsHandle* handle) {
	const NoiseSuppressionC* self = (const NoiseSuppressionC*)handle;
	if (handle == NULL || self->initFlag == 0) {
		return NULL;
	}
	return self->noise;
}

const float *WebRtcNs_suppression_gain(const NsHandle *handle) {
	const NoiseSuppressionC* self = (const NoiseSuppressionC*)handle;
	if (handle == NULL || self->initFlag == 0) {
		return NULL;
	}
	return self->smooth;
}

size_t WebRtcNs_num_freq(const NsHandle *handle) {
	const NoiseSuppressionC* self = (const NoiseSuppressionC*)handle;
	return self->anaLen / 2 + 1;
}

