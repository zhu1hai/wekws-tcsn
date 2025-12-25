
#include "vqe/inc/webRtc_ns.h"
#include "vqe/inc/speech_memory.h"
#include "vqe/inc/common_math.h"
#include "vqe/inc/webRtc_noise_suppression.h"
#include "stdio.h"

static int32_t choose_block_time(int32_t sample_rate, int32_t frame_size)
{
	int32_t samples_per_0p5ms = sample_rate / 1000 / 2;   // 0.5ms

	if (frame_size % samples_per_0p5ms)
		return -1;

	int32_t frame_time = frame_size / samples_per_0p5ms;
	int32_t block_time_x2 = -1;
	if (frame_time % 20 == 0) { // 10ms
		block_time_x2 = 20;
	}
	else if (frame_time % 16 == 0) {  // 8ms
		block_time_x2 = 16;
	}
	else if (frame_time % 15 == 0) {  // 7.5ms
		block_time_x2 = 15;
	}

	return block_time_x2;
}

// Place this function after create, compile error
int32_t speech_ns2_set_config(speechNs2State *st, const speechNs2Config *cfg)
{
	int32_t err;
	int32_t block_time_x2;

	st->bypass = cfg->bypass;

	block_time_x2 = choose_block_time(st->sample_rate, st->frame_size);

	if (block_time_x2 == -1) {
		return 1;
	}

	st->block_size = st->sample_rate / 1000 * block_time_x2 / 2;
	st->block_num = st->frame_size / st->block_size;

	if (st->buf == NULL) {
		st->buf = (float *)speech_calloc(st->block_size, sizeof(float));
	}

	if (st->ns != NULL) {
		WebRtcNs_Free(st->ns);
	}

	st->ns = WebRtcNs_Create();

	err = WebRtcNs_Init(st->ns, st->sample_rate, st->block_size);
	if (err != 0) {
		return 2;
	}

	err = WebRtcNs_set_policy(st->ns, cfg->mode);
	if (err != 0) {
		return 3;
	}

	return 0;
}

speechNs2State *speech_ns2_create(int32_t sample_rate, int32_t frame_size, const speechNs2Config *cfg)
{
	printf("[%s] sample_rate: %d, frame_size: %d", __FUNCTION__, sample_rate, frame_size);

	int32_t     res = 0;
	speechNs2State *st = (speechNs2State *)speech_calloc(1, sizeof(speechNs2State));

	st->sample_rate = sample_rate;
	st->frame_size = frame_size;

	st->ns = NULL;

	res = speech_ns2_set_config(st, cfg);

	if (res) {
		return NULL;
	}

	return st;
}

int32_t speech_ns2_destroy(speechNs2State *st)
{
	WebRtcNs_Free(st->ns);

	speech_free(st->buf);

	speech_free(st);

	return 0;
}

int32_t speech_ns2_process(speechNs2State *st, int16_t *pcm_buf, int32_t pcm_len)
{
	if (pcm_len != st->frame_size) {
		printf("[%s], frame size not matched as init!!!", __func__);
		exit(1);
	}

	if (st->bypass) {
		return 0;
	}

	//AE_PROFILE_ENTER();

	for (int32_t i = 0; i < st->block_num; i++)
	{
		int16_t *buf_p = pcm_buf + i * st->block_size;
		for (int j = 0; j < st->block_size; j++)
			st->buf[j] = (float)buf_p[j];

		WebRtcNs_Analyze(st->ns, (const float *)st->buf);

		WebRtcNs_Process(st->ns,
			(const float* const*)&st->buf,
			1,
			(float* const*)&st->buf);

		for (int j = 0; j < st->block_size; j++)
			pcm_buf[i * st->block_size + j] = (short)AE_SSAT16(st->buf[j]);
	}

	//AE_PROFILE_EXIT();

	return 0;
}
