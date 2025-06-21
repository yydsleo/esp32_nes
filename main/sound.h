#ifndef _SOUND_H_
#define _SOUND_H_ 
#include <stdio.h>

#define SOUND_BCLK 17
#define SOUND_LRC 18
#define SOUND_DOUT 19
#define SOUND_DIN 20
#define SOUND_MCLK 21

void sound_init();
void sound_data_init(float volume);
void sound_play(uint8_t *data, size_t size);
void sound_direct_play();
void play_wav_file(const char *filename);
#endif