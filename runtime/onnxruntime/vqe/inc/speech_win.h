#ifndef __SPEECH_WIN_H__
#define __SPEECH_WIN_H__

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

const float *get_conj_win_f32(int frame_size);

/*
frame_size: 120, 128, 240, 256
*/
const short *get_conj_win_half(int frame_size, int *shift);

#ifdef __cplusplus
}
#endif

#endif