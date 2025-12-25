#include <stdio.h>
#include <vqe/inc/speech_win.h>



/**
 * TODO: sqrt hanning win
 **/

const float conj_fwin_320[320] = {
	#include "vqe/inc/conj_fwin_320.txt"
};

const float conj_fwin_480[480] = {
	#include "vqe/inc/conj_fwin_480.txt"
};

const float conj_fwin_512[512] = {
	#include "vqe/inc/conj_fwin_512.txt"
};

const float *get_conj_win_f32(int frame_size)
{
	const float *win = NULL;

	if (frame_size == 160) {
		win = conj_fwin_320;
	} else if (frame_size == 240) {
		win = conj_fwin_480;
	} else if (frame_size == 256) {
		win = conj_fwin_512;
	} else {
		printf("[%s] frame_size(%d) is not support\n", __func__, frame_size);
	}

	return win;
}
